# Dual Readout Tile Calorimeter Simulation

Geant4-based simulation of a sampling dual-readout tile calorimeter.  The active
cell follows a repeated sandwich structure inspired by tile/sampling HCAL
layouts:

```text
scintillating layer + Cherenkov layer + absorber layer
```

The source code focuses on detector construction, optical-photon production,
event-level ROOT output, and truth bookkeeping for electromagnetic and
non-electromagnetic shower components.  Analysis scripts and derived results in
`run*` / `run_*` directories are intentionally not documented here.

## Main Features

- Configurable 3D voxel/tile calorimeter geometry.
- Independent scintillation, Cherenkov, and absorber layers in every sampling
  unit.
- Runtime selection of scintillator, Cherenkov radiator, and absorber material
  from Geant4 macro commands.
- Optical physics enabled through `G4OpticalPhysics`.
- Sensitive detectors attached to scintillation, Cherenkov, and absorber layers.
- Event-level ROOT ntuple with total layer energy, photon counts, per-cell
  vectors, and truth energy decompositions.
- Truth bookkeeping for EM-like shower components using particle ancestry and
  neutral-meson descendants.
- Output ROOT filenames encode geometry, materials, layer thicknesses,
  segmentation, primary particle, and beam energy.

## Source Layout

```text
main.cc                  Batch/visual executable entry point
main_vis.cc              Alternative visualization-oriented entry point
src/construction.cc      Geometry, materials, UI commands, sensitive volumes
src/detector.cc          Sensitive detector and per-cell hit accumulation
src/analysis.cc          ROOT ntuple definition, output naming, run handling
src/MyEventAction.cc     Event-level aggregation and truth bookkeeping
src/MySteppingAction.cc  Step-level photon counters and truth edep routing
src/generator.cc         General Particle Source primary generator
src/action.cc            Geant4 action initialization
src/physics.cc           Local physics-list hook
src/tracking.cc          Tracking-action hook
include/*.hh             Class declarations and hit data structures
macro/*.mac              Example Geant4 macro inputs
```

## Build

The CMake setup expects Geant4 and ROOT to be discoverable in the current
environment.  If a conda environment is used, `CMAKE_PREFIX_PATH` is initialized
from `CONDA_PREFIX` in `CMakeLists.txt`.

```bash
mkdir -p build
cd build
cmake ..
make -j
```

## Run

The executable accepts a Geant4 macro file as the first argument.  If no macro is
given, it defaults to `run/run.mac`.

```bash
./main path/to/config.mac
```

For visualization:

```bash
./main path/to/config.mac -vis
```

The default primary generator is a `G4GeneralParticleSource`, so beam particle,
position, direction, and energy should normally be configured in the macro.

## Detector Configuration Commands

The detector exposes runtime commands under `/detector/`.

Geometry:

```text
/detector/ModuleSize <value> mm
/detector/VoxelSizeX <value> mm
/detector/VoxelSizeY <value> mm
/detector/ScintLayerThickness <value> mm
/detector/CherenkovLayerThickness <value> mm
/detector/AbsorberLayerThickness <value> mm
/detector/VoxelNumX <integer>
/detector/VoxelNumY <integer>
/detector/ZSegNum <integer>
```

Material choices:

```text
/detector/ScintillatorMaterial Plastic
/detector/ScintillatorMaterial BGO
/detector/ScintillatorMaterial ZnWO4
/detector/ScintillatorMaterial BaF2
/detector/ScintillatorMaterial DSB_Ce_Glass
/detector/ScintillatorMaterial ScintGlass

/detector/CherenkovMaterial PbF2
/detector/CherenkovMaterial Quartz
/detector/CherenkovMaterial Sapphire

/detector/AbsorberMaterial STAINLESS-STEEL
/detector/AbsorberMaterial Cu
/detector/AbsorberMaterial Pb
/detector/AbsorberMaterial Tungsten
/detector/AbsorberMaterial Brass
```

Default geometry and materials in the source are:

