#ifndef DETECTORCONSTRUCTION_HH
#define DETECTORCONSTRUCTION_HH

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class G4VPhysicalVolume;
class G4LogicalVolume;

/**
 *  Stage-1 geometry: 1-D radial slab model of the VVER-1200 ex-vessel
 *  environment with a virtual scoring slab placed just behind the RPV.
 *
 *  Layer thicknesses (z in mm, beam along +z):
 *    Water gap            3
 *    Core baffle         70    08Kh18N10T stainless
 *    Baffle/barrel gap   50    H2O
 *    Core barrel         60    stainless steel
 *    Downcomer          220    H2O
 *    RPV                197.5  15Kh2NMFAA ferritic steel
 *    Scoring slab         0.001 (1 micrometre, virtual)
 *    Air gap            100
 *    Biological shield 1000    heavy concrete
 */
class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
    DetectorConstruction();
    ~DetectorConstruction() override;

    G4VPhysicalVolume* Construct() override;

    /// Returns the logical volume of the scoring slab so the
    /// SteppingAction can identify it by pointer comparison.
    static G4LogicalVolume* GetScoringLogical() { return fScoringLV; }

private:
    static G4LogicalVolume* fScoringLV;
};

#endif