#include "SteppingAction.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4Proton.hh"
#include "G4Neutron.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"
#include "G4ios.hh"
#include <cmath>
#include <string>

SteppingAction::SteppingAction()
    : G4UserSteppingAction()
{
    Reset();
}

SteppingAction::~SteppingAction() {}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    G4Track* track = step->GetTrack();
    G4ParticleDefinition* particle = track->GetDefinition();

    G4StepPoint* prePoint = step->GetPreStepPoint();
    if (!prePoint->GetPhysicalVolume()) return;
    G4String volName = prePoint->GetPhysicalVolume()->GetName();

    // =========================================================
    // Volume identification
    //   NITLayer1, NITLayer2, EmulsionLayer1, EmulsionLayer2
    // =========================================================
    G4bool inNIT   = (volName.find("NITLayer") != std::string::npos);
    G4bool inOPERA = (volName.find("EmulsionLayer") != std::string::npos);
    G4bool inEmulsion = (inNIT || inOPERA);

    // Layer index: 0=NIT1, 1=OPERA1, 2=OPERA2, 3=NIT2
    G4int layerIndex = -1;
    if (inNIT)
    {
        G4String numStr = volName.substr(8);
        G4int num = std::stoi(numStr);
        layerIndex = (num == 1) ? 0 : 3;
    }
    else if (inOPERA)
    {
        G4String numStr = volName.substr(13);
        G4int num = std::stoi(numStr);
        layerIndex = (num == 1) ? 1 : 2;
    }

    // =========================================================
    // 1. ENERGY DEPOSITION in emulsion layers
    // =========================================================
    if (inEmulsion)
    {
        G4double edep = step->GetTotalEnergyDeposit();
        if (edep > 0.)
        {
            fTotalEnergyDeposit += edep;
            if (inNIT)   fNITEnergyDeposit   += edep;
            if (inOPERA) fOPERAEnergyDeposit += edep;

            if (particle == G4Proton::ProtonDefinition())
            {
                fProtonEnergyDeposit += edep;

                G4double stepLen = step->GetStepLength();
                if (stepLen > 0.)
                {
                    G4double dEdx = edep / stepLen;
                    if (dEdx > fMaxdEdx)
                    {
                        fMaxdEdx = dEdx;
                        fBraggPeakPosition =
                            0.5 * (prePoint->GetPosition() +
                                   step->GetPostStepPoint()->GetPosition());
                    }
                }
            }
        }
    }

    // =========================================================
    // 2. RECOIL PROTON TRACKING (n-p elastic)
    // =========================================================
    if (particle == G4Proton::ProtonDefinition())
    {
        if (track->GetCurrentStepNumber() == 1)
        {
            const G4VProcess* creator = track->GetCreatorProcess();
            G4String proc = creator ? creator->GetProcessName() : "PRIMARY";

            //G4cout << "[PROTON BORN] proc=" << proc
                   //<< " | vol=" << volName
                   //<< " | Ep=" << track->GetKineticEnergy()/MeV << " MeV"
                   //<< " | parentID=" << track->GetParentID()
                   //<< G4endl;

            if (track->GetParentID() > 0 && proc == "hadElastic" && inEmulsion)
            {
                fNPElasticOccurred       = true;
                fProtonCreatedInEmulsion = true;
                fInteractionLayer        = layerIndex;
                fProtonInNIT             = inNIT;
                fProtonInOPERA           = inOPERA;

                fRecoilProtonEnergy = track->GetKineticEnergy();

                G4ThreeVector dir = track->GetMomentumDirection();
                fProtonDirection  = dir;
                G4ThreeVector beamAxis(0., 0., 1.);
                fRecoilProtonAngle = dir.angle(beamAxis);

                G4double cosTheta = std::cos(fRecoilProtonAngle);
                if (std::abs(cosTheta) > 1e-6)
                    fReconstructedNeutronEnergy =
                        fRecoilProtonEnergy / (cosTheta * cosTheta);

                fProtonStartPoint  = track->GetPosition();
                fProtonStartSet    = true;
                fProtonTrackLength = 0.;
            }
        }

        // Accumulate track length in emulsion
        if (fProtonCreatedInEmulsion && inEmulsion)
        {
            G4double stepLen = step->GetStepLength();
            fProtonTrackLength += stepLen;
            fProtonEndPoint = step->GetPostStepPoint()->GetPosition();

            if (layerIndex >= 0 && layerIndex < 4)
                fTrackLengthLayer[layerIndex] += stepLen;
        }
    }
}

void SteppingAction::Reset()
{
    fRecoilProtonEnergy         = 0.;
    fRecoilProtonAngle          = 0.;
    fReconstructedNeutronEnergy = 0.;
    fProtonTrackLength          = 0.;
    fProtonStartPoint           = G4ThreeVector(0.,0.,0.);
    fProtonEndPoint             = G4ThreeVector(0.,0.,0.);
    fProtonDirection            = G4ThreeVector(0.,0.,0.);
    fProtonStartSet             = false;
    fProtonInNIT                = false;
    fProtonInOPERA              = false;

    fTotalEnergyDeposit         = 0.;
    fProtonEnergyDeposit        = 0.;
    fNITEnergyDeposit           = 0.;
    fOPERAEnergyDeposit         = 0.;
    fMaxdEdx                    = 0.;
    fBraggPeakPosition          = G4ThreeVector(0.,0.,0.);

    fNPElasticOccurred          = false;
    fProtonCreatedInEmulsion    = false;
    fInteractionLayer           = -1;

    for (G4int i = 0; i < 4; i++)
        fTrackLengthLayer[i] = 0.;
}