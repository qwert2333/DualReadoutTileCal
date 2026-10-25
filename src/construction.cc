#include "construction.hh"
#include <algorithm>
#include <array>
#include <cmath>
#include "G4Element.hh"
#include "G4Material.hh"
#include "G4SDManager.hh"
#include "CADMesh.hh"
#include "G4TessellatedSolid.hh"

#include "G4GeometryManager.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4SolidStore.hh"
#include "G4UIcommand.hh"
#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4VisAttributes.hh"
#include "detector.hh"
#include "G4UserLimits.hh"

#include "G4Tubs.hh"
#include "G4UnionSolid.hh"
#include "G4SubtractionSolid.hh"
#include "G4MultiUnion.hh"

#include "G4MaterialPropertiesTable.hh"
#include "G4OpticalSurface.hh"
#include "G4LogicalBorderSurface.hh"

// Local parameters

MyDetectorConstruction::MyDetectorConstruction() : G4VUserDetectorConstruction()
{
    nist = G4NistManager::Instance();
    logicScintLayer = nullptr;
    matScintLayer = nullptr;
    matSteel = nullptr;
    matPCB = nullptr;
    matASICCables = nullptr;

    //Define a UI Messenger to allow runtime material selection
    fMessenger = new G4GenericMessenger(this, "/detector/", "Detector Control");

    DefineDim(fMessenger);
    DefineMaterials(fMessenger);

}



MyDetectorConstruction::~MyDetectorConstruction(){}



// =================================================================================
//
// ======                   Define dimensions
//
// =================================================================================


void MyDetectorConstruction::DefineDim(G4GenericMessenger* fMessenger)
{

    worldSize = 500 * cm;
    voxel_size_x = 30.*mm;
    voxel_size_y = 30.*mm;
    nvoxel_x = 14;
    nvoxel_y = 14;
    nvoxel_z = 25;


    fMessenger->DeclareMethodWithUnit("ModuleSize", "mm", &MyDetectorConstruction::SetModuleSize)
        .SetGuidance("Set square voxel transverse size")
        .SetParameterName("voxelSize", true)
        .SetStates(G4State_PreInit, G4State_Idle);

    fMessenger->DeclareMethodWithUnit("VoxelSizeX", "mm", &MyDetectorConstruction::SetVoxelSizeX)
        .SetGuidance("Set voxel x size")
        .SetParameterName("voxelSizeX", true)
        .SetStates(G4State_PreInit, G4State_Idle);

    fMessenger->DeclareMethodWithUnit("VoxelSizeY", "mm", &MyDetectorConstruction::SetVoxelSizeY)
        .SetGuidance("Set voxel y size")
        .SetParameterName("voxelSizeY", true)
        .SetStates(G4State_PreInit, G4State_Idle);

    fMessenger->DeclareMethod("VoxelNumX", &MyDetectorConstruction::SetVoxelNumX)
        .SetGuidance("Set number of voxels in x")
        .SetParameterName("voxelNumX", true)
        .SetStates(G4State_PreInit, G4State_Idle);

    fMessenger->DeclareMethod("VoxelNumY", &MyDetectorConstruction::SetVoxelNumY)
        .SetGuidance("Set number of voxels in y")
        .SetParameterName("voxelNumY", true)
        .SetStates(G4State_PreInit, G4State_Idle);

    fMessenger->DeclareMethod("ZSegNum", &MyDetectorConstruction::SetZSeg)
        .SetGuidance("Set number of voxels in z")
        .SetParameterName("ZSegNum", true)
        .SetStates(G4State_PreInit, G4State_Idle);


}



// =================================================================================
//
// ======                   Define materials
//
// =================================================================================
 
