#ifndef STEPPINGACTION_HH
#define STEPPINGACTION_HH

#include "G4UserSteppingAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

class SteppingAction : public G4UserSteppingAction
{
public:
    SteppingAction();
    ~SteppingAction() override;

    void UserSteppingAction(const G4Step* step) override;
    void Reset();

    // ── Proton kinematics ─────────────────────────────────────
    G4double      GetRecoilProtonEnergy()          const { return fRecoilProtonEnergy; }
    G4double      GetRecoilProtonAngle()           const { return fRecoilProtonAngle; }
    G4double      GetReconstructedNeutronEnergy()   const { return fReconstructedNeutronEnergy; }

    // ── Track geometry ────────────────────────────────────────
    G4double      GetProtonTrackLength()           const { return fProtonTrackLength; }
    G4ThreeVector GetProtonStartPoint()            const { return fProtonStartPoint; }
    G4ThreeVector GetProtonEndPoint()              const { return fProtonEndPoint; }
    G4ThreeVector GetProtonDirection()             const { return fProtonDirection; }

    // ── Energy deposition ─────────────────────────────────────
    G4double      GetTotalEnergyDeposit()          const { return fTotalEnergyDeposit; }
    G4double      GetProtonEnergyDeposit()         const { return fProtonEnergyDeposit; }
    G4double      GetNITEnergyDeposit()            const { return fNITEnergyDeposit; }
    G4double      GetOPERAEnergyDeposit()          const { return fOPERAEnergyDeposit; }

    // ── Bragg peak ────────────────────────────────────────────
    G4double      GetMaxdEdx()                     const { return fMaxdEdx; }
    G4ThreeVector GetBraggPeakPosition()           const { return fBraggPeakPosition; }

    // ── Per-layer track lengths (4 emulsion layers) ───────────
    //    0=NIT1, 1=OPERA1, 2=OPERA2, 3=NIT2
    G4double      GetTrackLengthLayer(G4int i)     const {
        if (i >= 0 && i < 4) return fTrackLengthLayer[i];
        return 0.;
    }

    // ── Flags ─────────────────────────────────────────────────
    G4bool        GetNPElasticOccurred()           const { return fNPElasticOccurred; }
    G4bool        GetProtonCreatedInEmulsion()     const { return fProtonCreatedInEmulsion; }
    G4int         GetInteractionLayer()            const { return fInteractionLayer; }
    G4bool        GetProtonInNIT()                 const { return fProtonInNIT; }
    G4bool        GetProtonInOPERA()               const { return fProtonInOPERA; }

private:
    G4double      fRecoilProtonEnergy;
    G4double      fRecoilProtonAngle;
    G4double      fReconstructedNeutronEnergy;

    G4double      fProtonTrackLength;
    G4ThreeVector fProtonStartPoint;
    G4ThreeVector fProtonEndPoint;
    G4ThreeVector fProtonDirection;

    G4double      fTotalEnergyDeposit;
    G4double      fProtonEnergyDeposit;
    G4double      fNITEnergyDeposit;
    G4double      fOPERAEnergyDeposit;

    G4double      fMaxdEdx;
    G4ThreeVector fBraggPeakPosition;

    // 0=NIT1, 1=OPERA1, 2=OPERA2, 3=NIT2
    G4double      fTrackLengthLayer[4];

    G4bool        fNPElasticOccurred;
    G4bool        fProtonCreatedInEmulsion;
    G4bool        fProtonStartSet;
    G4int         fInteractionLayer;
    G4bool        fProtonInNIT;
    G4bool        fProtonInOPERA;
};

#endif