#include "HumanFishingQTE.h"
FText FHumanFishingClickQTE::Label() const
{
    if(Phase==EHumanFishingQTEPhase::Prepare)return NSLOCTEXT("HFQTE","Prepare","GET READY — LEFT CLICK");
    if(Phase==EHumanFishingQTEPhase::Feedback)return bSucceeded?NSLOCTEXT("HFQTE","Success","NICE!  KEEP REELING"):
        NSLOCTEXT("HFQTE","Failure","MISSED  −20 LINE");
    return FText::FromString(FString::Printf(TEXT("CLICK QUICKLY!   %d / %d   ·   %.1fs"),Clicks,Required,FMath::Max(0.,Left)));
}
