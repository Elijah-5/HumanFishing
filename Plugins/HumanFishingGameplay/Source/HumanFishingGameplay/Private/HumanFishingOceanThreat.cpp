#include "HumanFishingOceanThreat.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingShark.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingAudio.h"
#include "HumanFishingTravelZone.h"
#include "HumanFishingGallery.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void FHumanFishingOceanThreatState::Start()
{if(!bStarted){bStarted=true;NextArrival=Clock+45.;}}
bool FHumanFishingOceanThreatState::Defeat(const FGuid& Id)
{
    const int32 Removed=Sharks.RemoveAll([&](const auto& S){return S.Id==Id;});
    if(Removed)NextArrival=FMath::Max(NextArrival,Clock+360.);
    return Removed>0;
}
bool FHumanFishingOceanThreatState::CanArrive() const
{return bStarted && Sharks.Num()<2 && Clock>=NextArrival;}
bool FHumanFishingOceanThreatState::IsValid() const
{
    if(!FMath::IsFinite(Clock)||Clock<0 || !FMath::IsFinite(NextArrival)||NextArrival<0 || Sharks.Num()>2)return false;
    TSet<FGuid> Ids;
    for(const auto& S:Sharks)
    {
        if(!S.Id.IsValid() || Ids.Contains(S.Id) || S.Transform.ContainsNaN() ||
            !FMath::IsFinite(S.StunnedUntil)||S.StunnedUntil<0)return false;
        Ids.Add(S.Id);
    }
    return true;
}
void UHumanFishingOceanThreatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Inventory=Collection.InitializeDependency<UHumanFishingInventory>();
    TickHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UHumanFishingOceanThreatSubsystem::Tick));
}
void UHumanFishingOceanThreatSubsystem::Deinitialize()
{Snapshot();FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);Super::Deinitialize();}
void UHumanFishingOceanThreatSubsystem::ResetWorld()
{OceanWorld.Reset();Actors.Reset();CueUntil=0.;CueShark.Invalidate();RetryAt=RestoreAfter=0.;}
#if !UE_BUILD_SHIPPING
void UHumanFishingOceanThreatSubsystem::AdvanceValidationClock(double Seconds)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("HFValidation")) && Seconds>0 && FMath::IsFinite(Seconds))
        Inventory->Progress.OceanThreat.Clock+=Seconds;
}
#endif
void UHumanFishingOceanThreatSubsystem::EnterOcean(UWorld* World)
{
    if(!World || OceanWorld.Get()==World)return;
    ResetWorld();OceanWorld=World;
    Inventory->Progress.OceanThreat.Start();
    EntryProtectedUntil=Inventory->Progress.OceanThreat.Clock+20.;
    // Legacy placed actors are superseded by the persistent population.
    for(TActorIterator<AHumanFishingShark> It(World);It;++It)if(!It->ManagedId.IsValid())It->Destroy();
    Restore();Inventory->NotifyChange();
}
bool UHumanFishingOceanThreatSubsystem::IsEntryProtected() const
{return Inventory && Inventory->Progress.OceanThreat.Clock<EntryProtectedUntil;}
void UHumanFishingOceanThreatSubsystem::Snapshot()
{
    if(!Inventory || !OceanWorld.IsValid() || GetGameInstance()->GetWorld()!=OceanWorld.Get())return;
    for(auto& S:Inventory->Progress.OceanThreat.Sharks)
        if(auto* Weak=Actors.Find(S.Id);Weak && Weak->IsValid())S.Transform=Weak->Get()->GetActorTransform();
}
void UHumanFishingOceanThreatSubsystem::Restore()
{
    UWorld* World=OceanWorld.Get();if(!World)return;
    const APawn* Fish=UGameplayStatics::GetPlayerPawn(World,0);
    RestoreAfter=Inventory->Progress.OceanThreat.Clock+10.;
    for(auto& S:Inventory->Progress.OceanThreat.Sharks)
    {
        if(const auto* Existing=Actors.Find(S.Id);Existing && Existing->IsValid())continue;
        FVector Location=S.Transform.GetLocation();
        if(!SwimBounds.IsInside(Location) || World->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(110)) || (Fish && FVector::Dist(Location,Fish->GetActorLocation())<1200.f))
        {FVector Far;if(FindSpawn(Far))Location=Far;else continue;}
        FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        auto* Shark=World->SpawnActor<AHumanFishingShark>(Location,S.Transform.Rotator(),Params);
        if(!Shark)continue;
        Shark->ManagedId=S.Id;Actors.Add(S.Id,Shark);
        const float Left=StunRemaining(S.Id);if(Left>0)Shark->ApplyStun(Left);
    }
}
bool UHumanFishingOceanThreatSubsystem::GetArrivalCue(FVector& Position,float& SecondsLeft) const
{
    if(!Inventory || Inventory->Progress.OceanThreat.Clock>=CueUntil)return false;
    const auto* Actor=Actors.Find(CueShark);if(!Actor || !Actor->IsValid())return false;
    Position=Actor->Get()->GetActorLocation();SecondsLeft=CueUntil-Inventory->Progress.OceanThreat.Clock;return true;
}
bool UHumanFishingOceanThreatSubsystem::FindSpawn(FVector& Position,FVector* Ingress) const
{
    UWorld* World=OceanWorld.Get();const APawn* Fish=World?UGameplayStatics::GetPlayerPawn(World,0):nullptr;
    if(!Fish)return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SharkArrival),false,Fish);
    auto Clear=[&](const FVector& P)
    {
        if(!SwimBounds.IsInside(P) || FVector::DistSquared(P,FVector(380,0,-1000))<FMath::Square(1000.f))return false;
        for(TActorIterator<AHumanFishingTravelZone> It(World);It;++It)
            if(FVector::DistSquared(P,It->GetActorLocation())<FMath::Square(900.f))return false;
        for(TActorIterator<AHumanFishingGallery> It(World);It;++It)
            if(It->GetComponentsBoundingBox().ComputeSquaredDistanceToPoint(P)<FMath::Square(1000.f))return false;
        return !World->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(110),Query);
    };
    const FVector Here=Fish->GetActorLocation();
    for(int32 N=0;N<96;++N)
    {
        const float Angle=N*2.399963f;const float Range=2500.f+(N%4)*250.f;
        FVector P=Here+FVector(FMath::Cos(Angle)*Range,FMath::Sin(Angle)*Range,0);
        P.Z=FMath::Clamp(Here.Z-100.f,-1500.f,-550.f);
        if(!Clear(P))continue;
        FVector Approach=Here+(P-Here).GetSafeNormal()*1450.f;
        Approach=SwimBounds.GetClosestPointTo(Approach);
        if(!Clear(Approach))continue;
        FHitResult Hit;
        if(World->SweepSingleByChannel(Hit,P,Approach,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(110),Query))continue;
        Position=P;if(Ingress)*Ingress=Approach;return true;
    }
    return false;
}
bool UHumanFishingOceanThreatSubsystem::Defeat(const FGuid& Id)
{
    if(!Inventory || !Inventory->Progress.OceanThreat.Defeat(Id))return false;
    Actors.Remove(Id);if(CueShark==Id){CueShark.Invalidate();CueUntil=0.;}Inventory->NotifyChange();return true;
}
void UHumanFishingOceanThreatSubsystem::Stun(const FGuid& Id,float Seconds)
{
    for(auto& S:Inventory->Progress.OceanThreat.Sharks)if(S.Id==Id)
    {S.StunnedUntil=Inventory->Progress.OceanThreat.Clock+Seconds;Inventory->NotifyChange();break;}
}
float UHumanFishingOceanThreatSubsystem::StunRemaining(const FGuid& Id) const
{
    if(Inventory)for(const auto& S:Inventory->Progress.OceanThreat.Sharks)if(S.Id==Id)
        return FMath::Max(0.,S.StunnedUntil-Inventory->Progress.OceanThreat.Clock);
    return 0.f;
}
bool UHumanFishingOceanThreatSubsystem::Tick(float Delta)
{
    UWorld* World=GetGameInstance()->GetWorld();
    if(!World || !World->IsGameWorld() || !World->HasBegunPlay() || UGameplayStatics::IsGamePaused(World))return true;
    const FString Level=UGameplayStatics::GetCurrentLevelName(World);
    if(!Level.StartsWith(TEXT("L_")) || Level==TEXT("L_SaveMenu"))return true;
    auto* Save=GetGameInstance()->GetSubsystem<UHumanFishingSaveSubsystem>();
    // Developer previews have their own snapshot; natural arrivals are disabled.
    if(Save && Save->IsDeveloperMode())return true;
    auto& State=Inventory->Progress.OceanThreat;
    State.Clock+=FMath::Clamp(double(Delta),0.,.25);
    if(Level!=TEXT("L_DeepOcean")){if(OceanWorld.IsValid())ResetWorld();if(Save)Save->ProgressChanged(false);return true;}
    if(OceanWorld.Get()!=World)EnterOcean(World);
    if(State.Clock>=RestoreAfter)Restore();
    Snapshot();if(Save)Save->ProgressChanged(false);
    if(!State.bStarted || State.Sharks.Num()>=2 || State.Clock<State.NextArrival || IsEntryProtected() || State.Clock<RetryAt)return true;
    FVector Location,Ingress;
    if(!FindSpawn(Location,&Ingress)){RetryAt=State.Clock+10.;return true;}
    FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    auto* Shark=World->SpawnActor<AHumanFishingShark>(Location,(Ingress-Location).Rotation(),Params);
    if(!Shark){RetryAt=State.Clock+10.;return true;}
    FHumanFishingOceanShark Record;Record.Id=FGuid::NewGuid();Record.Transform=Shark->GetActorTransform();
    Shark->ManagedId=Record.Id;Shark->BeginArrival(Ingress);Actors.Add(Record.Id,Shark);State.Sharks.Add(Record);
    State.NextArrival=State.Clock+360.;CueShark=Record.Id;CueUntil=State.Clock+8.;Inventory->NotifyChange();
    if(auto* Fish=UGameplayStatics::GetPlayerPawn(World,0))if(auto* UI=Fish->FindComponentByClass<UHumanFishingPlayerUI>())
    {UI->ShowAlert(NSLOCTEXT("HFOcean","Arrived","A shark has entered the reef."),3.f);HumanFishingAudio::Play(UI,EHumanFishingSFX::SharkArrival);}
    return true;
}