G4Material* MyDetectorConstruction::MakeScintillator(){
    auto* elH = nist->FindOrBuildElement("H");
    auto* elC = nist->FindOrBuildElement("C");

    const G4double density = 1.06 * g / cm3;
    auto* mat = new G4Material("G4_POLYSTYRENE", density, 2, kStateSolid);
    mat->AddElement(elH, 0.077418);
    mat->AddElement(elC, 0.922582);
    mat->GetIonisation()->SetMeanExcitationEnergy(68.7 * eV);
    mat->GetIonisation()->SetBirksConstant(0.126 * mm / MeV);

    const G4int nEntries = 3;
    G4double photonEnergy[nEntries] = {2.0 * eV, 2.5 * eV, 3.5 * eV};
    G4double rindex[nEntries] = {1.58, 1.58, 1.59};
    G4double absLength[nEntries] = {200. * cm, 200. * cm, 200. * cm};
    G4double scintSpectrum[nEntries] = {0.1, 1.0, 0.1};

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, scintSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 62 / MeV);  
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 2.1 * ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakeBGO()
{
    auto* elBi = nist->FindOrBuildElement("Bi");
    auto* elGe = nist->FindOrBuildElement("Ge");
    auto* elO = nist->FindOrBuildElement("O");

    auto* mat = new G4Material("BGO", 7.13 * g / cm3, 3, kStateSolid);
    mat->AddElement(elBi, 4);
    mat->AddElement(elGe, 3);
    mat->AddElement(elO, 12);
    mat->GetIonisation()->SetBirksConstant(0.010 * mm / MeV);

    const G4int nEntries = 5;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        2.755 * eV,  // 450 nm
        3.100 * eV   // 400 nm
    };
    G4double rindex[nEntries] = {2.10, 2.12, 2.15, 2.17, 2.20};
    G4double absLength[nEntries] = {100. * cm, 100. * cm, 80. * cm, 60. * cm, 30. * cm};
    G4double scintSpectrum[nEntries] = {0.05, 0.35, 1.00, 0.75, 0.10};

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, scintSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 8500. / MeV);
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 300. * ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakeZnWO4()
{
    auto* elZn = nist->FindOrBuildElement("Zn");
    auto* elW = nist->FindOrBuildElement("W");
    auto* elO = nist->FindOrBuildElement("O");

    auto* mat = new G4Material("ZnWO4", 7.87 * g / cm3, 3, kStateSolid);
    mat->AddElement(elZn, 1);
    mat->AddElement(elW, 1);
    mat->AddElement(elO, 4);
    mat->GetIonisation()->SetBirksConstant(0.010 * mm / MeV);

    const G4int nEntries = 5;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        2.755 * eV,  // 450 nm
        3.100 * eV   // 400 nm
    };
    G4double rindex[nEntries] = {2.08, 2.10, 2.13, 2.15, 2.18};
    G4double absLength[nEntries] = {80. * cm, 80. * cm, 60. * cm, 40. * cm, 20. * cm};
    G4double scintSpectrum[nEntries] = {0.02, 0.20, 0.85, 1.00, 0.20};

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, scintSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 13000. / MeV);
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 14000. * ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakeBaF2()
{
    auto* elBa = nist->FindOrBuildElement("Ba");
    auto* elF = nist->FindOrBuildElement("F");

    auto* mat = new G4Material("BaF2", 4.88 * g / cm3, 2, kStateSolid);
    mat->AddElement(elBa, 1);
    mat->AddElement(elF, 2);
    mat->GetIonisation()->SetBirksConstant(0.010 * mm / MeV);

    const G4int nEntries = 6;
    G4double photonEnergy[nEntries] = {
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        3.100 * eV,  // 400 nm
        3.542 * eV,  // 350 nm
        4.133 * eV,  // 300 nm
        5.636 * eV   // 220 nm
    };
    G4double rindex[nEntries] = {1.47, 1.48, 1.49, 1.50, 1.52, 1.58};
    G4double absLength[nEntries] = {150. * cm, 150. * cm, 120. * cm, 80. * cm, 40. * cm, 15. * cm};
    G4double fastSpectrum[nEntries] = {0.00, 0.00, 0.02, 0.05, 0.35, 1.00};
    G4double slowSpectrum[nEntries] = {0.02, 0.15, 1.00, 0.50, 0.05, 0.00};

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, fastSpectrum, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT2", photonEnergy, slowSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 12000. / MeV);
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 0.8 * ns);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT2", 620. * ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD1", 0.15);
    mpt->AddConstProperty("SCINTILLATIONYIELD2", 0.85);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakeDSBCeGlass()
{
    auto* elBa = nist->FindOrBuildElement("Ba");
    auto* elSi = nist->FindOrBuildElement("Si");
    auto* elO = nist->FindOrBuildElement("O");
    auto* elCe = nist->FindOrBuildElement("Ce");

    auto* mat = new G4Material("DSB_Ce_Glass", 3.70 * g / cm3, 4, kStateSolid);
    // Approximate BaSi2O5 with 0.76 wt% Ce2O3 converted to elemental fractions.
    mat->AddElement(elBa, 0.498306);
    mat->AddElement(elSi, 0.203823);
    mat->AddElement(elO, 0.291382);
    mat->AddElement(elCe, 0.006489);
    // Placeholder. A measured Birks constant is needed for final hadron-response studies.
    mat->GetIonisation()->SetBirksConstant(0.010 * mm / MeV);

    const G4int nEntries = 7;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        2.755 * eV,  // 450 nm
        2.952 * eV,  // 420 nm
        3.100 * eV,  // 400 nm
        3.542 * eV   // 350 nm
    };
    G4double rindex[nEntries] = {1.60, 1.62, 1.64, 1.66, 1.67, 1.68, 1.71};
    G4double absLength[nEntries] = {
        100. * cm, 100. * cm, 80. * cm, 50. * cm, 50. * cm, 30. * cm, 10. * cm
    };
    G4double scintSpectrum[nEntries] = {0.00, 0.02, 0.25, 1.00, 0.85, 0.45, 0.05};

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, scintSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 1300. / MeV);
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 80. * ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakeScintGlass()
{
    auto* elSi = nist->FindOrBuildElement("Si");
    auto* elO = nist->FindOrBuildElement("O");
    auto* elB = nist->FindOrBuildElement("B");
    auto* elF = nist->FindOrBuildElement("F");
    auto* elGd = nist->FindOrBuildElement("Gd");
    auto* elCe = nist->FindOrBuildElement("Ce");
    auto* elGe = nist->FindOrBuildElement("Ge");

    auto* mat = new G4Material("ScintGlass", 6.0 * g / cm3, 7, kStateSolid);
    mat->AddElement(elSi, 10);
    mat->AddElement(elO, 192);
    mat->AddElement(elB, 50);
    mat->AddElement(elF, 93);
    mat->AddElement(elGd, 88);
    mat->AddElement(elCe, 1);
    mat->AddElement(elGe, 5);
    // Placeholder until measured quenching data are available for this glass.
    mat->GetIonisation()->SetBirksConstant(0.010 * mm / MeV);

    // const G4int nEntries = 7;
    // G4double photonEnergy[nEntries] = {
    //     1.771 * eV,  // 700 nm
    //     2.066 * eV,  // 600 nm
    //     2.480 * eV,  // 500 nm
    //     2.755 * eV,  // 450 nm
    //     2.952 * eV,  // 420 nm
    //     3.100 * eV,  // 400 nm
    //     3.542 * eV   // 350 nm
    // };
    // // Parameterized Ce/Gd glass optical properties. Replace with measured
    // // dispersion and attenuation curves for final performance studies.
    // G4double rindex[nEntries] = {1.67, 1.70, 1.74, 1.77, 1.79, 1.80, 1.84};
    // G4double absLength[nEntries] = {
    //     80. * cm, 80. * cm, 60. * cm, 50. * cm, 50. * cm, 30. * cm, 10. * cm
    // };
    // G4double scintSpectrum[nEntries] = {0.00, 0.02, 0.25, 1.00, 0.85, 0.45, 0.05};

    auto* mpt = new G4MaterialPropertiesTable();
    // mpt->AddProperty("RINDEX", photonEnergy, rindex, nEntries);
    // mpt->AddProperty("ABSLENGTH", photonEnergy, absLength, nEntries);
    // mpt->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy, scintSpectrum, nEntries);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 1000. / MeV);
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);
    // mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 80. * ns);
    // mpt->AddConstProperty("SCINTILLATIONYIELD1", 1.0);
    mat->SetMaterialPropertiesTable(mpt);

    return mat;
}

