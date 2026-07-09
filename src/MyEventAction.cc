//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
//

#include "MyEventAction.hh"
#include "generator.hh"
#include "G4Event.hh"
#include "G4TrajectoryContainer.hh"
#include "G4ios.hh"


#include "G4RunManager.hh"
#include "G4AnalysisManager.hh"
#include "G4Track.hh"


// -- for MSC debug
#include "G4WentzelOKandVIxSection.hh"
#include "G4Element.hh"
#include "G4Material.hh"
#include "G4AntiProton.hh"
#include "construction.hh"
#include "G4EmParameters.hh"
#include "G4SDManager.hh"



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void MyEventAction::BeginOfEventAction(const G4Event* event) {

  ResetEventData();
  const MyDetectorConstruction *detector = static_cast<const MyDetectorConstruction *>(G4RunManager::GetRunManager()->GetUserDetectorConstruction());

  if ( fHitCollID[0]<0 )
  {
      auto sdManager = G4SDManager::GetSDMpointer();
      fHitCollID[0] = sdManager->GetCollectionID("ScintillatingLayer_hits");
      fHitCollID[1] = sdManager->GetCollectionID("CherenkovLayer_hits");
      fHitCollID[2] = sdManager->GetCollectionID("AbsorberLayer_hits");
  }

  if(!fRunAction)
    fRunAction = static_cast<MyRunAction *>(const_cast<G4UserRunAction *>(G4RunManager::GetRunManager()->GetUserRunAction()));
  fRunAction->ResetEventData();

}

int MyEventAction::get_counter_Cerenkov_ScintLayer() {
    return counter_Cerenkov_ScintLayer;
}

int MyEventAction::get_counter_Scintillation_ScintLayer() {
    return counter_Scintillation_ScintLayer;
}

int MyEventAction::get_counter_Cerenkov_CherenkovLayer() {
    return counter_Cerenkov_CherenkovLayer;
}

int MyEventAction::get_counter_Scintillation_CherenkovLayer() {
    return counter_Scintillation_CherenkovLayer;
}

void MyEventAction::increment_counter_Cerenkov_ScintLayer() {
    counter_Cerenkov_ScintLayer ++;
}

void MyEventAction::increment_counter_Scintillation_ScintLayer() {
    counter_Scintillation_ScintLayer ++;
}

void MyEventAction::increment_counter_Cerenkov_CherenkovLayer() {
    counter_Cerenkov_CherenkovLayer ++;
}

void MyEventAction::increment_counter_Scintillation_CherenkovLayer() {
    counter_Scintillation_CherenkovLayer ++;
}

G4bool MyEventAction::IsEMParticle(const G4String& particleName) const
{
  return particleName == "gamma" || particleName == "e-" || particleName == "e+";
}

G4bool MyEventAction::IsNeutralMeson(const G4String& particleName) const
{
  return particleName == "pi0" || particleName == "eta" || particleName == "eta_prime";
}

G4bool MyEventAction::IsEMComponentTrack(const G4Track* track)
{
  if (!track) return false;

  const G4int trackID = track->GetTrackID();
  const G4String particleName = track->GetParticleDefinition()->GetParticleName();
  trackParticleName[trackID] = particleName;

  auto known = trackIsEM.find(trackID);
  if (known != trackIsEM.end()) {
    return known->second;
  }

  G4bool isEM = false;
  const G4int parentID = track->GetParentID();
  if (parentID == 0) {
    isEM = IsEMParticle(particleName);
  }
  else {
    auto parentEM = trackIsEM.find(parentID);
    if (parentEM != trackIsEM.end() && parentEM->second) {
      isEM = true;
    }
    else {
      auto parentName = trackParticleName.find(parentID);
      if (parentName != trackParticleName.end()) {
        isEM = IsNeutralMeson(parentName->second) && IsEMParticle(particleName);
      }
    }
  }

  trackIsEM[trackID] = isEM;
  return isEM;
}

void MyEventAction::RegisterSecondaryTrack(const G4Track* parent, const G4Track* secondary)
{
  if (!parent || !secondary) return;

  const G4int parentID = parent->GetTrackID();
  const G4int secondaryID = secondary->GetTrackID();
  const G4String parentName = parent->GetParticleDefinition()->GetParticleName();
  const G4String secondaryName = secondary->GetParticleDefinition()->GetParticleName();

  trackParticleName[parentID] = parentName;
  trackParticleName[secondaryID] = secondaryName;

  const G4bool parentEM = IsEMComponentTrack(parent);
  const G4bool secondaryEM = parentEM || (IsNeutralMeson(parentName) && IsEMParticle(secondaryName));
  trackIsEM[secondaryID] = secondaryEM;
}

