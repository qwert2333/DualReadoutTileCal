#ifndef CONSTRUCTION_HH
#define CONSTRUCTION_HH

#include "G4VUserDetectorConstruction.hh"
#include "G4SystemOfUnits.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4Sphere.hh"
#include "G4LogicalVolume.hh"
#include "G4VPhysicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4GenericMessenger.hh"
#include "detector.hh"
#include "G4UserLimits.hh"
#include <string>  // ✅ Ensure std::string is included
#include "G4GenericMessenger.hh"  // ✅ Include Geant4 Messenger
#include "G4ThreeVector.hh"




class MyDetectorConstruction : public G4VUserDetectorConstruction
{
public:
    MyDetectorConstruction();
    ~MyDetectorConstruction();
    
    virtual G4VPhysicalVolume *Construct();

    //void SetTargetMaterial(G4String materialName); // ✅ Allows dynamic material selection

    G4Material* MakePbF2() ;
    G4Material* MakeSapphire();
    G4Material* MakeQuartz();
    G4Material* MakeScintillator();
    G4Material* MakeBGO();
    G4Material* MakeZnWO4();
    G4Material* MakeBaF2();
    G4Material* MakeDSBCeGlass();
    G4Material* MakeScintGlass();
    G4Material* MakeBrass();

    void DefineMaterials(G4GenericMessenger* fMessenger);
    void DefineDim(G4GenericMessenger* fMessenger);

    void SetModuleSize( G4double size ) { voxel_size_x = size; voxel_size_y = size; }
    void SetVoxelSizeX( G4double size ) { voxel_size_x = size; }
    void SetVoxelSizeY( G4double size ) { voxel_size_y = size; }
    void SetScintLayerThickness( G4double thickness ) { scint_layer_thick = thickness; }
    void SetCherenkovLayerThickness( G4double thickness ) { cherenkov_layer_thick = thickness; }
    void SetAbsorberLayerThickness( G4double thickness ) { absorber_layer_thick = thickness; }
    void SetVoxelNumX( G4int num ) { nvoxel_x = num; }
    void SetVoxelNumY( G4int num ) { nvoxel_y = num; }
    void SetZSeg( G4int num ) { nvoxel_z = num; }
    void SetScintillatorMaterial( G4String materialName );
    void SetCherenkovMaterial( G4String materialName );
    void SetAbsorberMaterial( G4String materialName );

    G4double GetPitchSize() const { return voxel_size_x; }
    G4int GetFiberNum() const {return nvoxel_x; }
    G4int GetVoxelNumX() const { return nvoxel_x; }
    G4int GetVoxelNumY() const { return nvoxel_y; }
    G4int GetVoxelNumZ() const { return nvoxel_z; }
    G4double GetVoxelSizeX() const { return voxel_size_x; }
    G4double GetVoxelSizeY() const { return voxel_size_y; }
    G4double GetVoxelDepth() const { return scint_layer_thick + cherenkov_layer_thick + absorber_layer_thick; }
    G4double GetScintLayerThickness() const { return scint_layer_thick; }
    G4double GetCherenkovLayerThickness() const { return cherenkov_layer_thick; }
    G4double GetAbsorberLayerThickness() const { return absorber_layer_thick; }
    G4String GetScintillatorMaterialName() const { return scintillator_material_name; }
    G4String GetCherenkovMaterialName() const { return cherenkov_material_name; }
    G4String GetAbsorberMaterialName() const { return absorber_material_name; }

private:
    //std::string targetMaterial;  // Holds the selected material
    //G4String targetMaterialName;  // Stores the selected material
    G4GenericMessenger *fMessenger;  // Messenger for UI commands
    //G4GenericMessenger *fMessengerCMOS;
    //G4ThreeVector fCMOSPosition;
    //G4double gpositionRing ;
    //void DefineCommands();
    G4NistManager* nist;

    //Dimensions
    G4double worldSize;

    G4double voxel_size_x, voxel_size_y;
    G4double scint_layer_thick, cherenkov_layer_thick, absorber_layer_thick;
    G4int nvoxel_x, nvoxel_y, nvoxel_z;

    G4String scintillator_material_name;
    G4String cherenkov_material_name;
    G4String absorber_material_name;

    G4Box       *solidWorld;
    //G4Tubs    *solidSwYMCPsurface;
    //G4Box	*solidCMOSDetector;  

    G4LogicalVolume   *logicWorld;
    G4LogicalVolume   *logicScintLayer;
    G4LogicalVolume   *logicCherenkovLayer;
    G4LogicalVolume   *logicAbsorberLayer;


    G4VPhysicalVolume  *physWorld;
    
    G4Material *matWorld ;
    G4Material *matVacuum;

    G4Material *ZnWO4 ;
    G4Material *matScintLayer;
    G4Material *matCherenkovLayer;
    G4Material *matAbsorberLayer;

    virtual void ConstructSDandField();

};

#endif
