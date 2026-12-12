#include "DetectorConstruction.hh"
#include "PhysicsList.hh"
#include "ActionInitialization.hh"

#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4VisExecutive.hh"
#include "Randomize.hh"

#include <iostream>
#include <ctime>

int main(int argc, char** argv)
{
    // Use system time as random seed unless overridden.
    G4Random::setTheEngine(new CLHEP::RanecuEngine);
    G4Random::setTheSeed(std::time(nullptr));

    auto runManager = G4RunManagerFactory::CreateRunManager(
        G4RunManagerType::Default);

    runManager->SetUserInitialization(new DetectorConstruction());
    runManager->SetUserInitialization(new PhysicsList());
    runManager->SetUserInitialization(new ActionInitialization());

    auto* UI = G4UImanager::GetUIpointer();

#ifdef G4MULTITHREADED
    UI->ApplyCommand("/run/numberOfThreads 8");
#endif

    runManager->Initialize();

    auto* visManager = new G4VisExecutive("Quiet");
    visManager->Initialize();

    if (argc == 1) {
        // Interactive session
        auto* ui = new G4UIExecutive(argc, argv);
        UI->ApplyCommand("/control/execute vis.mac");
        ui->SessionStart();
        delete ui;
    } else {
        // Batch session: ./stage1_shielding run.mac
        G4String macro = argv[1];
        UI->ApplyCommand("/control/execute " + macro);
    }

    delete visManager;
    delete runManager;
    return 0;
}
