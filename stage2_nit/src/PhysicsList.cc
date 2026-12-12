#include "PhysicsList.hh"
#include "G4SystemOfUnits.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4IonPhysics.hh"
#include "G4HadronPhysicsShielding.hh"
#include "G4EmExtraPhysics.hh"
#include "G4DecayPhysics.hh"
#include "G4RadioactiveDecayPhysics.hh"
#include "G4HadronElasticPhysicsHP.hh"
#include "G4StoppingPhysics.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4VPhysicsConstructor.hh"

PhysicsList::PhysicsList()
    : G4VModularPhysicsList()
{
    SetVerboseLevel(0);

    // =========================================================
    // SHIELDING-BASED PHYSICS LIST
    // ─────────────────────────────────────────────────────────
    // Built from the same components as the Geant4 "Shielding"
    // reference list, but assembled manually so we can swap
    // EM physics to option4 for best proton dE/dx accuracy.
    //
    // Components:
    //   G4HadronPhysicsShielding — inelastic hadronic physics
    //     with HP neutron data (ENDF/B) below 20 MeV
    //   G4HadronElasticPhysicsHP — elastic scattering with HP
    //     (critical for n-p elastic recoil protons)
    //   G4EmStandardPhysics_option4 — best EM (Livermore/Penelope)
    //   G4EmExtraPhysics — gamma-nuclear, muon-nuclear
    //   G4DecayPhysics — particle decays
    //   G4RadioactiveDecayPhysics — radioactive isotope decay
    //   G4StoppingPhysics — capture at rest (pi-, mu-, etc.)
    //   G4IonPhysics — ion transport (alpha, Li-7 from boron)
    //   G4NeutronTrackingCut — kills neutrons below threshold
    //     after a time limit (prevents infinite thermalization)
    //   G4StepLimiterPhysics — respects thin layer boundaries
    // =========================================================

    // ── Hadron inelastic (Shielding variant with HP) ──────────
    RegisterPhysics(new G4HadronPhysicsShielding(0));

    // ── Hadron elastic with HP ────────────────────────────────
    // Uses NeutronHP elastic data — essential for accurate
    // n-p elastic scattering below 20 MeV
    RegisterPhysics(new G4HadronElasticPhysicsHP(0));

    // ── EM PHYSICS: option4 (Livermore + Penelope) ────────────
    // Most accurate proton dE/dx, Bragg peak, and
    // gamma interactions (Compton, photoelectric, pair)
    RegisterPhysics(new G4EmStandardPhysics_option4(0));

    // ── Extra EM processes ────────────────────────────────────
    // Gamma-nuclear and muon-nuclear reactions
    // Relevant for high-energy gamma background
    RegisterPhysics(new G4EmExtraPhysics(0));

    // ── Particle decays ───────────────────────────────────────
    RegisterPhysics(new G4DecayPhysics(0));

    // ── Radioactive decay ─────────────────────────────────────
    RegisterPhysics(new G4RadioactiveDecayPhysics(0));

    // ── Stopping physics ──────────────────────────────────────
    // Capture at rest for negative hadrons and muons
    RegisterPhysics(new G4StoppingPhysics(0));

    // ── Ion physics ───────────────────────────────────────────
    // Transport of alpha, Li-7, deuterons, tritons
    // Handles products from 10B(n,α)7Li in boron converter
    RegisterPhysics(new G4IonPhysics(0));

    // ── Neutron tracking cut ──────────────────────────────────
    // Kills neutrons that thermalize and bounce around too long
    // Default: 10 μs time cut — prevents infinite loops
    RegisterPhysics(new G4NeutronTrackingCut(0));

    // ── Step limiter ──────────────────────────────────────────
    // Critical for 70 μm thin emulsion layers
    RegisterPhysics(new G4StepLimiterPhysics());
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts()
{
    SetCutsWithDefault();

    // =========================================================
    // PRODUCTION CUTS — tuned for 70 μm emulsion layers
    // ─────────────────────────────────────────────────────────
    // Cut = minimum range a secondary must have to be produced.
    // Must be smaller than the thinnest sensitive volume (70 μm).
    //
    // Proton / ion cuts: 10 μm
    //   → well below the 70 μm layer thickness
    //   → ensures low-energy recoil protons are tracked
    //
    // EM cuts (e-, e+, gamma): 20 μm
    //   → must be < 70 μm so Compton electrons from gamma
    //     background are produced inside emulsion layers
    //   → 20 μm balances accuracy vs. speed
    // =========================================================
    SetCutValue(10.0 * um, "proton");
    SetCutValue(10.0 * um, "deuteron");
    SetCutValue(10.0 * um, "alpha");
    SetCutValue(10.0 * um, "GenericIon");

    SetCutValue(20.0 * um, "gamma");
    SetCutValue(20.0 * um, "e-");
    SetCutValue(20.0 * um, "e+");
}