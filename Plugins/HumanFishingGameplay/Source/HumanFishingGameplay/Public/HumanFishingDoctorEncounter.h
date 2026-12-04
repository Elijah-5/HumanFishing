#pragma once
#include "HumanFishingQTE.h"

/** Per-cast state. No timers or rewards survive a cancelled encounter. */
struct FHumanFishingDoctorEncounter
{
    int32 Checkpoint=0;
    bool bSecondPhase=false,bSwapped=false,bReadyForCapture=false;
    double TransitionLeft=0.,PhasePullSeconds=0.;
    static constexpr int32 FailureCost=45;
    double Gate() const
    {constexpr double Marks[]={.20,.40,.55,.70,.85,.95};return Checkpoint<6?Marks[Checkpoint]:1.;}
    bool Complete() const{return Checkpoint>=6;}
    void BeginChallenge(FHumanFishingClickQTE& Q) const
    {
        if(Checkpoint==2 || Checkpoint==4)Q.BeginRhythm(FailureCost);
        else Q.Begin(Checkpoint<2?8:10,3.,FailureCost);
        Q.bDoctor=true;Q.bSecondStage=bSecondPhase;
    }
    void Resolve(EHumanFishingQTEResult Result)
    {if(Result==EHumanFishingQTEResult::Success && Checkpoint<6)++Checkpoint;}
};
