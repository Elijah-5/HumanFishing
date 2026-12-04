#pragma once
#include "CoreMinimal.h"

enum class EHumanFishingQTEPhase : uint8 {Inactive, Prepare, Active, Feedback};
enum class EHumanFishingQTEResult : uint8 {None, Success, Failure};

/** One input window; time is advanced only by the unpaused gameplay world. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingClickQTE
{
    EHumanFishingQTEPhase Phase=EHumanFishingQTEPhase::Inactive;
    int32 Required=0, Clicks=0;
    double Left=0., Window=0.;
    bool bSucceeded=false, bResultTaken=false;
    EHumanFishingQTEResult Pending=EHumanFishingQTEResult::None;
    void Begin(int32 Count,double Seconds)
    {Phase=EHumanFishingQTEPhase::Prepare;Required=Count;Clicks=0;Left=.6;Window=Seconds;bSucceeded=bResultTaken=false;Pending=EHumanFishingQTEResult::None;}
    void Advance(double Delta)
    {
        if(Phase==EHumanFishingQTEPhase::Inactive || Delta<=0)return;
        while(Delta>0 && Phase!=EHumanFishingQTEPhase::Inactive)
        {
            const double Step=FMath::Min(Left,Delta);Left-=Step;Delta-=Step;
            if(Left>UE_DOUBLE_SMALL_NUMBER)break;
            if(Phase==EHumanFishingQTEPhase::Prepare){Phase=EHumanFishingQTEPhase::Active;Left=Window;}
            else if(Phase==EHumanFishingQTEPhase::Active){Phase=EHumanFishingQTEPhase::Feedback;Left=.45;bSucceeded=false;Pending=EHumanFishingQTEResult::Failure;}
            else {Phase=EHumanFishingQTEPhase::Inactive;Left=0.;}
        }
    }
    bool Click()
    {
        if(Phase!=EHumanFishingQTEPhase::Active || Left<=0)return false;
        if(++Clicks>=Required){bSucceeded=true;Phase=EHumanFishingQTEPhase::Feedback;Left=.45;Pending=EHumanFishingQTEResult::Success;}
        return true;
    }
    EHumanFishingQTEResult TakeResult()
    {
        const auto Result=Pending;Pending=EHumanFishingQTEResult::None;
        bResultTaken=Result!=EHumanFishingQTEResult::None;return Result;
    }
    bool IsBlocking() const {return Phase!=EHumanFishingQTEPhase::Inactive;}
    float Fraction() const {return Window>0?FMath::Clamp(float(Left/Window),0.f,1.f):0.f;}
    FText Label() const;
};
