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
    void SetVoxelNumX( G4int num ) { nvoxel_x = num; }
    void SetVoxelNumY( G4int num ) { nvoxel_y = num; }
    void SetZSeg( G4int num ) { nvoxel_z = num; }
    G4Material* MakePCB();
    G4Material* MakeASICCables();

    G4double GetPitchSize() const { return voxel_size_x; }
    G4int GetFiberNum() const {return nvoxel_x; }
    G4int GetVoxelNumX() const { return nvoxel_x; }
    G4int GetVoxelNumY() const { return nvoxel_y; }
    G4int GetVoxelNumZ() const { return nvoxel_z; }
    G4double GetVoxelSizeX() const { return voxel_size_x; }
    G4double GetVoxelSizeY() const { return voxel_size_y; }
    G4double GetVoxelDepth() const {
        return 2. * GetCassetteLayerThickness() + GetScintLayerThickness()
             + GetPCBLayerThickness() + GetASICCablesLayerThickness()
             + GetAbsorberLayerThickness();
    }
    G4double GetCassetteLayerThickness() const { return 2. * mm; }
    G4double GetScintLayerThickness() const { return 3. * mm; }
    G4double GetPCBLayerThickness() const { return 2. * mm; }
    G4double GetASICCablesLayerThickness() const { return 3. * mm; }
    G4double GetAbsorberLayerThickness() const { return 18 * mm; }
    G4String GetScintillatorMaterialName() const { return "Plastic"; }
    G4String GetAbsorberMaterialName() const { return "STAINLESS-STEEL"; }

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
    G4int nvoxel_x, nvoxel_y, nvoxel_z;


    G4Box       *solidWorld;
    //G4Tubs    *solidSwYMCPsurface;
    //G4Box	*solidCMOSDetector;  

    G4LogicalVolume   *logicWorld;
    G4LogicalVolume   *logicScintLayer;


    G4VPhysicalVolume  *physWorld;
    
    G4Material *matWorld ;
    G4Material *matVacuum;

    G4Material *ZnWO4 ;
    G4Material *matScintLayer;
    G4Material *matSteel;
    G4Material *matPCB;
    G4Material *matASICCables;

    virtual void ConstructSDandField();

};

#endif
