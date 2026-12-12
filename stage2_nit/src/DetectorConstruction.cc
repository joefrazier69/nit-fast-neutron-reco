#include "DetectorConstruction.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"
#include "G4Element.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"

DetectorConstruction::DetectorConstruction() {}
DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    G4bool checkOverlaps = true;
    G4NistManager* nist = G4NistManager::Instance();

    // =========================================================
    //  NIT-ONLY DETECTOR
    //   Stack:  NIT1 (100um) | Base (150um) | NIT2 (100um)
    //   Total emulsion: 200 um   Total stack: 350 um
    // =========================================================
    G4double plate_X = 5.0 * cm;
    G4double plate_Y = 5.0 * cm;

    G4double nit_Z  = 100.0 * um;
    G4double base_Z = 150.0 * um;

    G4double stack_Z = 2 * nit_Z + base_Z;     // 350 um

    G4double world_XY = 10.0 * cm;
    G4double world_Z  = 40.0 * cm;

    // =========================================================
    // Materials
    // =========================================================
    G4Material* vacuum = nist->FindOrBuildMaterial("G4_Galactic");

    G4Element* elH  = new G4Element("Hydrogen",  "H",  1.,   1.01*g/mole);
    G4Element* elC  = new G4Element("Carbon",    "C",  6.,  12.01*g/mole);
    G4Element* elN  = new G4Element("Nitrogen",  "N",  7.,  14.01*g/mole);
    G4Element* elO  = new G4Element("Oxygen",    "O",  8.,  16.00*g/mole);
    G4Element* elNa = new G4Element("Sodium",    "Na", 11., 22.99*g/mole);
    G4Element* elS  = new G4Element("Sulphur",   "S",  16., 32.07*g/mole);
    G4Element* elK  = new G4Element("Potassium", "K",  19., 39.10*g/mole);
    G4Element* elBr = new G4Element("Bromine",   "Br", 35., 79.90*g/mole);
    G4Element* elAg = new G4Element("Silver",    "Ag", 47., 107.87*g/mole);
    G4Element* elI  = new G4Element("Iodine",    "I",  53., 126.91*g/mole);
    G4Element* elAu = new G4Element("Gold",      "Au", 79., 196.97*g/mole);

    // NIT emulsion (Nagoya, 2.80 g/cm3, 11 elements) — unchanged composition
    G4Material* nit = new G4Material("NITem", 2.80*g/cm3, 11);
    nit->AddElement(elAg, 0.3440);
    nit->AddElement(elBr, 0.2944);
    nit->AddElement(elI,  0.0098);
    nit->AddElement(elC,  0.1929);
    nit->AddElement(elN,  0.0340);
    nit->AddElement(elO,  0.0754);
    nit->AddElement(elH,  0.0196);
    nit->AddElement(elS,  0.0050);
    nit->AddElement(elNa, 0.0008);
    nit->AddElement(elAu, 0.0228);
    nit->AddElement(elK,  0.0013);

    G4Material* base = nist->FindOrBuildMaterial("G4_POLYSTYRENE");

    // =========================================================
    // World volume
    // =========================================================
    G4Box* solidWorld = new G4Box("World", 0.5*world_XY, 0.5*world_XY, 0.5*world_Z);
    G4LogicalVolume* logicWorld = new G4LogicalVolume(solidWorld, vacuum, "World");
    logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());

    G4VPhysicalVolume* physWorld = new G4PVPlacement(
        0, G4ThreeVector(), logicWorld, "World", 0, false, 0, checkOverlaps);

    // =========================================================
    // Visualization
    // =========================================================
    G4VisAttributes* nitVis = new G4VisAttributes(G4Colour(0.0, 1.0, 0.0, 0.9));
    nitVis->SetForceSolid(true);
    G4VisAttributes* baseVis = new G4VisAttributes(G4Colour(0.6, 0.8, 1.0, 0.5));
    baseVis->SetForceSolid(true);

    // =========================================================
    // Stack:  NIT1 (100um) | Base (150um) | NIT2 (100um)
    //
    // IMPORTANT: volume names "NITLayer1" / "NITLayer2" must match
    // those used by SteppingAction.cc for layer identification.
    // =========================================================
    G4double zCursor = -0.5 * stack_Z;

    // 1. Front NIT (100 um)
    {
        G4Box* solid = new G4Box("NITLayer", 0.5*plate_X, 0.5*plate_Y, 0.5*nit_Z);
        G4LogicalVolume* lv = new G4LogicalVolume(solid, nit, "NITLayer1");
        lv->SetVisAttributes(nitVis);
        new G4PVPlacement(0, G4ThreeVector(0, 0, zCursor + 0.5*nit_Z),
                          lv, "NITLayer1", logicWorld, false, 0, checkOverlaps);
        zCursor += nit_Z;
    }

    // 2. Plastic base (150 um)
    {
        G4Box* solid = new G4Box("PlasticBase", 0.5*plate_X, 0.5*plate_Y, 0.5*base_Z);
        G4LogicalVolume* lv = new G4LogicalVolume(solid, base, "PlasticBase1");
        lv->SetVisAttributes(baseVis);
        new G4PVPlacement(0, G4ThreeVector(0, 0, zCursor + 0.5*base_Z),
                          lv, "PlasticBase1", logicWorld, false, 0, checkOverlaps);
        zCursor += base_Z;
    }

    // 3. Back NIT (100 um)
    {
        G4Box* solid = new G4Box("NITLayer", 0.5*plate_X, 0.5*plate_Y, 0.5*nit_Z);
        G4LogicalVolume* lv = new G4LogicalVolume(solid, nit, "NITLayer2");
        lv->SetVisAttributes(nitVis);
        new G4PVPlacement(0, G4ThreeVector(0, 0, zCursor + 0.5*nit_Z),
                          lv, "NITLayer2", logicWorld, false, 1, checkOverlaps);
        zCursor += nit_Z;
    }

    G4cout << "\n============================================\n"
           << "  SINGLE-EMULSION DETECTOR (NIT only)\n"
           << "============================================\n"
           << "    NIT1:   " << nit_Z/um  << " um  (2.80 g/cm3)\n"
           << "    Base:   " << base_Z/um << " um  (polystyrene)\n"
           << "    NIT2:   " << nit_Z/um  << " um  (2.80 g/cm3)\n"
           << "  Total:    " << stack_Z/um << " um\n"
           << "  Face:     5 x 5 cm\n"
           << "============================================\n" << G4endl;

    return physWorld;
}