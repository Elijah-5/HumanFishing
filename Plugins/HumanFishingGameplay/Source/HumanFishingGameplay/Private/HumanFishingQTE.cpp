#include "HumanFishingQTE.h"
FText FHumanFishingClickQTE::Label() const
{
    if(Phase==EHumanFishingQTEPhase::Prepare)return Kind==EHumanFishingQTEKind::Rhythm?NSLOCTEXT("HFQTE","PrepareRhythm","GET READY — FOLLOW THE BEAT"):NSLOCTEXT("HFQTE","Prepare","GET READY — LEFT CLICK");
    if(Phase==EHumanFishingQTEPhase::Feedback)return bSucceeded?NSLOCTEXT("HFQTE","Success","NICE!  KEEP REELING"):
        FText::FromString(FString::Printf(TEXT("MISSED  −%d LINE%s"),FailureCost,bDoctor?TEXT(" · TRY AGAIN"):TEXT("")));
    if(Kind==EHumanFishingQTEKind::Rhythm)return FText::FromString(FString::Printf(TEXT("FOLLOW THE BEAT!   %d / 3   ·   %.1fs"),Clicks,FMath::Max(0.,Left)));
    return FText::FromString(FString::Printf(TEXT("CLICK QUICKLY!   %d / %d   ·   %.1fs"),Clicks,Required,FMath::Max(0.,Left)));
}
FText FHumanFishingClickQTE::Instruction() const
{
    const FString Stage=bDoctor?(bSecondStage?TEXT("STAGE II  |  "):TEXT("STAGE I  |  ")):TEXT("");
    return FText::FromString(Stage+(Kind==EHumanFishingQTEKind::Rhythm?TEXT("LEFT CLICK on the gold marks — 3 of 4 beats"):TEXT("LEFT CLICK — anywhere")));
}
