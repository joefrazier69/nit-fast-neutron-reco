#ifndef PRIMARYGENERATOR_HH
#define PRIMARYGENERATOR_HH

#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4Event.hh"

/**
 *  Stage-1 primary generator: pure Watt fission spectrum (no gamma).
 *  Source sits at z = 0 (core periphery), beam directed along +z.
 */
class PrimaryGenerator : public G4VUserPrimaryGeneratorAction
{
public:
    PrimaryGenerator();
    ~PrimaryGenerator() override;

    void GeneratePrimaries(G4Event* anEvent) override;

private:
    G4ParticleGun* fParticleGun;

    G4double WattSpectrum(G4double E);    // analytic, E in MeV
    G4double SampleNeutronEnergy();        // returns Geant4 energy (MeV unit)
};

#endif