G4Material* MyDetectorConstruction::MakePbF2(){
    auto* elPb = nist->FindOrBuildElement("Pb");
    auto* elF  = nist->FindOrBuildElement("F");

    const G4double density = 7.77 * g / cm3;
    auto* mat = new G4Material("PbF2", density, 2);
    mat->AddElement(elPb, 1);
    mat->AddElement(elF,  2);

    // Assign rindex in wavelength. Reference: https://refractiveindex.info/?shelf=main&book=PbF2&page=Malitson. 
    // Same reference for sapphire and quartz. 
    const G4int nEntries = 5;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        3.100 * eV,  // 400 nm
        4.133 * eV   // 300 nm
    };

    G4double rindex[nEntries] = {
      1.755,  // 700 nm
      1.765,  // 600 nm
      1.782,  // 500 nm
      1.818,  // 400 nm
      1.937   // 300 nm
    };

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX",    photonEnergy, rindex,    nEntries);
    mat->SetMaterialPropertiesTable(mpt);

    return mat; 
}

G4Material* MyDetectorConstruction::MakeSapphire(){
    auto* elAl = nist->FindOrBuildElement("Al");
    auto* elO = nist->FindOrBuildElement("O");

    const G4double density = 3.97 * g / cm3;

    auto* mat = new G4Material("Sapphire", density, 2);
    mat->AddElement(elAl, 2);
    mat->AddElement(elO,  3);

    const G4int nEntries = 5;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        3.100 * eV,  // 400 nm
        4.133 * eV   // 300 nm
    };

    // Approximate ordinary refractive index for sapphire.
    // Sapphire is birefringent; this ignores ordinary/extraordinary splitting.
    G4double rindex[nEntries] = {
        1.76,  // 700 nm
        1.77,  // 600 nm
        1.77,  // 500 nm
        1.79,  // 400 nm
        1.81   // 300 nm
    };

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX",    photonEnergy, rindex,    nEntries);
    mat->SetMaterialPropertiesTable(mpt);

    return mat; 
}

