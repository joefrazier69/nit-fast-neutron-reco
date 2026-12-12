#include "PrimaryGenerator.hh"
#include "RunAction.hh"

#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include "G4ThreeVector.hh"
#include "G4RunManager.hh"
#include "G4GenericMessenger.hh"

#include <cmath>
#include <fstream>
#include <sstream>
#include <algorithm>

PrimaryGenerator::PrimaryGenerator()
    : fLastEnergy(0.),
      fGammasPerEvent(7),
      fSourceMode("watt"),      // default = unchanged behaviour
      fSourceFile(""),
      fSrcMaxCount(0.),
      fSrcEmin(0.),
      fSrcEmax(0.),
      fSrcReady(false),
      fMessenger(nullptr)
{
    fParticleGun = new G4ParticleGun(1);

    // /source/mode  watt | tabulated
    // /source/file  /path/to/stage2_source.dat
    fMessenger = new G4GenericMessenger(this, "/source/",
        "Neutron source spectrum control");
    fMessenger->DeclareMethod("mode", &PrimaryGenerator::SetSourceMode)
        .SetGuidance("Neutron source: 'watt' (analytic) or 'tabulated' (Stage-1 file)");
    fMessenger->DeclareMethod("file", &PrimaryGenerator::SetSourceFile)
        .SetGuidance("Path to Stage-1 tabulated source file");
}

PrimaryGenerator::~PrimaryGenerator()
{
    delete fMessenger;
    delete fParticleGun;
}

// =================================================================
//  Public setters
// =================================================================
void PrimaryGenerator::SetSourceMode(const G4String& mode)
{
    if (mode != "watt" && mode != "tabulated") {
        G4cerr << "[PrimaryGenerator] Unknown source mode '" << mode
               << "'. Allowed: 'watt' or 'tabulated'. Keeping '"
               << fSourceMode << "'." << G4endl;
        return;
    }
    fSourceMode = mode;
    if (fSourceMode == "tabulated" && !fSrcReady && !fSourceFile.empty())
        LoadTabulatedSource();
    G4cout << "[PrimaryGenerator] Source mode set to '" << fSourceMode
           << "'" << G4endl;
}

void PrimaryGenerator::SetSourceFile(const G4String& path)
{
    fSourceFile = path;
    fSrcReady   = false;        // force reload on next call
    if (fSourceMode == "tabulated")
        LoadTabulatedSource();
}

// =================================================================
//  Tabulated-source loader: reads "E[MeV]   counts" rows from a text
//  file produced by stage1_to_stage2.py.
// =================================================================
void PrimaryGenerator::LoadTabulatedSource()
{
    fSrcEdges.clear();
    fSrcCounts.clear();
    fSrcMaxCount = 0.;
    fSrcReady    = false;

    std::ifstream in(fSourceFile);
    if (!in.is_open()) {
        G4cerr << "[PrimaryGenerator] Cannot open source file '"
               << fSourceFile << "'." << G4endl;
        return;
    }

    G4String line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        G4double Ecentre, count;
        if (!(iss >> Ecentre >> count)) continue;
        fSrcEdges.push_back(Ecentre);
        fSrcCounts.push_back(count);
        if (count > fSrcMaxCount) fSrcMaxCount = count;
    }
    in.close();

    if (fSrcEdges.size() < 2) {
        G4cerr << "[PrimaryGenerator] Tabulated source has <2 bins. "
               << "Cannot sample." << G4endl;
        return;
    }

    fSrcEmin  = fSrcEdges.front();
    fSrcEmax  = fSrcEdges.back();
    fSrcReady = true;

    G4cout << "[PrimaryGenerator] Loaded tabulated source: "
           << fSrcEdges.size() << " bins, "
           << "E in [" << fSrcEmin << ", " << fSrcEmax << "] MeV, "
           << "max count = " << fSrcMaxCount << G4endl;
}

// =================================================================
//  Rejection sampling on the tabulated PDF.
// =================================================================
G4double PrimaryGenerator::SampleTabulatedEnergy()
{
    if (!fSrcReady) {
        G4cerr << "[PrimaryGenerator] Tabulated source not ready; "
                  "falling back to Watt." << G4endl;
        return SampleNeutronEnergy();
    }

    while (true) {
        G4double E = fSrcEmin + (fSrcEmax - fSrcEmin) * G4UniformRand();

        // Find the bin whose centre is closest to E.
        auto it = std::lower_bound(fSrcEdges.begin(), fSrcEdges.end(), E);
        if (it == fSrcEdges.end()) continue;
        size_t bin = std::distance(fSrcEdges.begin(), it);
        if (bin > 0) --bin;
        G4double val = fSrcCounts[bin];

        if (G4UniformRand() * fSrcMaxCount <= val)
            return E * MeV;
    }
}

