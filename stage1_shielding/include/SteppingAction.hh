#ifndef STEPPINGACTION_HH
#define STEPPINGACTION_HH

#include "G4UserSteppingAction.hh"
#include "globals.hh"

class G4Step;

/**
 *  Detects neutrons crossing the scoring slab in the +z direction
 *  and forwards their kinetic energy to RunAction for histogramming.
 */
class SteppingAction : public G4UserSteppingAction
{
public:
    SteppingAction()  = default;
    ~SteppingAction() override = default;

    void UserSteppingAction(const G4Step* step) override;
};

#endif