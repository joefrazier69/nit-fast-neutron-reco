#include "PhysicsList.hh"
#include "G4SystemOfUnits.hh"

#include "G4HadronPhysicsShielding.hh"
#include "G4HadronElasticPhysicsHP.hh"
#include "G4StoppingPhysics.hh"
#include "G4IonPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4EmExtraPhysics.hh"
#include "G4DecayPhysics.hh"
#include "G4RadioactiveDecayPhysics.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4NeutronTrackingCut.hh"

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
    SetVerboseLevel(0);

    // Same composition as Stage 2 — keeps cross sections identical.
    RegisterPhysics(new G4HadronPhysicsShielding());
    RegisterPhysics(new G4HadronElasticPhysicsHP());
    RegisterPhysics(new G4StoppingPhysics());
    RegisterPhysics(new G4IonPhysics());
    RegisterPhysics(new G4EmStandardPhysics_option4());
    RegisterPhysics(new G4EmExtraPhysics());
    RegisterPhysics(new G4DecayPhysics());
    RegisterPhysics(new G4RadioactiveDecayPhysics());
    RegisterPhysics(new G4StepLimiterPhysics());
    RegisterPhysics(new G4NeutronTrackingCut());
}

void PhysicsList::SetCuts()
{
    // Generous global cuts — Stage 1 only cares about transport, not
    // micro-physics in any detector.  Tightening these would only slow
    // the run without changing the scoring spectrum.
    SetCutValue(1.0 * mm, "proton");
    SetCutValue(1.0 * mm, "e-");
    SetCutValue(1.0 * mm, "e+");
    SetCutValue(1.0 * mm, "gamma");
}