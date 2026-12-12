#ifndef EVENTACTION_HH
#define EVENTACTION_HH

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

class SteppingAction;
class RunAction;

class EventAction : public G4UserEventAction
{
public:
    EventAction(SteppingAction* steppingAction, RunAction* runAction);
    ~EventAction() override;

    void BeginOfEventAction(const G4Event* event) override;
    void EndOfEventAction  (const G4Event* event) override;

    G4int fNTotalEvents;
    G4int fNElasticEvents;
    G4int fNElasticNIT;
    G4int fNElasticOPERA;

private:
    SteppingAction* fSteppingAction;
    RunAction*      fRunAction;
};

#endif