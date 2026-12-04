#pragma once
#include "CoreMinimal.h"

enum class EHumanFishingQTEPhase : uint8 {Inactive, Prepare, Active, Feedback};
enum class EHumanFishingQTEResult : uint8 {None, Success, Failure};
enum class EHumanFishingQTEKind : uint8 {Burst, Rhythm};

/** One input window; time is advanced only by the unpaused gameplay world. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingClickQTE
{
    EHumanFishingQTEPhase Phase=EHumanFishingQTEPhase::Inactive;
    EHumanFishingQTEKind Kind=EHumanFishingQTEKind::Burst;
    int32 Required=0, Clicks=0;
    int32 FailureCost=20,Errors=0;
    int8 Beats[4]={0,0,0,0};
    bool bDoctor=false,bSecondStage=false,bBeatCue=false;
    double Left=0., Window=0.;
    bool bSucceeded=false, bResultTaken=false;
    EHumanFishingQTEResult Pending=EHumanFishingQTEResult::None;
    void Begin(int32 Count,double Seconds,int32 Cost=20)
    {Phase=EHumanFishingQTEPhase::Prepare;Kind=EHumanFishingQTEKind::Burst;Required=Count;Clicks=Errors=0;Left=.6;Window=Seconds;FailureCost=Cost;bDoctor=bSecondStage=bBeatCue=bSucceeded=bResultTaken=false;Pending=EHumanFishingQTEResult::None;for(auto& B:Beats)B=0;}
    void BeginRhythm(int32 Cost=45){Begin(3,3.4,Cost);Kind=EHumanFishingQTEKind::Rhythm;}
    void Finish(bool Success)
    {bSucceeded=Success;Phase=EHumanFishingQTEPhase::Feedback;Left=.45;Pending=Success?EHumanFishingQTEResult::Success:EHumanFishingQTEResult::Failure;}
    void Advance(double Delta)
    {
        if(Phase==EHumanFishingQTEPhase::Inactive || Delta<=0)return;
        while(Delta>0 && Phase!=EHumanFishingQTEPhase::Inactive)
        {
            const auto Before=Phase;const double OldTime=Window-Left;
            const double Step=FMath::Min(Left,Delta);Left-=Step;Delta-=Step;
            if(Before==EHumanFishingQTEPhase::Active && Kind==EHumanFishingQTEKind::Rhythm)
            {
                const double Time=Window-Left;
                for(int32 N=0;N<4;++N)
                {
                    const double At=.8*(N+1);
                    if(OldTime<At && Time>=At)bBeatCue=true;
                    if(Beats[N]==0 && Time>At+.20+1.e-6){Beats[N]=-1;++Errors;}
                }
                if(Errors>=2)Finish(false);
            }
            if(Phase!=Before)continue;
            if(Left>UE_DOUBLE_SMALL_NUMBER)break;
            if(Phase==EHumanFishingQTEPhase::Prepare){Phase=EHumanFishingQTEPhase::Active;Left=Window;}
            else if(Phase==EHumanFishingQTEPhase::Active)Finish(Kind==EHumanFishingQTEKind::Rhythm && Clicks>=Required && Errors<=1);
            else {Phase=EHumanFishingQTEPhase::Inactive;Left=0.;}
        }
    }
    bool Click()
    {
        if(Phase!=EHumanFishingQTEPhase::Active || Left<=0)return false;
        if(Kind==EHumanFishingQTEKind::Rhythm)
        {
            const double Time=Window-Left;
            for(int32 N=0;N<4;++N)if(FMath::Abs(Time-.8*(N+1))<=.20+1.e-6)
            {
                if(Beats[N]!=0)return false;
                Beats[N]=1;++Clicks;
                bool Done=true;for(const auto B:Beats)Done&=B!=0;
                if(Done)Finish(Clicks>=Required && Errors<=1);
                return true;
            }
            for(auto& B:Beats)if(B==0){B=-1;++Errors;break;}
            if(Errors>=2)Finish(false);
            return false;
        }
        if(++Clicks>=Required)Finish(true);
        return true;
    }
    EHumanFishingQTEResult TakeResult()
    {
        const auto Result=Pending;Pending=EHumanFishingQTEResult::None;
        bResultTaken=Result!=EHumanFishingQTEResult::None;return Result;
    }
    bool IsBlocking() const {return Phase!=EHumanFishingQTEPhase::Inactive;}
    bool TakeBeatCue(){const bool Cue=bBeatCue;bBeatCue=false;return Cue;}
    FText Instruction() const;
    float Fraction() const {return Window>0?FMath::Clamp(float(Left/Window),0.f,1.f):0.f;}
    FText Label() const;
};