void MyEventAction::AddTotalTruthEdep(const G4Track* track, G4double edep)
{
  if (edep <= 0.) return;
  truthEdepTotal += edep;
  if (IsEMComponentTrack(track)) {
    truthEdepEM += edep;
  }
}

void MyEventAction::AddScintTruthEdep(const G4Track* track, G4double edep)
{
  if (edep <= 0.) return;
  truthEdepScintTotal += edep;
  if (IsEMComponentTrack(track)) {
    truthEdepScintEM += edep;
  }
  AddTotalTruthEdep(track, edep);
}

void MyEventAction::AddCherenkovTruthEdep(const G4Track* track, G4double edep)
{
  if (edep <= 0.) return;
  truthEdepCherenkovTotal += edep;
  if (IsEMComponentTrack(track)) {
    truthEdepCherenkovEM += edep;
  }
  AddTotalTruthEdep(track, edep);
}

void MyEventAction::AddAbsorberTruthEdep(const G4Track* track, G4double edep)
{
  if (edep <= 0.) return;
  truthEdepAbsorberTotal += edep;
  if (IsEMComponentTrack(track)) {
    truthEdepAbsorberEM += edep;
  }
  AddTotalTruthEdep(track, edep);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void MyEventAction::EndOfEventAction(const G4Event* event)
{


  // get number of stored trajectories
  G4TrajectoryContainer* trajectoryContainer = event->GetTrajectoryContainer();
  std::size_t n_trajectories = 0;
  if (trajectoryContainer) n_trajectories = trajectoryContainer->entries();

  // periodic printing

  G4int eventID = event->GetEventID();
  if (eventID < 100 || eventID % 100 == 0) {
    G4cout << ">>> Event: " << eventID << G4endl;
  }

  // G4cout << fHitCollID[0] << '\t' << fHitCollID[1] << '\t' << fHitCollID[2] << '\t' << fHitCollID[3]<<G4endl;
  // Extract MC info
  MyPrimaryGenerator* fPrimaryGen = fRunAction->GetGenerator();
  if(fPrimaryGen){
    particle = fPrimaryGen->GetParticleGun()->GetParticleDefinition()->GetParticleName();
    MCtruth_energy = fPrimaryGen->GetParticleGun()->GetParticleEnergy();
    MCtruth_dir_x = fPrimaryGen->GetParticleGun()->GetParticleMomentumDirection().x();
    MCtruth_dir_y = fPrimaryGen->GetParticleGun()->GetParticleMomentumDirection().y();
    MCtruth_dir_z = fPrimaryGen->GetParticleGun()->GetParticleMomentumDirection().z();
    MCtruth_pos_x = fPrimaryGen->GetParticleGun()->GetParticlePosition().x();
    MCtruth_pos_y = fPrimaryGen->GetParticleGun()->GetParticlePosition().y();
    MCtruth_pos_z = fPrimaryGen->GetParticleGun()->GetParticlePosition().z();
  }

  //Get hit info
  G4HCofThisEvent *hitsCE = event->GetHCofThisEvent();
  EcalHitsCollection *ScintHitCollection = nullptr;
  EcalHitsCollection *CherenkovHitCollection = nullptr;
  EcalHitsCollection *AbsorberHitCollection = nullptr;
  if (hitsCE){
    ScintHitCollection = (EcalHitsCollection *)(hitsCE->GetHC(fHitCollID[0]));
    CherenkovHitCollection = (EcalHitsCollection *)(hitsCE->GetHC(fHitCollID[1]));
    AbsorberHitCollection = (EcalHitsCollection *)(hitsCE->GetHC(fHitCollID[2]));
  }

  if(ScintHitCollection){
    size_t n_hit = ScintHitCollection->entries();
    for(size_t i=0; i<n_hit; i++){
      EdepScintLayer += (*ScintHitCollection)[i]->GetEdep();
      Nph_Cherenkov += (*ScintHitCollection)[i]->GetNphChren();
      Nph_Scint += (*ScintHitCollection)[i]->GetNphScint();

      fRunAction->Fill_vecCellID( (*ScintHitCollection)[i]->GetCellID() );
      fRunAction->Fill_vecEdep(   (*ScintHitCollection)[i]->GetEdep() );
      fRunAction->Fill_vecNChren( (*ScintHitCollection)[i]->GetNphChren() );
      fRunAction->Fill_vecNScint( (*ScintHitCollection)[i]->GetNphScint() );
    }
    // for(size_t i=0; i<n_hit; i++){
    //   for(int istep = 0; istep<(*CrystalHitCollection)[i]->GetStepSize(); istep++){
    //     G4ThreeVector pos = (*CrystalHitCollection)[i]->GetStepPos(istep);
    //    G4double Edep = (*CrystalHitCollection)[i]->GetStepE(istep);
    //    fRunAction->Fill_stepPos( pos.x(), pos.y(), pos.z() );
    //    fRunAction->Fill_stepEn( Edep );
    //  }
    // }

  }

  if(CherenkovHitCollection){
    size_t n_hit = CherenkovHitCollection->entries();
    for(size_t i=0; i<n_hit; i++){
      EdepCherenkovLayer += (*CherenkovHitCollection)[i]->GetEdep();
      Nph_Cherenkov += (*CherenkovHitCollection)[i]->GetNphChren();
      Nph_Scint += (*CherenkovHitCollection)[i]->GetNphScint();

      fRunAction->Fill_vecCellID( (*CherenkovHitCollection)[i]->GetCellID() );
      fRunAction->Fill_vecEdep(   (*CherenkovHitCollection)[i]->GetEdep() );
      fRunAction->Fill_vecNChren( (*CherenkovHitCollection)[i]->GetNphChren() );
      fRunAction->Fill_vecNScint( (*CherenkovHitCollection)[i]->GetNphScint() );
    }
  }

  if(AbsorberHitCollection){
    size_t n_hit = AbsorberHitCollection->entries();
    for(size_t i=0; i<n_hit; i++){
      EdepAbsorberLayer += (*AbsorberHitCollection)[i]->GetEdep();
    }
  }

  // fill the ntuple 
  G4AnalysisManager *man5 = G4AnalysisManager::Instance();
  G4int ntupleID = 0;
  int idx = 0;

  //std::cout << " ==== FILL ntuple  event =  " << eventID << " " << captured << " " << backscattered << " " << traversed << std::endl;
  //G4cout << " Event #" << eventID << ": Scintillating photon " << Nph_Scint << ", Cherenkov photon " << Nph_Cherenkov << G4endl;
  man5->FillNtupleIColumn( ntupleID, idx, eventID);  idx ++;
  man5->FillNtupleSColumn( ntupleID, idx, particle);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_energy);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_dir_x);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_dir_y);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_dir_z);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_pos_x);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_pos_y);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, MCtruth_pos_z);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, EdepScintLayer);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, EdepCherenkovLayer);  idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, EdepAbsorberLayer);  idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, Nph_Cherenkov); idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, Nph_Scint);  idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, counter_Cerenkov_ScintLayer); idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, counter_Scintillation_ScintLayer); idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, counter_Cerenkov_CherenkovLayer); idx ++;
  man5->FillNtupleIColumn( ntupleID, idx, counter_Scintillation_CherenkovLayer); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepScintTotal); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepScintEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepScintTotal - truthEdepScintEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepScintTotal > 0. ? truthEdepScintEM / truthEdepScintTotal : -1.); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepCherenkovTotal); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepCherenkovEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepCherenkovTotal - truthEdepCherenkovEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepCherenkovTotal > 0. ? truthEdepCherenkovEM / truthEdepCherenkovTotal : -1.); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepAbsorberTotal); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepAbsorberEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepAbsorberTotal - truthEdepAbsorberEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepAbsorberTotal > 0. ? truthEdepAbsorberEM / truthEdepAbsorberTotal : -1.); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepTotal); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepTotal - truthEdepEM); idx ++;
  man5->FillNtupleDColumn( ntupleID, idx, truthEdepTotal > 0. ? truthEdepEM / truthEdepTotal : -1.); idx ++;

  man5->AddNtupleRow( ntupleID);

   //std::cout << " ------ EXIT MyEventAction::EndOfEventAction ---- " << std::endl;
}

void MyEventAction::ResetEventData()
{
  eventID = 0;
  particle = "";
  MCtruth_energy = 0;
  MCtruth_dir_x = 0;
  MCtruth_dir_y = 0;
  MCtruth_dir_z = 0;
  MCtruth_pos_x = 0;
  MCtruth_pos_y = 0;
  MCtruth_pos_z = 0;
  EdepScintLayer = 0.;
  EdepCherenkovLayer = 0.;
  EdepAbsorberLayer = 0.;
	  Nph_Cherenkov = 0;
	  Nph_Scint = 0;

  truthEdepScintTotal = 0.;
  truthEdepScintEM = 0.;
  truthEdepCherenkovTotal = 0.;
  truthEdepCherenkovEM = 0.;
  truthEdepAbsorberTotal = 0.;
  truthEdepAbsorberEM = 0.;
  truthEdepTotal = 0.;
  truthEdepEM = 0.;
  trackIsEM.clear();
  trackParticleName.clear();

  counter_Cerenkov_ScintLayer = 0;
  counter_Scintillation_ScintLayer = 0;
  counter_Cerenkov_CherenkovLayer = 0;
  counter_Scintillation_CherenkovLayer = 0;
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
