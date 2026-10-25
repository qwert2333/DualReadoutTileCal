#include "analysis.hh"
#include "construction.hh"
#include "G4UnitsTable.hh"
#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include <sstream>

MyRunAction::MyRunAction()
{
    auto* man = G4AnalysisManager::Instance();
    man->CreateNtuple("eventTree", "Plastic scintillator energy deposits");
    man->CreateNtupleIColumn("eventID");
    man->CreateNtupleSColumn("particle");
    man->CreateNtupleDColumn("MCtruth_energy");
    man->CreateNtupleDColumn("MCtruth_dir_x");
    man->CreateNtupleDColumn("MCtruth_dir_y");
    man->CreateNtupleDColumn("MCtruth_dir_z");
    man->CreateNtupleDColumn("MCtruth_pos_x");
    man->CreateNtupleDColumn("MCtruth_pos_y");
    man->CreateNtupleDColumn("MCtruth_pos_z");
    man->CreateNtupleDColumn("EdepScintLayer");
    man->CreateNtupleIColumn("vecCellID", vecCellID);
    man->CreateNtupleDColumn("vecEdep", vecEdep);
    man->FinishNtuple(0);
}

MyRunAction::MyRunAction(MyPrimaryGenerator* PG) : MyRunAction()
{
    fPrimaryGen = PG;
}

MyRunAction::~MyRunAction(){ fPrimaryGen = nullptr; }

void MyRunAction::BeginOfRunAction(const G4Run* run)
{

    std::cout << " \n " << std::endl;
    std::cout << " -------  ENTER in MyRunAction::BeginOfRunAction " << std::endl;
    std::cout << " \n " << std::endl;

    const MyDetectorConstruction* det = static_cast<const MyDetectorConstruction*>(
        G4RunManager::GetRunManager()->GetUserDetectorConstruction());

    if (!det) {
        G4Exception("MyRunAction", "NoDetector", FatalException, "DetectorConstruction not set!");
        return;
    }


    G4int runID = run->GetRunID();
    std::stringstream strRunID;
    strRunID << runID;
    G4AnalysisManager *man3 = G4AnalysisManager::Instance();


    //Create the output Ntuple file

    G4String OutFileName = "DualReadoutTileCalo"; 
    OutFileName += "_Voxel" + std::to_string((int)(det->GetVoxelSizeX()/mm)) + "x"
                + std::to_string((int)(det->GetVoxelSizeY()/mm)) + "mm";
    OutFileName += "_Scint" + det->GetScintillatorMaterialName();
    OutFileName += "_Abs" + det->GetAbsorberMaterialName();
    OutFileName += "_Cassette2-Scint3-PCB2-ASICCuSi3-Cassette2-Abs18mm";
    OutFileName += "_N" + std::to_string(det->GetVoxelNumX()) + "x"
                + std::to_string(det->GetVoxelNumY()) + "x"
                + std::to_string(det->GetVoxelNumZ());
    if(fPrimaryGen){
      OutFileName += "_" + fPrimaryGen->GetParticleGun()->GetParticleDefinition()->GetParticleName();
      OutFileName += "_" + G4String(G4BestUnit(fPrimaryGen->GetParticleGun()->GetCurrentSource()->GetEneDist()->GetMonoEnergy(), "Energy"));
    }

    OutFileName += "_Run" + std::to_string(run->GetRunID()) + ".root";
    while (OutFileName.find(" ") != G4String::npos) {
      OutFileName.erase(OutFileName.find(" "), 1);
    }
    man3->OpenFile(OutFileName);
}

void MyRunAction::EndOfRunAction(const G4Run* run)
{

    std::cout << " \n " << std::endl;
    std::cout << " -------  ENTER in MyRunAction::EndOfRunAction " << std::endl;
    std::cout << " \n " << std::endl;

    G4AnalysisManager *man4 = G4AnalysisManager::Instance();
    man4->Write();
    man4->CloseFile();

   if (G4RunManager::GetRunManager()->GetRunManagerType() != G4RunManager::workerRM)
   {
       G4cout << ">>> The run with RunID  " << run->GetRunID() << " has ended. <<<" << G4endl;
       G4UImanager *UImanager = G4UImanager::GetUIpointer();
       UImanager->ApplyCommand(Form("/control/shell ls *Run%i*.root | head -n 1 | sed 's/_Run[^.]*//' > .FileTemp", run->GetRunID()));
       
       UImanager->ApplyCommand("/control/shell tr -d '\\n' < .FileTemp > .FileTemp2");
       UImanager->ApplyCommand("/control/shell mv .FileTemp2 .FileTemp");
       
       UImanager->ApplyCommand(Form("/control/shell base=$(cat .FileTemp); hadd -f $base *Run%i_t*.root", run->GetRunID()));
       
       UImanager->ApplyCommand(Form("/control/shell rm *Run%i_t*.root", run->GetRunID()));
       
       UImanager->ApplyCommand("/control/shell rm .FileTemp");

   }

}

void MyRunAction::ResetEventData()
{
    vecCellID.clear();
    vecEdep.clear();
}
