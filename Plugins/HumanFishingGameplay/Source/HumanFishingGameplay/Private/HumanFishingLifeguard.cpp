#include "HumanFishingLifeguard.h"
#include "HumanFishingAudio.h"
#include "HumanFishingBeachCrowd.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingVisitorAnimation.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

#define LOCTEXT_NAMESPACE "HumanFishingLifeguard"

namespace
{
const FName LifeguardType(TEXT("Lifeguard"));
const FName GuardTag(TEXT("HFLifeguardCaptain"));
constexpr double EdgeInset = 115.;
constexpr double RouteArrival = 120.;
constexpr double WhistleInterval = 2.5;
const FLinearColor CaptainNavy(.03f, .06f, .16f);
const FLinearColor CaptainGold(.95f, .66f, .10f);

// The visitor Lifeguard wears red and white; the captain's navy and gold keeps the two apart at a glance.
void Dress(ACharacter& Guard)
{
    auto* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HumanFishing/Lifeguard/M_LifeguardCaptain.M_LifeguardCaptain"));
    USkeletalMeshComponent* Body = Guard.GetMesh();
    if (!Parent || !Body)
    {
        return;
    }
    for (int32 Index = 0; Index < Body->GetNumMaterials(); ++Index)
    {
        const UMaterialInterface* Material = Body->GetMaterial(Index);
        const FString Name = Material ? Material->GetName() : FString();
        const bool bShirt = Name.Contains(TEXT("GuardShirt"));
        if (!bShirt && !Name.Contains(TEXT("GuardRed")))
        {
            continue;
        }
        UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Parent, &Guard);
        Dynamic->SetVectorParameterValue(TEXT("Tint"), bShirt ? CaptainNavy : CaptainGold);
        Body->SetMaterial(Index, Dynamic);
    }
}
}

EHumanFishingLifeguardEvent FHumanFishingLifeguardBrain::Advance(const FHumanFishingLifeguardSenses& Senses)
{
    using EState = EHumanFishingLifeguardState;
    using EEvent = EHumanFishingLifeguardEvent;
    const float Delta = FMath::Max(0.f, Senses.DeltaSeconds);
    if (State == EState::Cooldown)
    {
        CooldownLeft = FMath::Max(0.f, CooldownLeft - Delta);
        if (CooldownLeft <= 0.f)
        {
            State = EState::Patrol;
        }
        return EEvent::None;
    }
    if (Senses.bReelSeen)
    {
        State = EState::Cooldown;
        CooldownLeft = CooldownSeconds;
        SearchLeft = 0.f;
        return EEvent::Rescued;
    }
    if (State == EState::Patrol)
    {
        if (!Senses.bFishSeen)
        {
            return EEvent::None;
        }
        State = EState::Alert;
        SearchLeft = SearchSeconds;
        return EEvent::Spotted;
    }
    if (Senses.bFishSeen)
    {
        SearchLeft = SearchSeconds;
        return EEvent::None;
    }
    SearchLeft = FMath::Max(0.f, SearchLeft - Delta);
    if (SearchLeft > 0.f)
    {
        return EEvent::None;
    }
    State = EState::Patrol;
    return EEvent::Lost;
}

AHumanFishingLifeguard::AHumanFishingLifeguard()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorEnableCollision(false);
}

bool AHumanFishingLifeguard::PatrolsRegion(FName Region)
{
    return Region == TEXT("ScenicCove") || Region == TEXT("MoonlitRuins");
}

float AHumanFishingLifeguard::SightRadiusFor(FName Region)
{
    return Region == TEXT("MoonlitRuins") ? 300.f : Region == TEXT("ScenicCove") ? 280.f : GetDefault<AHumanFishingLifeguard>()->SightRadius;
}

