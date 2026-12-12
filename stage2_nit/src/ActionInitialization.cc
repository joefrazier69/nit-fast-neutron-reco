#include "ActionInitialization.hh"
#include "PrimaryGenerator.hh"
#include "SteppingAction.hh"
#include "EventAction.hh"
#include "RunAction.hh"
#include "TrackingAction.hh"

ActionInitialization::ActionInitialization() {}
ActionInitialization::~ActionInitialization() {}

void ActionInitialization::BuildForMaster() const
{
    SetUserAction(new RunAction());
}

void ActionInitialization::Build() const
{
    SetUserAction(new PrimaryGenerator());

    RunAction*      runAction      = new RunAction();
    SteppingAction* steppingAction = new SteppingAction();
    EventAction*    eventAction    = new EventAction(steppingAction,
                                                     runAction);
    SetUserAction(runAction);
    SetUserAction(steppingAction);
    SetUserAction(eventAction);
    SetUserAction(new TrackingAction());
}