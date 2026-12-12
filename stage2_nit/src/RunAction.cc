#include "RunAction.hh"
#include "G4Run.hh"
#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4ios.hh"

RunAction::RunAction()
    : G4UserRunAction(),
      fNtupleID(-1),
      fHID_Beam(-1),
      fHID_Ep(-1), fHID_En(-1), fHID_Theta(-1),
      fHID_L(-1),  fHID_Edep(-1), fHID_dEdx(-1),
      fHID_NITEdep(-1)
{
    auto* am = G4AnalysisManager::Instance();
    am->SetVerboseLevel(1);
    am->SetNtupleMerging(true);
    BookHistograms();
    BookNtuple();
}

RunAction::~RunAction() {}

void RunAction::BookHistograms()
{
    auto* am = G4AnalysisManager::Instance();

    fHID_Beam = am->CreateH1("hBeamEnergy",
        "Incident Neutron Energy (Watt); E_{n} [MeV]; Counts",
        200, 0., 15.);

    fHID_Ep = am->CreateH1("h_Ep",
        "Recoil Proton Energy; E_{p} [MeV]; Counts",
        200, 0., 100.);

    fHID_En = am->CreateH1("h_En",
        "Reconstructed Neutron Energy; E_{n} [MeV]; Counts",
        200, 0., 150.);

    fHID_Theta = am->CreateH1("h_Theta",
        "Recoil Proton Angle; #theta_{p} [deg]; Counts",
        90, 0., 90.);

    fHID_L = am->CreateH1("h_TrackLength",
        "Proton Track Length; L [mm]; Counts",
        200, 0., 10.);

    fHID_Edep = am->CreateH1("h_Edep",
        "Proton Energy Deposit; E_{dep} [MeV]; Counts",
        200, 0., 100.);

    fHID_dEdx = am->CreateH1("h_dEdx",
        "Max dE/dx; dE/dx [MeV/mm]; Counts",
        200, 0., 50.);

    fHID_NITEdep = am->CreateH1("h_NITEdep",
        "Energy Deposit in NIT; E_{dep} [keV]; Counts",
        200, 0., 500.);
}

void RunAction::BookNtuple()
{
    auto* am = G4AnalysisManager::Instance();
    fNtupleID = am->CreateNtuple("EMULSION", "Dual-emulsion n-p elastic data");

    am->CreateNtupleDColumn(fNtupleID, "Ep");              // 0
    am->CreateNtupleDColumn(fNtupleID, "En_reco");         // 1
    am->CreateNtupleDColumn(fNtupleID, "En_true");         // 2
    am->CreateNtupleDColumn(fNtupleID, "theta_p");         // 3
    am->CreateNtupleDColumn(fNtupleID, "TrackLength");     // 4
    am->CreateNtupleDColumn(fNtupleID, "Edep");            // 5
    am->CreateNtupleDColumn(fNtupleID, "MaxdEdx");         // 6
    am->CreateNtupleIColumn(fNtupleID, "Layer");           // 7
    am->CreateNtupleDColumn(fNtupleID, "StartX");          // 8
    am->CreateNtupleDColumn(fNtupleID, "StartY");          // 9
    am->CreateNtupleDColumn(fNtupleID, "StartZ");          // 10
    am->CreateNtupleDColumn(fNtupleID, "EndX");            // 11
    am->CreateNtupleDColumn(fNtupleID, "EndY");            // 12
    am->CreateNtupleDColumn(fNtupleID, "EndZ");            // 13
    am->CreateNtupleDColumn(fNtupleID, "L_NIT1");          // 14
    am->CreateNtupleDColumn(fNtupleID, "L_OPERA1");        // 15
    am->CreateNtupleDColumn(fNtupleID, "L_OPERA2");        // 16
    am->CreateNtupleDColumn(fNtupleID, "L_NIT2");          // 17
    am->CreateNtupleDColumn(fNtupleID, "Edep_NIT");        // 18
    am->CreateNtupleDColumn(fNtupleID, "Edep_OPERA");      // 19
    am->CreateNtupleIColumn(fNtupleID, "InNIT");           // 20
    am->CreateNtupleIColumn(fNtupleID, "InOPERA");         // 21

    am->FinishNtuple(fNtupleID);
}

