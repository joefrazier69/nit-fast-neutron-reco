#include "RunAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"

RunAction::RunAction()
{
    auto an = G4AnalysisManager::Instance();
    an->SetVerboseLevel(0);
    an->SetDefaultFileType("root");

    // Source spectrum: Watt sampling sanity check.
    // 240 bins from 0 to 12 MeV  → 0.05 MeV bin width.
    an->CreateH1("hSourceE",
                 "Stage-1 Watt source spectrum;E [MeV];Counts",
                 240, 0.0, 12.0);

    // Scoring spectrum: neutrons crossing the scoring plane.
    an->CreateH1("hScoringE",
                 "Neutron energy at scoring plane;E [MeV];Counts",
                 240, 0.0, 12.0);
}

RunAction::~RunAction() {}

void RunAction::BeginOfRunAction(const G4Run* /*run*/)
{
    auto an = G4AnalysisManager::Instance();
    an->OpenFile("STAGE1_spectrum.root");
}

void RunAction::EndOfRunAction(const G4Run* run)
{
    auto an = G4AnalysisManager::Instance();
    an->Write();
    an->CloseFile();

    if (IsMaster()) {
        G4cout << "\n[Stage-1] End of run.\n"
               << "          Primaries fired: "
               << run->GetNumberOfEvent() << "\n"
               << "          Output file:     STAGE1_spectrum.root\n"
               << G4endl;
    }
}

void RunAction::FillSourceEnergy(G4double E_geant4)
{
    G4AnalysisManager::Instance()->FillH1(0, E_geant4 / MeV);
}

void RunAction::FillScoringEnergy(G4double E_geant4)
{
    G4AnalysisManager::Instance()->FillH1(1, E_geant4 / MeV);
}