G4Material* MyDetectorConstruction::MakeQuartz(){
    auto* elSi = nist->FindOrBuildElement("Si");
    auto* elO = nist->FindOrBuildElement("O");

    const G4double density = 2.20 * g / cm3;

    auto* mat = new G4Material("FusedQuartz", density, 2);
    mat->AddElement(elSi, 1);
    mat->AddElement(elO,  2);

    const G4int nEntries = 5;
    G4double photonEnergy[nEntries] = {
        1.771 * eV,  // 700 nm
        2.066 * eV,  // 600 nm
        2.480 * eV,  // 500 nm
        3.100 * eV,  // 400 nm
        4.133 * eV   // 300 nm
    };

    // Approximate fused silica dispersion.
    G4double rindex[nEntries] = {
        1.455,  // 700 nm
        1.458,  // 600 nm
        1.462,  // 500 nm
        1.470,  // 400 nm
        1.488   // 300 nm
    };

    auto* mpt = new G4MaterialPropertiesTable();
    mpt->AddProperty("RINDEX",    photonEnergy, rindex,    nEntries);
    mat->SetMaterialPropertiesTable(mpt);

    return mat; 
}

G4Material* MyDetectorConstruction::MakeBrass()
{
    auto* elCu = nist->FindOrBuildElement("Cu");
    auto* elZn = nist->FindOrBuildElement("Zn");

    const G4double density = 8.53 * g / cm3;
    auto* mat = new G4Material("Brass", density, 2, kStateSolid);
    mat->AddElement(elCu, 0.7);
    mat->AddElement(elZn, 0.3);

    return mat;
}