// =================================================================
//  Analytic Watt fission spectrum  (unchanged)
//    P(E) = 0.4865 * sinh(sqrt(2E)) * exp(-E)
//    Peak ~ 0.72 MeV, Mean ~ 2.0 MeV
// =================================================================
G4double PrimaryGenerator::WattSpectrum(G4double E)
{
    return 0.4865 * std::sinh(std::sqrt(2.0 * E)) * std::exp(-E);
}

G4double PrimaryGenerator::SampleNeutronEnergy()
{
    const G4double Emin = 0.1;     // MeV
    const G4double Emax = 12.0;    // MeV
    const G4double maxVal = 0.36;  // just above peak value 0.3574

    G4double E, val;
    do {
        E   = Emin + (Emax - Emin) * G4UniformRand();
        val = WattSpectrum(E);
    } while (G4UniformRand() * maxVal > val);

    return E * MeV;
}

// =================================================================
//  VVER-1200 in-core gamma spectrum shape (unchanged)
// =================================================================
G4double PrimaryGenerator::GammaSpectrumShape(G4double E)
{
    const G4double continuum_soft = 1.00 * std::exp(-E / 0.75);
    const G4double continuum_hard = 0.22 * std::exp(-E / 2.20);
    const G4double g511  = 0.10 * std::exp(-0.5 * std::pow((E - 0.511) / 0.08, 2.0));
    const G4double g2223 = 0.18 * std::exp(-0.5 * std::pow((E - 2.223) / 0.18, 2.0));
    const G4double g6MeV = 0.05 * std::exp(-0.5 * std::pow((E - 6.10)  / 0.45, 2.0));
    return continuum_soft + continuum_hard + g511 + g2223 + g6MeV;
}

G4double PrimaryGenerator::SampleGammaEnergy()
{
    const G4double Emin = 0.1;
    const G4double Emax = 10.0;
    const G4double maxVal = GammaSpectrumShape(Emin) * 1.1;

    G4double E, val;
    do {
        E   = Emin + (Emax - Emin) * G4UniformRand();
        val = GammaSpectrumShape(E);
    } while (G4UniformRand() * maxVal > val);

    return E * MeV;
}

// =================================================================
//  Primary generator action.
//  The ONLY change here vs your original is the one-line ternary
//  on the neutron energy sampler.
// =================================================================
void PrimaryGenerator::GeneratePrimaries(G4Event* anEvent)
{
    G4ParticleTable* table = G4ParticleTable::GetParticleTable();

    // ==========================================================
    // 1. NEUTRON — square-pyramid cone from -z
    //    Energy sampling depends on fSourceMode.
    // ==========================================================
    fParticleGun->SetParticleDefinition(table->FindParticle("neutron"));

    G4double sourceZ  = -15.0 * cm;
    G4double detHalfX =   2.5 * cm;
    G4double detHalfY =   2.5 * cm;
    G4double dist     =  15.0 * cm;

    fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., sourceZ));

    G4double tanThetaX = detHalfX / dist;
    G4double tanThetaY = detHalfY / dist;
    G4double tx = tanThetaX * (2.0 * G4UniformRand() - 1.0);
    G4double ty = tanThetaY * (2.0 * G4UniformRand() - 1.0);

    G4ThreeVector nDir(tx, ty, 1.0);
    fParticleGun->SetParticleMomentumDirection(nDir.unit());

    // ----- THE ONE CHANGE -------------------------------------
    G4double energy = (fSourceMode == "tabulated")
                          ? SampleTabulatedEnergy()
                          : SampleNeutronEnergy();
    // ----------------------------------------------------------

    fParticleGun->SetParticleEnergy(energy);
    fLastEnergy = energy;

    const RunAction* ra = static_cast<const RunAction*>(
        G4RunManager::GetRunManager()->GetUserRunAction());
    if (ra) const_cast<RunAction*>(ra)->FillBeamEnergy(energy);

    fParticleGun->GeneratePrimaryVertex(anEvent);

    // ==========================================================
    // 2. GAMMA BACKGROUND — unchanged
    // ==========================================================
    fParticleGun->SetParticleDefinition(table->FindParticle("gamma"));

    G4double gammaZ     = -14.0 * cm;
    G4double sheetHalfX =   3.0 * cm;
    G4double sheetHalfY =   3.0 * cm;

    for (G4int i = 0; i < fGammasPerEvent; i++)
    {
        G4double gX = sheetHalfX * (2.0 * G4UniformRand() - 1.0);
        G4double gY = sheetHalfY * (2.0 * G4UniformRand() - 1.0);

        fParticleGun->SetParticlePosition(G4ThreeVector(gX, gY, gammaZ));
        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
        fParticleGun->SetParticleEnergy(SampleGammaEnergy());
        fParticleGun->GeneratePrimaryVertex(anEvent);
    }
}