void RunAction::BeginOfRunAction(const G4Run* run)
{
    auto* am = G4AnalysisManager::Instance();
    am->OpenFile("EMULSION_output.root");

    G4cout << "\n=====================================================" << G4endl;
    G4cout << "  DUAL-EMULSION SIMULATION — RUN " << run->GetRunID()     << G4endl;
    G4cout << "  Geometry : NIT(10um)|OPERA(70um)|Base(205um)"           << G4endl;
    G4cout << "             |OPERA(70um)|NIT(10um)"                      << G4endl;
    G4cout << "  Output   : EMULSION_output.root"                        << G4endl;
    G4cout << "=====================================================" << G4endl;
}

void RunAction::EndOfRunAction(const G4Run* run)
{
    auto* am = G4AnalysisManager::Instance();
    am->Write();
    am->CloseFile();

    G4cout << "\n  Events processed : " << run->GetNumberOfEvent() << G4endl;
    G4cout << "  Output written   : EMULSION_output.root"          << G4endl;
    G4cout << "=====================================================" << G4endl;
}

// ── Fill methods ──────────────────────────────────────────────

void RunAction::FillBeamEnergy(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_Beam >= 0) am->FillH1(fHID_Beam, v/MeV);
}
void RunAction::FillEp(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_Ep   >= 0) am->FillH1(fHID_Ep,  v/MeV);
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 0, v/MeV);
}
void RunAction::FillEn(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_En   >= 0) am->FillH1(fHID_En,  v/MeV);
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 1, v/MeV);
}
void RunAction::FillTrueEn(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 2, v/MeV);
}
void RunAction::FillTheta(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_Theta >= 0) am->FillH1(fHID_Theta, v);
    if (fNtupleID  >= 0) am->FillNtupleDColumn(fNtupleID, 3, v);
}
void RunAction::FillTrackLength(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_L    >= 0) am->FillH1(fHID_L,   v/mm);
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 4, v/mm);
}
void RunAction::FillEdep(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_Edep >= 0) am->FillH1(fHID_Edep, v/MeV);
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 5, v/MeV);
}
void RunAction::FillMaxdEdx(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_dEdx >= 0) am->FillH1(fHID_dEdx, v/(MeV/mm));
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 6, v/(MeV/mm));
}
void RunAction::FillInteractionPlate(G4int v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleIColumn(fNtupleID, 7, v);
}
void RunAction::FillStartX(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 8, v/mm);
}
void RunAction::FillStartY(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 9, v/mm);
}
void RunAction::FillStartZ(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 10, v/mm);
}
void RunAction::FillEndX(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 11, v/mm);
}
void RunAction::FillEndY(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 12, v/mm);
}
void RunAction::FillEndZ(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 13, v/mm);
}
void RunAction::FillTrackNIT1(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 14, v/mm);
}
void RunAction::FillTrackOPERA1(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 15, v/mm);
}
void RunAction::FillTrackOPERA2(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 16, v/mm);
}
void RunAction::FillTrackNIT2(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 17, v/mm);
}
void RunAction::FillNITEdep(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fHID_NITEdep >= 0) am->FillH1(fHID_NITEdep, v/keV);
    if (fNtupleID    >= 0) am->FillNtupleDColumn(fNtupleID, 18, v/keV);
}
void RunAction::FillOPERAEdep(G4double v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleDColumn(fNtupleID, 19, v/MeV);
}
void RunAction::FillProtonInNIT(G4int v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleIColumn(fNtupleID, 20, v);
}
void RunAction::FillProtonInOPERA(G4int v) {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->FillNtupleIColumn(fNtupleID, 21, v);
}
void RunAction::AddNtupleRow() {
    auto* am = G4AnalysisManager::Instance();
    if (fNtupleID >= 0) am->AddNtupleRow(fNtupleID);
}