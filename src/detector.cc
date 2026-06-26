#include "detector.hh"
#include "construction.hh"

#include <cmath>
#include <numeric>

// Local parameters.
bool stopAndKillTracks = false;



MySensitiveDetector::MySensitiveDetector(G4String name)
    : G4VSensitiveDetector(name),
      fHitCollection(nullptr),
      fHitCID(-1),
      fHitIndex(0) {
  collectionName.insert(name + "_hits");
}

MySensitiveDetector::~MySensitiveDetector(){ }

void MySensitiveDetector::Initialize(G4HCofThisEvent *hitsCE){
  fHitCollection = new EcalHitsCollection();
  if (fHitCID < 0)
  {
      fHitCID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
  }
  hitsCE->AddHitsCollection(fHitCID, fHitCollection);
  fHitIndex = 0;
  cellIDCol.clear();

  //std::cout<<"In MySD: SD name " << this->GetName()<<", fHitCID "<<fHitCID<<", collection name "<<collectionName[0]<<std::endl;
}


G4bool MySensitiveDetector::ProcessHits(G4Step *aStep, G4TouchableHistory *ROhist)
{

    G4int eventID   = G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
    G4double edep = aStep->GetTotalEnergyDeposit(); 
    G4ThreeVector pos = (aStep->GetPreStepPoint()->GetPosition()/mm + aStep->GetPostStepPoint()->GetPosition()/mm ) * 0.5;
    G4Track *aTrack = aStep->GetTrack(); 
    G4String particleName = aTrack->GetParticleDefinition()->GetParticleName();

    const    G4VProcess*  theprocess = aTrack->GetCreatorProcess();
    G4String CreatorprocessName = "None" ;
    if (theprocess != 0) 
      CreatorprocessName = theprocess->GetProcessName();


    if (stopAndKillTracks == true){
        aTrack->SetTrackStatus(fStopAndKill);
        aTrack->SetTrackStatus(fKillTrackAndSecondaries);
    }

    G4int trackID = aTrack->GetTrackID(); 
    G4int parentID = aTrack->GetParentID();    

    G4TouchableHistory* touchable = (G4TouchableHistory*)(aStep->GetPreStepPoint()->GetTouchable());
    G4ThreeVector volPos = touchable->GetHistory()->GetTopTransform().Inverse().NetTranslation();

    // std::cout << "---- enter in MySensitiveDetector::ProcessHits  event = " << eventID << " trackID = " << trackID << std::endl;
    // std::cout << "  Step particle name: " << particleName << ", process name " << CreatorprocessName << std::endl;
    // std::cout << "  Step position: ("<<pos.x()<<", "<<pos.y()<<", "<<pos.z()<<"), stepE "<<edep<<std::endl;
    // std::cout << "  Cell volume position: ("<<volPos.x()<<", "<<volPos.y()<<", "<<volPos.z()<<") "<<std::endl;

    G4int cellID = aStep->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber(0);

    EcalHit* hit = nullptr;
    if(cellIDCol.find(cellID) != cellIDCol.end()){
      hit = (*fHitCollection)[cellIDCol[cellID]];
      hit->addEdep(edep);
    }
    else{
      hit = new EcalHit(cellID);
      hit->setEdep(edep);
      fHitCollection->insert(hit);
      cellIDCol.insert(std::make_pair(cellID, fHitIndex));
      fHitIndex++;
    }

    if(particleName=="opticalphoton"){
      if(CreatorprocessName=="Cerenkov") {
        hit->addNphChren(1);
      }
      else {
        hit->addNphScint(1);
      }
    }
    //std::cout <<"  Hit created. Current hit size: " << fHitCollection->entries() << std::endl;
    //std::cout << " exit from MySensitiveDetector::ProcessHits " << std::endl;
    return true;
}
