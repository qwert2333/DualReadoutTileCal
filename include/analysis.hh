#ifndef RUN_HH
#define RUN_HH

#include "G4UserRunAction.hh"
#include "G4Run.hh"
#include "G4AnalysisManager.hh"
#include "generator.hh"
#include <vector>
#include "TString.h"

class MyRunAction : public G4UserRunAction
{
public:
    MyRunAction(MyPrimaryGenerator* PG);
    MyRunAction();
    ~MyRunAction();
    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;
    void ResetEventData();
    MyPrimaryGenerator* GetGenerator() const { return fPrimaryGen; }
    void Fill_vecCellID(G4int data) { vecCellID.push_back(data); }
    void Fill_vecEdep(G4double data) { vecEdep.push_back(data); }

private:
    MyPrimaryGenerator* fPrimaryGen = nullptr;
    std::vector<G4int> vecCellID;
    std::vector<G4double> vecEdep;
};

#endif
