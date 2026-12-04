#include "HumanFishingBeachCrowd.h"
#include "AIController.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "UObject/UnrealType.h"

void AHumanFishingBeachCrowd::RefreshFishingBounds()
{
    if(!FishingActor.IsValid())for(TActorIterator<AActor> It(GetWorld());It;++It)
        if(It->FindFunction(TEXT("StartReeling")) && FindFProperty<FStructProperty>(It->GetClass(),TEXT("FishingWaterMin")))
        {FishingActor=*It;It->AddTickPrerequisiteActor(this);break;}
    if(!FishingActor.IsValid())return;
    for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("FishingWater")))
    {
        const auto* Box=It->FindComponentByClass<UBoxComponent>();if(!Box)continue;
        const FBox Bounds=Box->Bounds.GetBox();
        for(const auto& Field:{TPair<FName,FVector>(TEXT("FishingWaterMin"),Bounds.Min),TPair<FName,FVector>(TEXT("FishingWaterMax"),Bounds.Max)})
            if(auto* Property=FindFProperty<FStructProperty>(FishingActor->GetClass(),Field.Key))
                if(Property->Struct==TBaseStructure<FVector>::Get())*Property->ContainerPtrToValuePtr<FVector>(FishingActor.Get())=Field.Value;
        break;
    }
}

void AHumanFishingBeachCrowd::ReelWheelAxis(float Value)
{
    if(FMath::Abs(Value)<KINDA_SMALL_NUMBER)return;
    if(!FishingActor.IsValid())RefreshFishingBounds();
    for(auto& V:Visitors)if(V.bReelActive)
    {
        if(V.ClickQTE.IsBlocking() || V.Doctor.TransitionLeft>0. || V.WheelFrame==GFrameCounter)return;
        V.WheelFrame=GFrameCounter;V.LastWheelAt=GetWorld()->GetTimeSeconds();V.bScrollDriven=true;
        if(!V.bPulling)
        {
            if(FishingActor.IsValid())
            {
                // The shared Blueprint still owns hook/capture presentation and
                // line capacity; its start function now delegates every route.
                if(auto* Function=FishingActor->FindFunction(TEXT("StartReeling")))FishingActor->ProcessEvent(Function,nullptr);
            }
            // StartReeling only transitions Blueprint phase 6 to 7. A paused
            // native session stays in phase 7, so resume its input explicitly.
            SetReelInput(V.Pawn.Get(),true);
        }
        return;
    }
}

bool AHumanFishingBeachCrowd::CanAdvanceReel(ACharacter* Pedestrian)
{
    auto* V=FindVisitor(Pedestrian);
    if(!V || !V->bReelActive || !V->bPulling || V->ClickQTE.IsBlocking() || V->Doctor.TransitionLeft>0.)return false;
    if(V->WaterPhase!=EWaterReelPhase::Dry)return true;
    const double Now=GetWorld()->GetTimeSeconds();
    if(FVector::Dist2D(Pedestrian->GetActorLocation(),V->ShoreGoal)<=80.)
    {V->RouteBlockedAt=-1.;return true;}
    auto* AI=Cast<AAIController>(Pedestrian->GetController());
    if(AI && !V->Brace.bNeedsRoute && AI->GetMoveStatus()!=EPathFollowingStatus::Idle)
    {V->RouteBlockedAt=-1.;return true;}
    if(Now>=V->RetryRouteAt)
    {
        V->RetryRouteAt=Now+.25;
        const bool Reachable=AI && CanReach(*Pedestrian,V->ShoreGoal);
        const auto Result=Reachable?AI->MoveToLocation(V->ShoreGoal,35.,false,true,true,false,nullptr,false):EPathFollowingRequestResult::Failed;
        UE_LOG(LogTemp,Verbose,TEXT("HF_REEL_ROUTE %s from=%s goal=%s ai=%s reachable=%d result=%d wheelAge=%.3f"),*Pedestrian->GetName(),*Pedestrian->GetActorLocation().ToString(),*V->ShoreGoal.ToString(),AI?*AI->GetName():TEXT("none"),Reachable,int32(Result),Now-V->LastWheelAt);
        if(Result!=EPathFollowingRequestResult::Failed)
        {V->Brace.bNeedsRoute=false;V->RouteBlockedAt=-1.;return true;}
    }
    if(V->RouteBlockedAt<0)V->RouteBlockedAt=Now;
    return false;
}
