#include "TrackingAction.hh"
#include "G4Proton.hh"
#include "G4Neutron.hh"
#include "G4Gamma.hh"
#include "G4Electron.hh"
#include "G4Track.hh"
#include "G4ios.hh"
#include "G4SystemOfUnits.hh"

TrackingAction::TrackingAction()
    : G4UserTrackingAction()
{}

TrackingAction::~TrackingAction() {}

void TrackingAction::PreUserTrackingAction(const G4Track* track)
{
    G4ParticleDefinition* pd = track->GetDefinition();

    // Keep neutrons (beam particle)
    if (pd == G4Neutron::NeutronDefinition()) return;

    // Keep protons (recoil protons from n-p elastic)
    if (pd == G4Proton::ProtonDefinition()) return;

    // Keep gammas (primary background + secondary)
    if (pd == G4Gamma::GammaDefinition()) return;

    // Keep electrons (Compton, photoelectric from gamma background)
    if (pd == G4Electron::ElectronDefinition()) return;

    // Kill everything else (alpha, ions, e+, etc.)
    const_cast<G4Track*>(track)->SetTrackStatus(fStopAndKill);
}

void TrackingAction::PostUserTrackingAction(const G4Track*) {}