G4Material* MyDetectorConstruction::MakePCB()
{
    auto* mat = new G4Material("PCB", 1.7 * g / cm3, 5, kStateSolid);
    // Element mass fractions supplied by the user.
    mat->AddElement(nist->FindOrBuildElement("Si"), 0.180774);
    mat->AddElement(nist->FindOrBuildElement("O"), 0.405633);
    mat->AddElement(nist->FindOrBuildElement("C"), 0.278042);
    mat->AddElement(nist->FindOrBuildElement("H"), 0.0684428);
    mat->AddElement(nist->FindOrBuildElement("Br"), 0.0671091);
    return mat;
}

G4Material* MyDetectorConstruction::MakeASICCables()
{
    auto* silicon = nist->FindOrBuildMaterial("G4_Si");
    auto* copper = nist->FindOrBuildMaterial("G4_Cu");
    // 20% Si + 80% Cu by volume; AddMaterial requires mass fractions.
    const G4double siliconMassPerVolume = 0.20 * silicon->GetDensity();
    const G4double copperMassPerVolume = 0.80 * copper->GetDensity();
    const G4double density = siliconMassPerVolume + copperMassPerVolume;
    auto* mat = new G4Material("ASIC_Cables", density, 2, kStateSolid);
    mat->AddMaterial(silicon, siliconMassPerVolume / density);
    mat->AddMaterial(copper, copperMassPerVolume / density);
    return mat;
}

void MyDetectorConstruction::DefineMaterials(G4GenericMessenger*)
{
    matWorld = nist->FindOrBuildMaterial("G4_AIR");
    matVacuum = nist->FindOrBuildMaterial("G4_Galactic");
    matScintLayer = MakeScintillator();
    matSteel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");
    matPCB = MakePCB();
    matASICCables = MakeASICCables();
}

