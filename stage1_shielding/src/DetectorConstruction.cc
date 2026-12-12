#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4Material.hh"
#include "G4Element.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"

// static member init
G4LogicalVolume* DetectorConstruction::fScoringLV = nullptr;

DetectorConstruction::DetectorConstruction()  {}
DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    const G4bool checkOverlaps = true;
    G4NistManager* nist = G4NistManager::Instance();

    // ===========================================================
    //  MATERIALS
    // ===========================================================

    // Vacuum world
    G4Material* vacuum = nist->FindOrBuildMaterial("G4_Galactic");

    // Borated water in core (light water + ~0.7 wt% H3BO3 ~= 1200 ppm boron).
    // Geant4 stock G4_WATER is fine for transport; boric acid changes
    // thermal capture but barely affects fast-neutron transport.
    G4Material* water = nist->FindOrBuildMaterial("G4_WATER");

    // Stainless steel for baffle / barrel.
    // 08Kh18N10T Russian grade (~AISI 304 equivalent).
    G4Material* ssteel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");

    // Low-alloy ferritic steel for the RPV (15Kh2NMFAA).
    // Approximate composition: Fe (97 %) + Cr (2 %) + Mo (0.5 %) + Ni (0.5 %).
    G4Element* elFe = nist->FindOrBuildElement("Fe");
    G4Element* elCr = nist->FindOrBuildElement("Cr");
    G4Element* elMo = nist->FindOrBuildElement("Mo");
    G4Element* elNi = nist->FindOrBuildElement("Ni");
    G4Material* rpvSteel = new G4Material("RPVSteel_15Kh2NMFAA",
                                          7.85*g/cm3, 4);
    rpvSteel->AddElement(elFe, 0.970);
    rpvSteel->AddElement(elCr, 0.020);
    rpvSteel->AddElement(elMo, 0.005);
    rpvSteel->AddElement(elNi, 0.005);

    // Air gap behind the RPV (insulation region)
    G4Material* air = nist->FindOrBuildMaterial("G4_AIR");

    // ===========================================================
    //  LAYER THICKNESSES (z, beam along +z)
    //
    //  NOTE: The downstream biological concrete shield has been
    //  removed.  Even with the SteppingAction's +z direction filter,
    //  the 1 m concrete slab acts as a strong neutron reflector and
    //  moderator: a non-negligible fraction of neutrons reaching the
    //  concrete down-scatter, then re-cross the scoring plane in +z
    //  at low energy, polluting the scored spectrum.  Since the
    //  concrete sits *downstream* of the scoring plane, it does not
    //  contribute to the upstream-propagation physics we want to
    //  characterise, and removing it gives a clean fast-neutron
    //  source spectrum for Stage 2.
    // ===========================================================
    const G4double t_waterGap = 3.0   * mm;
    const G4double t_baffle   = 70.0  * mm;
    const G4double t_bbGap    = 50.0  * mm;
    const G4double t_barrel   = 60.0  * mm;
    const G4double t_dcomer   = 220.0 * mm;
    const G4double t_rpv      = 197.5 * mm;
    const G4double t_scoring  = 1.0   * um;     // virtual: very thin
    const G4double t_airGap   = 100.0 * mm;

    const G4double total_z =
        t_waterGap + t_baffle + t_bbGap + t_barrel + t_dcomer +
        t_rpv + t_scoring + t_airGap;

    // Lateral dimensions: large enough to be effectively infinite vs.
    // the radial straggling of MeV-scale fast neutrons (~few cm).
    const G4double lat = 50.0 * cm;     // half-side: 25 cm

    // ===========================================================
    //  WORLD VOLUME
    // ===========================================================
    const G4double worldXY = 60.0 * cm;
    const G4double worldZ  = total_z + 20.0 * cm;

    G4Box* solidWorld = new G4Box("World", 0.5*worldXY, 0.5*worldXY, 0.5*worldZ);
    G4LogicalVolume* logicWorld =
        new G4LogicalVolume(solidWorld, vacuum, "World");
    logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());

    G4VPhysicalVolume* physWorld =
        new G4PVPlacement(nullptr, G4ThreeVector(0,0,0),
                          logicWorld, "World", nullptr,
                          false, 0, checkOverlaps);

    // ===========================================================
    //  LAYER PLACEMENT (cursor walks downstream from z=0)
    // ===========================================================
    G4double zCursor = -0.5 * total_z;     // primary source sits at z = 0

    auto placeSlab = [&](const G4String& name,
                         G4double thickness,
                         G4Material* mat,
                         const G4Colour& colour) -> G4LogicalVolume*
    {
        G4Box* solid = new G4Box(name,
                                 0.5*lat, 0.5*lat, 0.5*thickness);
        G4LogicalVolume* lv = new G4LogicalVolume(solid, mat, name);

        G4VisAttributes* vis = new G4VisAttributes(colour);
        vis->SetForceSolid(true);
        lv->SetVisAttributes(vis);

        new G4PVPlacement(nullptr,
                          G4ThreeVector(0, 0, zCursor + 0.5*thickness),
                          lv, name, logicWorld,
                          false, 0, checkOverlaps);
        zCursor += thickness;
        return lv;
    };

    placeSlab("WaterGap",         t_waterGap, water,         G4Colour(0.4, 0.7, 0.9, 0.55));
    placeSlab("CoreBaffle",       t_baffle,   ssteel,        G4Colour(0.5, 0.5, 0.6, 0.85));
    placeSlab("BaffleBarrelGap",  t_bbGap,    water,         G4Colour(0.4, 0.7, 0.9, 0.55));
    placeSlab("CoreBarrel",       t_barrel,   ssteel,        G4Colour(0.5, 0.5, 0.6, 0.85));
    placeSlab("Downcomer",        t_dcomer,   water,         G4Colour(0.4, 0.7, 0.9, 0.55));
    placeSlab("RPV",              t_rpv,      rpvSteel,      G4Colour(0.30, 0.30, 0.35, 0.95));

    // SCORING SLAB — vacuum, very thin. The SteppingAction watches
    // for neutrons entering this volume.
    fScoringLV = placeSlab("ScoringSlab", t_scoring, vacuum,
                           G4Colour(1.0, 1.0, 0.0, 0.5));

    placeSlab("AirGap",           t_airGap,   air,           G4Colour(0.95, 0.95, 0.95, 0.20));

    // Biological concrete shield REMOVED — see note at top.

    // ===========================================================
    //  SUMMARY
    // ===========================================================
    G4cout << "\n========================================================\n"
           << "  STAGE 1 GEOMETRY: VVER-1200 RADIAL SLAB\n"
           << "  (biological shield removed to avoid backscatter)\n"
           << "========================================================\n"
           << "  Source position:  z = 0 (core periphery)\n"
           << "  Layer            thickness  z_centre\n"
           << "  ----             ---------  --------\n";
    G4double zc = 0.0;
    auto reportLayer = [&](const char* n, G4double t) {
        G4cout << "  " << n
               << "    " << t/mm << " mm"
               << "    " << (zc + 0.5*t)/mm << " mm\n";
        zc += t;
    };
    reportLayer("WaterGap        ", t_waterGap);
    reportLayer("CoreBaffle      ", t_baffle);
    reportLayer("BaffleBarrelGap ", t_bbGap);
    reportLayer("CoreBarrel      ", t_barrel);
    reportLayer("Downcomer       ", t_dcomer);
    reportLayer("RPV             ", t_rpv);
    reportLayer("ScoringSlab     ", t_scoring);
    reportLayer("AirGap          ", t_airGap);
    G4cout << "\n  Scoring plane at z = "
           << (t_waterGap + t_baffle + t_bbGap + t_barrel +
               t_dcomer + t_rpv + 0.5*t_scoring)/mm
           << " mm  (just behind RPV)\n"
           << "  Total z extent  = " << total_z/mm << " mm\n"
           << "  Lateral extent  = " << lat/cm << " cm\n"
           << "========================================================\n"
           << G4endl;

    return physWorld;
}