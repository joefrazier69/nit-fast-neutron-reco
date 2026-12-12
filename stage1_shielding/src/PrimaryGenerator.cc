#include "PrimaryGenerator.hh"

#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include "G4ThreeVector.hh"
#include "RunAction.hh"
#include "G4RunManager.hh"
#include <cmath>

PrimaryGenerator::PrimaryGenerator()
{
    fParticleGun = new G4ParticleGun(1);
    fParticleGun->SetParticleDefinition(
        G4ParticleTable::GetParticleTable()->FindParticle("neutron"));
}

PrimaryGenerator::~PrimaryGenerator()
{
    delete fParticleGun;
}

// ────────────────────────────────────────────────────────────────
//  Watt fission spectrum  (235U thermal fission)
//      P(E) = 0.4865 * sinh(sqrt(2 E)) * exp(-E)        [E in MeV]
//  Peak ~ 0.72 MeV, mean ~ 2.0 MeV.
// ────────────────────────────────────────────────────────────────
G4double PrimaryGenerator::WattSpectrum(G4double E)
{
    return 0.4865 * std::sinh(std::sqrt(2.0 * E)) * std::exp(-E);
}

G4double PrimaryGenerator::SampleNeutronEnergy()
{
    const G4double Emin   = 0.1;       // MeV
    const G4double Emax   = 12.0;      // MeV
    const G4double maxVal = 0.36;      // just above peak value of 0.3574

    G4double E, val;
    do {
        E   = Emin + (Emax - Emin) * G4UniformRand();
        val = WattSpectrum(E);
    } while (G4UniformRand() * maxVal > val);

    return E * MeV;
}

void PrimaryGenerator::GeneratePrimaries(G4Event* anEvent)
{
    // Source position: at z = 0 (core periphery, just inside the
    // first water gap). Spread laterally over the slab face so the
    // neutrons sample the geometry uniformly.
    const G4double srcZ        = -350.5 * mm;       // a hair upstream of the water gap
    const G4double srcHalfXY   = 20.0 * cm;       // covers slab face

    G4double x = srcHalfXY * (2.0 * G4UniformRand() - 1.0);
    G4double y = srcHalfXY * (2.0 * G4UniformRand() - 1.0);

    fParticleGun->SetParticlePosition(G4ThreeVector(x, y, srcZ));
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));

    G4double energy = SampleNeutronEnergy();
    fParticleGun->SetParticleEnergy(energy);

    // Forward the source energy to RunAction for sanity histogram.
    const RunAction* ra = static_cast<const RunAction*>(
        G4RunManager::GetRunManager()->GetUserRunAction());
    if (ra) const_cast<RunAction*>(ra)->FillSourceEnergy(energy);

    fParticleGun->GeneratePrimaryVertex(anEvent);
}