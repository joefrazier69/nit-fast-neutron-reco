#include "SteppingAction.hh"
#include "DetectorConstruction.hh"
#include "RunAction.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"
#include "G4ParticleDefinition.hh"
#include "G4Neutron.hh"
#include "G4SystemOfUnits.hh"
#include "G4RunManager.hh"

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    const G4Track* track = step->GetTrack();

    // Only neutrons.
    if (track->GetParticleDefinition() != G4Neutron::Neutron())
        return;

    // Look for the *entry* into the scoring slab:
    // step starts in another volume, ends inside the scoring slab.
    G4LogicalVolume* scoring = DetectorConstruction::GetScoringLogical();
    if (!scoring) return;

    const G4StepPoint* preP  = step->GetPreStepPoint();
    const G4StepPoint* postP = step->GetPostStepPoint();
    if (!preP || !postP) return;

    G4VPhysicalVolume* preVol  = preP->GetPhysicalVolume();
    G4VPhysicalVolume* postVol = postP->GetPhysicalVolume();
    if (!preVol || !postVol) return;

    G4LogicalVolume* preLV  = preVol->GetLogicalVolume();
    G4LogicalVolume* postLV = postVol->GetLogicalVolume();

    // Crossed the upstream face of the scoring slab moving in +z.
    if (preLV != scoring && postLV == scoring)
    {
        // Only forward-going neutrons — we want the spectrum that
        // arrives at the deployment position from the core side.
        if (preP->GetMomentumDirection().z() <= 0.0)
            return;

        const G4double E = preP->GetKineticEnergy();   // pre-step energy
                                                       // (i.e. as it arrives)

        RunAction* ra = const_cast<RunAction*>(
            static_cast<const RunAction*>(
                G4RunManager::GetRunManager()->GetUserRunAction()));
        if (ra) ra->FillScoringEnergy(E);
    }
}