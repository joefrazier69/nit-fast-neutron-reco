#ifndef PRIMARYGENERATOR_HH
#define PRIMARYGENERATOR_HH

#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4Event.hh"
#include "globals.hh"
#include <vector>

class G4GenericMessenger;

class PrimaryGenerator : public G4VUserPrimaryGeneratorAction
{
public:
    PrimaryGenerator();
    ~PrimaryGenerator() override;
    void GeneratePrimaries(G4Event* anEvent) override;

    G4double GetLastEnergy() const { return fLastEnergy; }

    void SetGammasPerEvent(G4int n) { fGammasPerEvent = n; }
    G4int GetGammasPerEvent() const { return fGammasPerEvent; }

    // ── Tabulated-source interface ────────────────────────────
    //   "watt"      : analytic Watt fission spectrum (default)
    //   "tabulated" : sample from file set by SetSourceFile
    void SetSourceMode(const G4String& mode);
    void SetSourceFile(const G4String& path);

private:
    G4ParticleGun* fParticleGun;
    G4double       fLastEnergy;
    G4int          fGammasPerEvent;

    // Source-mode plumbing
    G4String              fSourceMode;     // "watt" or "tabulated"
    G4String              fSourceFile;
    std::vector<G4double> fSrcEdges;       // bin centres, MeV
    std::vector<G4double> fSrcCounts;      // bin contents
    G4double              fSrcMaxCount;    // for rejection sampling
    G4double              fSrcEmin;
    G4double              fSrcEmax;
    G4bool                fSrcReady;

    void     LoadTabulatedSource();        // parses fSourceFile
    G4double SampleTabulatedEnergy();      // rejection sampling

    G4GenericMessenger* fMessenger;        // /source/* UI commands

    // Existing analytic samplers (unchanged)
    G4double WattSpectrum(G4double E);
    G4double SampleNeutronEnergy();
    G4double GammaSpectrumShape(G4double E);
    G4double SampleGammaEnergy();
};

#endif