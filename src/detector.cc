#include "detector.hh"
#include "construction.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4ParticleDefinition.hh"

#include <cmath>
#include <numeric>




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


G4bool MySensitiveDetector::ProcessHits(G4Step* step, G4TouchableHistory*)
{
    // Record deposited energy only, excluding optical-photon transport.
    if (step->GetTrack()->GetParticleDefinition()->GetParticleName() == "opticalphoton") {
        return false;
    }
    const G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return false;

    const G4int cellID = step->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber(0);
    auto found = cellIDCol.find(cellID);
    if (found != cellIDCol.end()) {
        (*fHitCollection)[found->second]->addEdep(edep);
    } else {
        auto* hit = new EcalHit(cellID);
        hit->setEdep(edep);
        fHitCollection->insert(hit);
        cellIDCol.insert(std::make_pair(cellID, fHitIndex++));
    }
    return true;
}
