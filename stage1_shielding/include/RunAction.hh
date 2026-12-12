#ifndef RUNACTION_HH
#define RUNACTION_HH

#include "G4UserRunAction.hh"
#include "globals.hh"

class G4Run;

/**
 *  Stage-1 RunAction — manages the output ROOT file containing two
 *  1-D histograms:
 *
 *      hSourceE   : Watt source spectrum    (sanity check)
 *      hScoringE  : neutron energy at scoring plane
 *                   (this is the Stage-2 input)
 */
class RunAction : public G4UserRunAction
{
public:
    RunAction();
    ~RunAction() override;

    void BeginOfRunAction(const G4Run* run) override;
    void EndOfRunAction  (const G4Run* run) override;

    void FillSourceEnergy (G4double E_geant4);   // pass kinetic energy
    void FillScoringEnergy(G4double E_geant4);   // (units: Geant4 internal)
};

#endif