G4VPhysicalVolume* MyDetectorConstruction::Construct()
{
    G4GeometryManager::GetInstance()->OpenGeometry();
    G4PhysicalVolumeStore::GetInstance()->Clean();
    G4LogicalVolumeStore::GetInstance()->Clean();
    G4SolidStore::GetInstance()->Clean();

    solidWorld = new G4Box("solidWorld", worldSize/2., worldSize/2., worldSize/2.);
    logicWorld = new G4LogicalVolume(solidWorld, matWorld, "logicWorld");
    physWorld = new G4PVPlacement(nullptr, G4ThreeVector(), logicWorld,
                                  "physWorld", nullptr, false, 0, true);
    logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());

    struct Layer {
        const char* name;
        G4double thickness;
        G4Material* material;
        G4int channel;
        G4Colour colour;
    };
    // Keep channel 1 for the scintillator, preserving its existing CellID encoding.
    const std::array<Layer, 6> layers = {{
        {"FrontCassette", GetCassetteLayerThickness(), matSteel, 2, G4Colour(0.55, 0.55, 0.55)},
        {"ScintillatingLayer", GetScintLayerThickness(), matScintLayer, 1, G4Colour(0.0, 0.75, 1.0)},
        {"PCB", GetPCBLayerThickness(), matPCB, 3, G4Colour(0.0, 0.6, 0.2)},
        {"ASICCables", GetASICCablesLayerThickness(), matASICCables, 4, G4Colour(0.8, 0.45, 0.1)},
        {"RearCassette", GetCassetteLayerThickness(), matSteel, 5, G4Colour(0.55, 0.55, 0.55)},
        {"SteelAbsorber", GetAbsorberLayerThickness(), matSteel, 6, G4Colour(0.4, 0.4, 0.4)}
    }};
    std::array<G4LogicalVolume*, 6> logicalLayers;
    G4double voxelDepth = 0.;
    G4double x0PerSamplingUnit = 0.;
    G4double lambdaIPerSamplingUnit = 0.;
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const auto& layer = layers[i];
        const G4String name(layer.name);
        auto* solid = new G4Box(name + "Solid", voxel_size_x/2., voxel_size_y/2., layer.thickness/2.);
        logicalLayers[i] = new G4LogicalVolume(solid, layer.material, name + "Logical");
        logicalLayers[i]->SetVisAttributes(new G4VisAttributes(layer.colour));
        voxelDepth += layer.thickness;
        x0PerSamplingUnit += layer.thickness / layer.material->GetRadlen();
        lambdaIPerSamplingUnit += layer.thickness / layer.material->GetNuclearInterLength();
        G4cout << "--- " << name << ": " << layer.thickness/mm << " mm, "
               << layer.material->GetName() << G4endl;
    }
    logicScintLayer = logicalLayers[1];

    const G4double moduleX = nvoxel_x * voxel_size_x;
    const G4double moduleY = nvoxel_y * voxel_size_y;
    const G4double moduleZ = nvoxel_z * voxelDepth;
    G4cout << "--- Module: " << moduleX/mm << " x " << moduleY/mm << " x " << moduleZ/mm
           << " mm; segmentation: " << nvoxel_x << " x " << nvoxel_y << " x " << nvoxel_z << G4endl;
    G4cout << "--- Sampling unit: " << voxelDepth/mm << " mm, " << x0PerSamplingUnit
           << " X0, " << lambdaIPerSamplingUnit << " lambda_I" << G4endl;
    G4cout << "--- Full detector depth: " << nvoxel_z * x0PerSamplingUnit
           << " X0, " << nvoxel_z * lambdaIPerSamplingUnit << " lambda_I" << G4endl;

    const G4double x0 = -0.5 * moduleX + 0.5 * voxel_size_x;
    const G4double y0 = -0.5 * moduleY + 0.5 * voxel_size_y;
    const G4double z0 = -0.5 * moduleZ;
    const auto cellMax = std::to_string(std::max(std::max(nvoxel_x, nvoxel_y), nvoxel_z));
    const G4int cellMaxCount = std::pow(10, cellMax.length());
    const G4int layerCellOffset = cellMaxCount * cellMaxCount * cellMaxCount;

    for (G4int iz = 0; iz < nvoxel_z; ++iz) {
        for (G4int iy = 0; iy < nvoxel_y; ++iy) {
            for (G4int ix = 0; ix < nvoxel_x; ++ix) {
                const G4int voxelCopyNo = (iz + 1) * cellMaxCount * cellMaxCount
                                       + (iy + 1) * cellMaxCount + (ix + 1);
                G4double layerZMin = z0 + iz * voxelDepth;
                for (std::size_t i = 0; i < layers.size(); ++i) {
                    const auto& layer = layers[i];
                    new G4PVPlacement(nullptr,
                        G4ThreeVector(x0 + ix * voxel_size_x, y0 + iy * voxel_size_y,
                                      layerZMin + 0.5 * layer.thickness),
                        logicalLayers[i], layer.name, logicWorld, false,
                        layer.channel * layerCellOffset + voxelCopyNo, false);
                    layerZMin += layer.thickness;
                }
            }
        }
    }
    return physWorld;
}

void MyDetectorConstruction::ConstructSDandField()
{
    auto* sdManager = G4SDManager::GetSDMpointer();
    auto* sensDetScint = new MySensitiveDetector("ScintillatingLayer");
    sdManager->AddNewDetector(sensDetScint);
    logicScintLayer->SetSensitiveDetector(sensDetScint);
}