```text
voxel size:              30 mm x 30 mm
layers per sampling unit: 5 mm scintillator + 5 mm Cherenkov + 20 mm absorber
segmentation:            14 x 14 x 25
scintillator:            Plastic
Cherenkov material:      PbF2
absorber:                Cu
world size:              500 cm
```

## Implemented Materials

Scintillation-layer candidates:

- `Plastic`: polystyrene-like scintillator with Birks constant.
- `BGO`: dense scintillating crystal with optical/scintillation properties.
- `ZnWO4`: dense scintillating crystal with optical/scintillation properties.
- `BaF2`: fast and slow scintillation components.
- `DSB_Ce_Glass`: parameterized Ce-doped barium disilicate glass model.
- `ScintGlass`: Gd/Ce/Ge/F/B/Si/O glass composition with density
  `6.0 g/cm3`.

Cherenkov-layer candidates:

- `PbF2`
- `Quartz`
- `Sapphire`

Absorber candidates:

- Geant4/NIST `G4_STAINLESS-STEEL`, `G4_Cu`, `G4_Pb`, `G4_W`
- local `Brass` model with 70/30 Cu/Zn mass fractions

Notes:

- Birks constants are assigned to the scintillation materials, including the
  plastic scintillator and glass/crystal candidates.
- Several optical/scintillation parameters are parameterized working values,
  not final measured material cards.
- `ScintGlass` currently defines composition, density, Birks constant, and
  scintillation yield.  Its wavelength-dependent `RINDEX`, `ABSLENGTH`, and
  emission spectrum are present as commented placeholders in the source and
  should be filled with measured values before optical-transport performance
  studies.

## Geometry Model

`MyDetectorConstruction::Construct()` builds a regular grid of sampling cells.
For every `(ix, iy, iz)` voxel it places:

```text
ScintillatingLayer
CherenkovLayer
AbsorberLayer
```

The copy number encodes both layer type and voxel index.  During construction,
the code prints:

- module dimensions,
- voxel count and voxel size,
- layer thicknesses,
- chosen materials,
- material radiation length and nuclear interaction length,
- sampling-unit depth in `X0` and `lambda_I`,
- full detector depth in `X0` and `lambda_I`.

## Output ROOT Content

The main event tree is `eventTree`.  It includes:

- primary-particle truth: particle name, energy, direction, and position;
- layer energy deposits: `EdepScintLayer`, `EdepCherenkovLayer`,
  `EdepAbsorberLayer`;
- total optical photon counters: `Nph_Cherenkov`, `Nph_Scintillation`;
- layer-separated photon counters:
  `counter_Cerenkov_ScintLayer`, `counter_Scintillation_ScintLayer`,
  `counter_Cerenkov_CherenkovLayer`,
  `counter_Scintillation_CherenkovLayer`;
- truth deposited energy split by detector region:
  `truthEdepScint*`, `truthEdepCherenkov*`, `truthEdepAbsorber*`;
- full-detector truth split:
  `truthEdepTotal`, `truthEdepEM`, `truthEdepNonEM`, `truthFem`;
- per-cell vectors: `vecCellID`, `vecEdep`, `vecNChren`, `vecNScint`.

The output filename is generated from the current detector and beam settings,
for example:

```text
DualReadoutTileCalo_Voxel30x30mm_ScintPlastic_PbF2_AbsCu_5-5-20mm_N14x14x25_<particle>_<energy>_Run<id>.root
```

In multithreaded runs, worker output files are merged at end of run using
`hadd`.

## Truth EM Bookkeeping

The code labels EM-component tracks event by event.  Primary `gamma`, `e-`, and
`e+` are treated as EM.  Secondaries inherit EM status from an EM parent, and
EM daughters of neutral mesons such as `pi0`, `eta`, and `eta_prime` are also
treated as EM-like.  The stepping action routes non-optical energy deposits to
the corresponding layer totals and truth EM/non-EM accumulators.

This truth definition is intended for detector-response diagnostics.  It is not
a unique theoretical definition of hadronic-shower electromagnetic fraction.