AHumanFishingLifeguard* AHumanFishingLifeguard::SpawnFor(AHumanFishingBeachCrowd& Crowd)
{
    UWorld* World = Crowd.GetWorld();
    if (!World || !Crowd.PedestrianClass || !Crowd.Catalog || !Crowd.BeachBounds.IsValid)
    {
        return nullptr;
    }
    const FBox& Bounds = Crowd.BeachBounds;
    FVector Start;
    bool bFound = false;
    for (int32 Attempt = 0; Attempt < 12 && !bFound; ++Attempt)
    {
        FVector Point = Bounds.GetCenter();
        if (Attempt > 0)
        {
            Point.X = FMath::FRandRange(Bounds.Min.X + EdgeInset, Bounds.Max.X - EdgeInset);
            Point.Y = FMath::FRandRange(Bounds.Min.Y + EdgeInset, Bounds.Max.Y - EdgeInset);
        }
        Point.Z = Bounds.Max.Z;
        bFound = Crowd.ProjectToBeach(Point, Start);
    }
    if (!bFound)
    {
        UE_LOG(LogTemp, Warning, TEXT("HF_LIFEGUARD no reachable beach point for the captain"));
        return nullptr;
    }

    auto* Lifeguard = World->SpawnActor<AHumanFishingLifeguard>();
    if (!Lifeguard)
    {
        return nullptr;
    }
    const auto* Default = Crowd.PedestrianClass->GetDefaultObject<ACharacter>();
    const float HalfHeight = Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FActorSpawnParameters Parameters;
    Parameters.Owner = Lifeguard;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    ACharacter* Guard = World->SpawnActor<ACharacter>(Crowd.PedestrianClass, Start + FVector(0, 0, HalfHeight + 2.f),
        FRotator::ZeroRotator, Parameters);
    if (!Guard)
    {
        Lifeguard->Destroy();
        return nullptr;
    }
    Guard->Tags.Add(GuardTag);
    const FHumanFishingCatchType* Profile = Crowd.Catalog->Types.Find(LifeguardType);
    if (Profile && Profile->BeachMesh)
    {
        Guard->GetMesh()->SetSkeletalMeshAsset(Profile->BeachMesh.Get());
    }
    if (auto* Anim = Cast<UHumanFishingVisitorAnimation>(Guard->GetMesh()->GetAnimInstance()))
    {
        Anim->Configure(Profile);
    }
    Dress(*Guard);
    Guard->GetCharacterMovement()->MaxWalkSpeed = Lifeguard->PatrolSpeed;
    Guard->SpawnDefaultController();

    Lifeguard->Crowd = &Crowd;
    Lifeguard->Guard = Guard;
    Lifeguard->SightRadius = SightRadiusFor(Crowd.SpawnRegion);
    Lifeguard->WhistleSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/HumanFishing/Lifeguard/SW_LifeguardWhistle.SW_LifeguardWhistle"));
    UE_LOG(LogTemp, Log, TEXT("HF_LIFEGUARD captain on %s at %s"), *Crowd.SpawnRegion.ToString(), *Guard->GetActorLocation().ToString());
    return Lifeguard;
}

void AHumanFishingLifeguard::EndPlay(const EEndPlayReason::Type Reason)
{
    if (ACharacter* Body = Guard.Get())
    {
        Body->Destroy();
    }
    Super::EndPlay(Reason);
}

bool AHumanFishingLifeguard::CanSee(const AActor* Other) const
{
    const ACharacter* Body = Guard.Get();
    return Other && Body && FVector::DistSquared2D(Other->GetActorLocation(), Body->GetActorLocation()) <= FMath::Square(SightRadius);
}

ACharacter* AHumanFishingLifeguard::GetReeledVisitor() const
{
    AHumanFishingBeachCrowd* Beach = Crowd.Get();
    ACharacter* Visitor = Beach ? Beach->HeldVisitor.Get() : nullptr;
    const auto* Session = Visitor ? Beach->FindVisitor(Visitor) : nullptr;
    // The Doctor's trials own their own checkpoints and retries, so the captain leaves that encounter alone.
    return Session && Session->bReelActive && !Beach->UsesDoctorReel(*Session) ? Visitor : nullptr;
}

void AHumanFishingLifeguard::MoveGuard(FVector Goal, float Speed)
{
    ACharacter* Body = Guard.Get();
    AHumanFishingBeachCrowd* Beach = Crowd.Get();
    if (!Body || !Beach)
    {
        return;
    }
    const FBox& Bounds = Beach->BeachBounds;
    Goal.X = FMath::Clamp(Goal.X, Bounds.Min.X + EdgeInset, Bounds.Max.X - EdgeInset);
    Goal.Y = FMath::Clamp(Goal.Y, Bounds.Min.Y + EdgeInset, Bounds.Max.Y - EdgeInset);
    Goal.Z = Bounds.Max.Z;
    FVector OnBeach;
    if (!Beach->ProjectToBeach(Goal, OnBeach))
    {
        return;
    }
    Body->GetCharacterMovement()->MaxWalkSpeed = Speed;
    if (auto* AI = Cast<AAIController>(Body->GetController()))
    {
        AI->MoveToLocation(OnBeach, 50.f, false, true, true, false, nullptr, false);
    }
}

void AHumanFishingLifeguard::PickPatrolPoint()
{
    const AHumanFishingBeachCrowd* Beach = Crowd.Get();
    if (!Beach)
    {
        return;
    }
    const FBox& Bounds = Beach->BeachBounds;
    PatrolGoal = FVector(FMath::FRandRange(Bounds.Min.X + EdgeInset, Bounds.Max.X - EdgeInset),
        FMath::FRandRange(Bounds.Min.Y + EdgeInset, Bounds.Max.Y - EdgeInset), Bounds.Max.Z);
}

