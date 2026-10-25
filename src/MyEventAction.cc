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
#include "G4Event.hh"
#include "G4HCofThisEvent.hh"
#include "G4ParticleDefinition.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "EcalHit.hh"

void MyEventAction::BeginOfEventAction(const G4Event*)
{
    if (fHitCollID < 0) {
        fHitCollID = G4SDManager::GetSDMpointer()->GetCollectionID("ScintillatingLayer_hits");
    }
    if (!fRunAction) {
        fRunAction = static_cast<MyRunAction*>(const_cast<G4UserRunAction*>(
            G4RunManager::GetRunManager()->GetUserRunAction()));
    }
    fRunAction->ResetEventData();
}

void MyEventAction::EndOfEventAction(const G4Event* event)
{
    const G4int eventID = event->GetEventID();
    if (eventID < 100 || eventID % 100 == 0) {
        G4cout << ">>> Event: " << eventID << G4endl;
    }

    G4double edepScint = 0.;
    auto* hits = event->GetHCofThisEvent();
    if (hits && fHitCollID >= 0) {
        auto* collection = static_cast<EcalHitsCollection*>(hits->GetHC(fHitCollID));
        if (collection) {
            for (std::size_t i = 0; i < collection->entries(); ++i) {
                const auto* hit = (*collection)[i];
                edepScint += hit->GetEdep();
                fRunAction->Fill_vecCellID(hit->GetCellID());
                fRunAction->Fill_vecEdep(hit->GetEdep());
            }
        }
    }

    auto* man = G4AnalysisManager::Instance();
    const G4int ntupleID = 0;
    man->FillNtupleIColumn(ntupleID, 0, eventID);
    auto* generator = fRunAction->GetGenerator();
    if (generator) {
        auto* source = generator->GetParticleGun();
        const auto direction = source->GetParticleMomentumDirection();
        const auto position = source->GetParticlePosition();
        man->FillNtupleSColumn(ntupleID, 1, source->GetParticleDefinition()->GetParticleName());
        man->FillNtupleDColumn(ntupleID, 2, source->GetParticleEnergy());
        man->FillNtupleDColumn(ntupleID, 3, direction.x());
        man->FillNtupleDColumn(ntupleID, 4, direction.y());
        man->FillNtupleDColumn(ntupleID, 5, direction.z());
        man->FillNtupleDColumn(ntupleID, 6, position.x());
        man->FillNtupleDColumn(ntupleID, 7, position.y());
        man->FillNtupleDColumn(ntupleID, 8, position.z());
    }
    man->FillNtupleDColumn(ntupleID, 9, edepScint);
    man->AddNtupleRow(ntupleID);
}
