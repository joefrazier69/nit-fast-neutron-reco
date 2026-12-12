#ifndef RUNACTION_HH
#define RUNACTION_HH

#include "G4UserRunAction.hh"
#include "G4AnalysisManager.hh"
#include "globals.hh"

class RunAction : public G4UserRunAction
{
public:
    RunAction();
    ~RunAction() override;

    void BeginOfRunAction(const G4Run* run) override;
    void EndOfRunAction  (const G4Run* run) override;

    // ── Fill methods ──────────────────────────────────────────
    void FillBeamEnergy      (G4double val);
    void FillEp              (G4double val);
    void FillEn              (G4double val);
    void FillTrueEn          (G4double val);
    void FillTheta           (G4double val);
    void FillTrackLength     (G4double val);
    void FillEdep            (G4double val);
    void FillMaxdEdx         (G4double val);
    void FillInteractionPlate(G4int    val);
    void FillStartX          (G4double val);
    void FillStartY          (G4double val);
    void FillStartZ          (G4double val);
    void FillEndX            (G4double val);
    void FillEndY            (G4double val);
    void FillEndZ            (G4double val);
    void FillTrackNIT1       (G4double val);
    void FillTrackOPERA1     (G4double val);
    void FillTrackOPERA2     (G4double val);
    void FillTrackNIT2       (G4double val);
    void FillNITEdep         (G4double val);
    void FillOPERAEdep       (G4double val);
    void FillProtonInNIT     (G4int    val);
    void FillProtonInOPERA   (G4int    val);
    void AddNtupleRow        ();

private:
    void BookHistograms();
    void BookNtuple();

    G4int fNtupleID;
    G4int fHID_Beam;
    G4int fHID_Ep;
    G4int fHID_En;
    G4int fHID_Theta;
    G4int fHID_L;
    G4int fHID_Edep;
    G4int fHID_dEdx;
    G4int fHID_NITEdep;
};

#endif