void AHumanFishingLifeguard::Rescue(ACharacter& Visitor)
{
    AHumanFishingBeachCrowd* Beach = Crowd.Get();
    auto* Session = Beach ? Beach->FindVisitor(&Visitor) : nullptr;
    if (!Session || !Session->bReelActive)
    {
        return;
    }
    // Overwhelming wear sends the shared fishing Blueprint down its normal snapped-line path,
    // which releases the visitor and resets the cast exactly like any other failed catch.
    Session->ExtraWear += 1.e6;
    Beach->RescuedVisitor = &Visitor;
    const FHumanFishingCatchType* Profile = Beach->FindProfile(Session);
    Whistle();
    Announce(FText::Format(LOCTEXT("Rescued", "The lifeguard rescued the {0}! Your catch got away."),
        Profile ? Profile->DisplayName : FText::FromName(Session->Type)), 3.5f);
}

void AHumanFishingLifeguard::Whistle() const
{
    if (!WhistleSound)
    {
        HumanFishingAudio::Play(this, EHumanFishingSFX::UIDanger);
        return;
    }
    const auto* Audio = UHumanFishingAudioSubsystem::Get(this);
    const float Volume = Audio ? Audio->GetVolume(EHumanFishingAudioBus::Master) * Audio->GetVolume(EHumanFishingAudioBus::Effects) : 1.f;
    if (Volume > 0.f)
    {
        UGameplayStatics::PlaySound2D(this, WhistleSound, .8f * Volume);
    }
}

void AHumanFishingLifeguard::Announce(const FText& Text, float Seconds) const
{
    if (const APawn* Fish = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        if (auto* UI = Fish->FindComponentByClass<UHumanFishingPlayerUI>())
        {
            UI->ShowAlert(Text, Seconds);
        }
    }
}

void AHumanFishingLifeguard::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ACharacter* Body = Guard.Get();
    if (!Body || !Crowd.IsValid())
    {
        return;
    }
    const APawn* Fish = UGameplayStatics::GetPlayerPawn(this, 0);
    ACharacter* Reeled = GetReeledVisitor();
    FHumanFishingLifeguardSenses Senses;
    // The captain only watches the sand; a fish in the water, surfaced or not, goes unnoticed.
    Senses.bFishSeen = Fish && Crowd->IsOnBeach(Fish->GetActorLocation()) && CanSee(Fish);
    Senses.bReelSeen = CanSee(Reeled);
    Senses.DeltaSeconds = DeltaSeconds;
    if (Senses.bFishSeen)
    {
        LastSeenFish = Fish->GetActorLocation();
    }

    const double Now = GetWorld()->GetTimeSeconds();
    switch (Brain.Advance(Senses))
    {
    case EHumanFishingLifeguardEvent::Spotted:
        Whistle();
        NextWhistle = Now + WhistleInterval;
        NextRoute = 0.;
        Announce(LOCTEXT("Spotted", "A lifeguard spotted you! Keep your catch away from him."), 3.f);
        break;
    case EHumanFishingLifeguardEvent::Lost:
        NextRoute = 0.;
        LastSeenFish.Reset();
        Announce(LOCTEXT("Lost", "The lifeguard lost sight of you."), 2.f);
        break;
    case EHumanFishingLifeguardEvent::Rescued:
        Rescue(*Reeled);
        NextRoute = 0.;
        LastSeenFish.Reset();
        break;
    default:
        break;
    }

    if (Brain.State == EHumanFishingLifeguardState::Alert && Now >= NextWhistle)
    {
        Whistle();
        NextWhistle = Now + WhistleInterval;
    }
    if (Now < NextRoute)
    {
        return;
    }
    switch (Brain.State)
    {
    case EHumanFishingLifeguardState::Alert:
        if (LastSeenFish)
        {
            MoveGuard(*LastSeenFish, ChaseSpeed);
        }
        NextRoute = Now + .5;
        break;
    default:
        if (!PatrolGoal || FVector::DistSquared2D(Body->GetActorLocation(), *PatrolGoal) <= FMath::Square(RouteArrival))
        {
            PickPatrolPoint();
        }
        if (PatrolGoal)
        {
            MoveGuard(*PatrolGoal, PatrolSpeed);
        }
        NextRoute = Now + 6.;
        break;
    }
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorld GLifeguardCommand(
    TEXT("hf.lifeguard"),
    TEXT("Spawn a lifeguard captain on the current beach, for testing outside Scenic Cove and Moonlit Ruins."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!World || TActorIterator<AHumanFishingLifeguard>(World))
        {
            return;
        }
        if (TActorIterator<AHumanFishingBeachCrowd> It(World); It)
        {
            AHumanFishingLifeguard::SpawnFor(**It);
        }
    }));
#endif

#undef LOCTEXT_NAMESPACE
