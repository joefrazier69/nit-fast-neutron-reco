# Fast-neutron energy reconstruction in the Nano Imaging Tracker (NIT)

Simulation and analysis code for:

> A.M. Güler, M. Boyacıoğlu, *Fast Neutron Energy Reconstruction in the Nano
> Imaging Tracker Using Deep Learning*, Radiation Measurements (ICNTRM2026
> special issue), in preparation.

The study has two Geant4 steps and one analysis step:

1. **Step 1, reactor shielding** (`stage1_shielding/`). Watt-spectrum fission
   neutrons pass through a slab model of the VVER-1200 radial structure (water
   gap, core baffle, water gap, core barrel, downcomer, RPV, air gap). Neutrons
   crossing the scoring plane behind the RPV are histogrammed.
2. **Step 2, NIT detector** (`stage2_nit/`). The Step-1 spectrum irradiates a
   5 cm × 5 cm stack of two 100 µm NIT layers on a 150 µm polystyrene base,
   with a gamma background. Recoil-proton tracks are written to an ntuple.
3. **Analysis** (`analysis/`). Detection efficiency, the classical angle and
   track-length estimates, and the residual neural network (ResNet).

## Repository layout

```
stage1_shielding/     Step 1: Geant4 code, CMakeLists.txt, run.mac, vis.mac
stage1_to_stage2.py   converts the Step-1 histogram into the Step-2 source file
stage2_nit/           Step 2: Geant4 code, CMakeLists.txt, macros/ (test1.mac,
                      vis.mac), stage2_source.dat (the Step-1 spectrum used in
                      the paper)
analysis/
  efficiency_NIT.C    detection efficiency vs true neutron energy (ROOT macro)
  nn_AB.py            classical estimates and ResNet training/evaluation
```

## Requirements

- Geant4 11.2.1 (with UI and visualisation drivers) and CMake ≥ 3.16
  (the paper used CMake 3.28 and GCC 13 on Linux)
- ROOT 6 (needed to build Step 2 and for `efficiency_NIT.C`)
- Python 3 with `numpy`, `pandas`, `scipy`, `matplotlib`, `scikit-learn`,
  `uproot` and `torch`

## How to run

### Step 1: reactor shielding

```bash
cd stage1_shielding && mkdir build && cd build
cmake .. && make -j
./stage1_shielding run.mac          # writes STAGE1_spectrum.root
```

### Hand-off to Step 2

```bash
python3 stage1_to_stage2.py stage1_shielding/build/STAGE1_spectrum.root \
        > stage2_nit/stage2_source.dat
```

The `stage2_source.dat` used for the paper (23 038 scored neutrons from 10⁷
source neutrons) is already included.

### Step 2: NIT detector

```bash
cd stage2_nit && mkdir build && cd build
cmake .. && make -j                 # also copies macros/*.mac into build/
cp ../stage2_source.dat .
./emulsion test1.mac                # 5×10⁷ events, writes EMULSION_output.root
```

Running either program without a macro opens the interactive visualisation
(`vis.mac`).

### Analysis

```bash
root -l -q 'analysis/efficiency_NIT.C("EMULSION_output.root")'
python3 analysis/nn_AB.py EMULSION_output.root
```

`nn_AB.py` applies the selection (Eₚ > 0.1 MeV at simulation level and track
length ≥ 15 µm), splits the events 70/15/15 (seed 42), trains the ResNet and
writes the figures and the test-set predictions. The network reported in the
paper is "Option B" (17 inputs).

## Notes

- Physics: hadronic part of the Shielding reference list
  (`G4HadronPhysicsShielding`, `G4HadronElasticPhysicsHP`) with
  `G4EmStandardPhysics_option4`.
- The grain count and grain density used as network inputs are modelled from
  the simulated energy deposit (Poisson, 2600 grains per MeV); they are a
  simplified stand-in for a real NIT grain-response model.
- All source files, build files and macros are as used for the paper.
- The Step-2 output file `EMULSION_output.root` is available from the authors
  on request.

## License

MIT, see `LICENSE`.
