#include "EventAction.hh"
#include "SteppingAction.hh"
#include "RunAction.hh"

#include "G4Event.hh"
#include "G4PrimaryVertex.hh"
#include "G4PrimaryParticle.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4ios.hh"

EventAction::EventAction(SteppingAction* sa, RunAction* ra)
    : G4UserEventAction(),
      fNTotalEvents(0),
      fNElasticEvents(0),
      fNElasticNIT(0),
      fNElasticOPERA(0),
      fSteppingAction(sa),
      fRunAction(ra)
{}

EventAction::~EventAction() {}

void EventAction::BeginOfEventAction(const G4Event*)
{
    fSteppingAction->Reset();
    fNTotalEvents++;
}

void EventAction::EndOfEventAction(const G4Event* event)
{
    if (!fRunAction) return;

    // True neutron energy from primary vertex
    G4double En_true = 0.;
    G4PrimaryVertex* pv = event->GetPrimaryVertex();
    if (pv) {
        G4PrimaryParticle* pp = pv->GetPrimary();
        if (pp) En_true = pp->GetKineticEnergy();
    }

    G4bool npElastic  = fSteppingAction->GetNPElasticOccurred();
    G4bool inEmulsion = fSteppingAction->GetProtonCreatedInEmulsion();
    G4double Ep       = fSteppingAction->GetRecoilProtonEnergy();

    if (!npElastic || !inEmulsion || Ep <= 0.) return;

    fNElasticEvents++;
    if (fSteppingAction->GetProtonInNIT())   fNElasticNIT++;
    if (fSteppingAction->GetProtonInOPERA()) fNElasticOPERA++;

    G4double theta_deg = fSteppingAction->GetRecoilProtonAngle()
                         * (180.0 / CLHEP::pi);

    // Fill all observables
    fRunAction->FillEp         (Ep);
    fRunAction->FillEn         (fSteppingAction->GetReconstructedNeutronEnergy());
    fRunAction->FillTrueEn     (En_true);
    fRunAction->FillTheta      (theta_deg);
    fRunAction->FillTrackLength(fSteppingAction->GetProtonTrackLength());
    fRunAction->FillEdep       (fSteppingAction->GetProtonEnergyDeposit());
    fRunAction->FillMaxdEdx    (fSteppingAction->GetMaxdEdx());

    // Layer: 0=NIT1, 1=OPERA1, 2=OPERA2, 3=NIT2
    fRunAction->FillInteractionPlate(fSteppingAction->GetInteractionLayer());

    G4ThreeVector start = fSteppingAction->GetProtonStartPoint();
    G4ThreeVector end   = fSteppingAction->GetProtonEndPoint();
    fRunAction->FillStartX(start.x());
    fRunAction->FillStartY(start.y());
    fRunAction->FillStartZ(start.z());
    fRunAction->FillEndX  (end.x());
    fRunAction->FillEndY  (end.y());
    fRunAction->FillEndZ  (end.z());

    // Per-layer track lengths
    fRunAction->FillTrackNIT1  (fSteppingAction->GetTrackLengthLayer(0));
    fRunAction->FillTrackOPERA1(fSteppingAction->GetTrackLengthLayer(1));
    fRunAction->FillTrackOPERA2(fSteppingAction->GetTrackLengthLayer(2));
    fRunAction->FillTrackNIT2  (fSteppingAction->GetTrackLengthLayer(3));

    // NIT vs OPERA energy deposits
    fRunAction->FillNITEdep  (fSteppingAction->GetNITEnergyDeposit());
    fRunAction->FillOPERAEdep(fSteppingAction->GetOPERAEnergyDeposit());

    // Emulsion type flags
    fRunAction->FillProtonInNIT  (fSteppingAction->GetProtonInNIT()   ? 1 : 0);
    fRunAction->FillProtonInOPERA(fSteppingAction->GetProtonInOPERA() ? 1 : 0);

    fRunAction->AddNtupleRow();

    // Print every 1000 events
    G4int evID = event->GetEventID();
    if (evID % 1000 == 0)
    {
        G4double eff = (fNTotalEvents > 0)
            ? 100. * fNElasticEvents / (G4double)fNTotalEvents : 0.;

        G4cout << "[Event " << evID << "]"
               << "  n-p(OPERA)=" << fNElasticOPERA
               << "  n-p(NIT)="   << fNElasticNIT
               << "  Eff="        << eff << "%"
               << G4endl;
    }
}