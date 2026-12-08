#include "HumanFishingClam.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HumanFishingAchievements.h"
#include "HumanFishingAudio.h"
#include "HumanFishingGallery.h"
#include "HumanFishingInventory.h"
#include "HumanFishingOceanThreat.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingSave.h"
#include "HumanFishingTravelZone.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "HumanFishingClam"

namespace
{
// How long a collected clam stays open, then closes and sinks into the sand before it is removed.
constexpr float EmptiedHoldSeconds = 1.2f;
constexpr float EmptiedCloseSeconds = .3f;
constexpr float EmptiedSinkStart = 1.8f;
constexpr float EmptiedRemoveAt = 3.f;
constexpr float LidOpenDegrees = 58.f;

// The seaweed stall; clams keep clear of it like sharks do.
const FVector ShopLocation(380.f, 0.f, -1000.f);
constexpr float ShopClearance = 1000.f;
constexpr float GateClearance = 900.f;
constexpr float GalleryClearance = 1000.f;
// How far below the shark swim area the floor may be and still be reachable for the fish.
constexpr float ReachBelowSwimArea = 300.f;
constexpr float MinClamSpacing = 1200.f;

UStaticMeshComponent* MakeClamPart(AActor* Owner, USceneComponent* Parent, FName Name, UStaticMesh* Mesh,
    const FVector& Location, const FVector& Scale)
{
    auto* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Part->SetupAttachment(Parent);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Scale);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    return Part;
}

void Tint(UStaticMeshComponent* Part, const FLinearColor& Color)
{
    if (Part && Part->GetStaticMesh())
    {
        if (UMaterialInstanceDynamic* Material = Part->CreateAndSetMaterialInstanceDynamic(0))
        {
            Material->SetVectorParameterValue(TEXT("Color"), Color);
        }
    }
}
}

// ---------------------------------------------------------------------------------------------------------------------
// Timing

void FHumanFishingClamCycle::StartClosed(FRandomStream& Random)
{
    Phase = EHumanFishingClamPhase::Closed;
    PhaseTime = 0.f;
    const float Low = FMath::Max(.1f, FMath::Min(Timing.MinClosed, Timing.MaxClosed));
    const float High = FMath::Max(Low, FMath::Max(Timing.MinClosed, Timing.MaxClosed));
    ClosedDuration = Random.FRandRange(Low, High);
}

void FHumanFishingClamCycle::Advance(float DeltaSeconds, FRandomStream& Random)
{
    if (!(DeltaSeconds > 0.f))
    {
        return;
    }
    PhaseTime += DeltaSeconds;
    // A long frame may cross several phases.
    for (int32 Step = 0; Step < 16; ++Step)
    {
        float Length = 0.f;
        switch (Phase)
        {
        case EHumanFishingClamPhase::Closed: Length = ClosedDuration; break;
        case EHumanFishingClamPhase::Opening: Length = Timing.Opening; break;
        case EHumanFishingClamPhase::Open: Length = Timing.Open; break;
        case EHumanFishingClamPhase::Closing: Length = Timing.Closing; break;
        case EHumanFishingClamPhase::Locked: Length = Timing.Locked; break;
        default: return;
        }
        if (PhaseTime < Length)
        {
            return;
        }
        const float Left = PhaseTime - Length;
        switch (Phase)
        {
        case EHumanFishingClamPhase::Closed: Phase = EHumanFishingClamPhase::Opening; break;
        case EHumanFishingClamPhase::Opening: Phase = EHumanFishingClamPhase::Open; break;
        case EHumanFishingClamPhase::Open: Phase = EHumanFishingClamPhase::Closing; break;
        default: StartClosed(Random); break;
        }
        PhaseTime = Left;
    }
}

EHumanFishingClamGrab FHumanFishingClamCycle::Judge() const
{
    switch (Phase)
    {
    case EHumanFishingClamPhase::Closed:
        return EHumanFishingClamGrab::Early;
    case EHumanFishingClamPhase::Opening:
        return PhaseTime >= Timing.Opening - Timing.Grace ? EHumanFishingClamGrab::Good : EHumanFishingClamGrab::Early;
    case EHumanFishingClamPhase::Open:
        return FMath::Abs(PhaseTime - Timing.Open * .5f) <= Timing.Perfect * .5f
            ? EHumanFishingClamGrab::Perfect : EHumanFishingClamGrab::Good;
    case EHumanFishingClamPhase::Closing:
        return PhaseTime <= Timing.Grace ? EHumanFishingClamGrab::Good : EHumanFishingClamGrab::Late;
    default:
        return EHumanFishingClamGrab::Unavailable;
    }
}

EHumanFishingClamGrab FHumanFishingClamCycle::Grab()
{
    const EHumanFishingClamGrab Result = Judge();
    if (Result == EHumanFishingClamGrab::Good || Result == EHumanFishingClamGrab::Perfect)
    {
        Phase = EHumanFishingClamPhase::Emptied;
        PhaseTime = 0.f;
    }
    else if (Result == EHumanFishingClamGrab::Early || Result == EHumanFishingClamGrab::Late)
    {
        Phase = EHumanFishingClamPhase::Locked;
        PhaseTime = 0.f;
    }
    return Result;
}

float FHumanFishingClamCycle::GetLidOpen() const
{
    auto Fraction = [](float Time, float Length) { return Length > 0.f ? FMath::Clamp(Time / Length, 0.f, 1.f) : 1.f; };
    switch (Phase)
    {
    case EHumanFishingClamPhase::Opening: return Fraction(PhaseTime, Timing.Opening);
    case EHumanFishingClamPhase::Open: return 1.f;
    case EHumanFishingClamPhase::Closing: return 1.f - Fraction(PhaseTime, Timing.Closing);
    case EHumanFishingClamPhase::Emptied: return 1.f - Fraction(PhaseTime - EmptiedHoldSeconds, EmptiedCloseSeconds);
    default: return 0.f;
    }
}

bool FHumanFishingClamCycle::IsTrembling() const
{
    return Phase == EHumanFishingClamPhase::Closed && PhaseTime >= ClosedDuration - Timing.Warning;
}

int32 FHumanFishingClamCycle::RollSeaweed(EHumanFishingClamGrab Grab, int32 Min, int32 Max, float PerfectMultiplier,
    FRandomStream& Random)
{
    if (Grab != EHumanFishingClamGrab::Good && Grab != EHumanFishingClamGrab::Perfect)
    {
        return 0;
    }
    const int32 Low = FMath::Max(0, FMath::Min(Min, Max));
    const int32 High = FMath::Max(Low, Max);
    const int32 Base = Random.RandRange(Low, High);
    return Grab == EHumanFishingClamGrab::Perfect ? FMath::RoundToInt(Base * FMath::Max(1.f, PerfectMultiplier)) : Base;
}

// ---------------------------------------------------------------------------------------------------------------------
// Clam actor

AHumanFishingClam::AHumanFishingClam()
{
    PrimaryActorTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    // Two flattened spheres: the lower one half buried in the sand, the upper one hinged at the back.
    Shell = MakeClamPart(this, Root, TEXT("Shell"), SphereMesh.Object, FVector::ZeroVector, FVector(1.5f, 1.3f, .5f));
    Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
    Hinge->SetupAttachment(Root);
    Hinge->SetRelativeLocation(FVector(-70.f, 0.f, 18.f));
    Lid = MakeClamPart(this, Hinge, TEXT("Lid"), SphereMesh.Object, FVector(70.f, 0.f, 2.f), FVector(1.5f, 1.3f, .42f));

    const FVector Tufts[] = { FVector(-12.f, -18.f, 28.f), FVector(8.f, 10.f, 32.f), FVector(22.f, -6.f, 26.f) };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tufts); ++Index)
    {
        Seaweed.Add(MakeClamPart(this, Root, *FString::Printf(TEXT("Seaweed%d"), Index), ConeMesh.Object, Tufts[Index],
            FVector(.16f, .16f, .42f)));
    }

    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
    Glow->SetupAttachment(Root);
    Glow->SetRelativeLocation(FVector(20.f, 0.f, 70.f));
    Glow->SetUseInverseSquaredFalloff(false);
    Glow->SetAttenuationRadius(520.f);
    Glow->SetCastShadows(false);
    Glow->SetLightColor(FLinearColor(.35f, 1.f, .7f));
    Glow->SetIntensity(1.5f);
}

void AHumanFishingClam::BeginPlay()
{
    Super::BeginPlay();
    Random.Initialize(int32(FPlatformTime::Cycles() ^ GetUniqueID()));
    BaseLocation = GetActorLocation();

    Cycle.Timing.Open = OpenSeconds;
    Cycle.Timing.MinClosed = MinClosedSeconds;
    Cycle.Timing.MaxClosed = MaxClosedSeconds;
    Cycle.Timing.Locked = LockedSeconds;
    Cycle.Timing.Perfect = FMath::Min(Cycle.Timing.Perfect, OpenSeconds);
    // Start partway through a closed spell so several clams don't open in step.
    Cycle.ClosedDuration = Random.FRandRange(.5f, FMath::Max(.5f, MaxClosedSeconds));

    Tint(Shell, FLinearColor(.78f, .62f, .7f));
    Tint(Lid, FLinearColor(.84f, .7f, .76f));
    for (UStaticMeshComponent* Tuft : Seaweed)
    {
        Tint(Tuft, FLinearColor(.12f, .62f, .26f));
    }
    UpdateVisual();
}

AHumanFishingClam* AHumanFishingClam::FindNearby(const APawn* Fish)
{
    if (!Fish || !Fish->GetWorld())
    {
        return nullptr;
    }
    AHumanFishingClam* Best = nullptr;
    double BestDistance = TNumericLimits<double>::Max();
    for (TActorIterator<AHumanFishingClam> It(Fish->GetWorld()); It; ++It)
    {
        const double Distance = FVector::DistSquared(Fish->GetActorLocation(), It->GetActorLocation());
        if (!It->IsCollected() && Distance <= FMath::Square(It->InteractRadius) && Distance < BestDistance)
        {
            Best = *It;
            BestDistance = Distance;
        }
    }
    return Best;
}

bool AHumanFishingClam::CanPlayerInteract(const APawn* Fish) const
{
    const APlayerController* Controller = Fish ? Cast<APlayerController>(Fish->GetController()) : nullptr;
    const UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    const UHumanFishingInventory* Inventory = UI ? UI->GetInventory() : nullptr;
    return Controller && Controller->IsLocalController() && UI && !UGameplayStatics::IsGamePaused(this)
        && !UI->IsShopOpen() && !UI->IsBackpackOpen() && !UI->IsGalleryOpen() && !UI->IsTutorialOpen()
        && (!Inventory || Inventory->GetHealth() > 0.f);
}

FText AHumanFishingClam::GetPrompt() const
{
    switch (Cycle.Phase)
    {
    case EHumanFishingClamPhase::Emptied:
        return FText::GetEmpty();
    case EHumanFishingClamPhase::Locked:
        return LOCTEXT("PromptLocked", "The clam is shut tight...");
    default:
        break;
    }
    const EHumanFishingClamGrab Now = Cycle.Judge();
    if (Now == EHumanFishingClamGrab::Good || Now == EHumanFishingClamGrab::Perfect)
    {
        return LOCTEXT("PromptGrab", "E  Grab the seaweed!");
    }
    return Cycle.IsTrembling() ? LOCTEXT("PromptReady", "Get ready...")
        : LOCTEXT("PromptWait", "Giant clam: press E while it is open");
}

EHumanFishingClamGrab AHumanFishingClam::TryGrab(UHumanFishingPlayerUI* UI)
{
    const EHumanFishingClamPhase Before = Cycle.Phase;
    const EHumanFishingClamGrab Result = Cycle.Grab();
    if (!UI)
    {
        return Result;
    }
    switch (Result)
    {
    case EHumanFishingClamGrab::Good:
    case EHumanFishingClamGrab::Perfect:
    {
        const int32 Amount = FHumanFishingClamCycle::RollSeaweed(Result, MinSeaweed, MaxSeaweed, PerfectMultiplier, Random);
        if (UHumanFishingInventory* Inventory = UI->GetInventory())
        {
            Inventory->SetSeaweed(Inventory->GetSeaweed() + Amount);
        }
        HumanFishingAudio::Play(UI, EHumanFishingSFX::Sell);
        if (Result == EHumanFishingClamGrab::Perfect)
        {
            HumanFishingAchievements::Unlock(UI, EHumanFishingAchievement::PerfectClam);
        }
        UI->ShowAlert(Result == EHumanFishingClamGrab::Perfect
            ? FText::Format(LOCTEXT("Perfect", "Perfect timing! +{0} seaweed"), Amount)
            : FText::Format(LOCTEXT("Collected", "+{0} seaweed from the clam"), Amount), 2.5f);
        break;
    }
    case EHumanFishingClamGrab::Early:
    case EHumanFishingClamGrab::Late:
        if (SnapDamage > 0.f)
        {
            UI->ApplyAttackDamage(SnapDamage, 1.5f);
        }
        HumanFishingAudio::Play(UI, EHumanFishingSFX::Hurt);
        UI->ShowAlert(Result == EHumanFishingClamGrab::Early
            ? LOCTEXT("Early", "Too early! The clam snapped shut.")
            : LOCTEXT("Late", "Too late! The clam snapped shut."), 2.5f);
        break;
    default:
        if (Before == EHumanFishingClamPhase::Locked)
        {
            HumanFishingAudio::Play(UI, EHumanFishingSFX::Denied);
            UI->ShowAlert(LOCTEXT("StillLocked", "The clam is shut tight. Wait for it to relax."), 1.5f);
        }
        break;
    }
    return Result;
}

void AHumanFishingClam::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age += DeltaSeconds;
    Cycle.Advance(DeltaSeconds, Random);

    if (Cycle.Phase == EHumanFishingClamPhase::Emptied)
    {
        if (Cycle.PhaseTime >= EmptiedRemoveAt)
        {
            Destroy();
            return;
        }
        const float Sink = FMath::Clamp((Cycle.PhaseTime - EmptiedSinkStart) / (EmptiedRemoveAt - EmptiedSinkStart), 0.f, 1.f);
        SetActorLocation(BaseLocation - GetActorUpVector() * Sink * 70.f);
        UpdateVisual();
        return;
    }

    APawn* Fish = UGameplayStatics::GetPlayerPawn(this, 0);
    if (Fish && FindNearby(Fish) == this && CanPlayerInteract(Fish))
    {
        auto* Controller = Cast<APlayerController>(Fish->GetController());
        if (Controller && Controller->WasInputKeyJustPressed(EKeys::E))
        {
            TryGrab(Fish->FindComponentByClass<UHumanFishingPlayerUI>());
        }
    }

    // Move old, ignored clams somewhere new, but never while the player is watching nearby.
    if (Age >= LifetimeSeconds && (!Fish || FVector::Dist(Fish->GetActorLocation(), GetActorLocation()) > 2000.f))
    {
        Destroy();
        return;
    }
    UpdateVisual();
}

void AHumanFishingClam::UpdateVisual()
{
    const float Open = Cycle.GetLidOpen();
    float Pitch = Open * LidOpenDegrees;
    float Light = FMath::Lerp(1.5f, 7.f, Open);
    FLinearColor Color(.35f, 1.f, .7f);
    if (Cycle.IsTrembling())
    {
        // The warning tell: the lid rattles and the glow flickers just before it opens.
        Pitch = 3.f + FMath::Sin(Age * 55.f) * 2.5f;
        Light = 2.5f + 2.f * (.5f + .5f * FMath::Sin(Age * 30.f));
    }
    else if (Cycle.Phase == EHumanFishingClamPhase::Locked)
    {
        Color = FLinearColor(1.f, .35f, .3f);
        Light = 1.2f;
    }
    else if (Cycle.Phase == EHumanFishingClamPhase::Emptied)
    {
        Light = 0.f;
    }
    Hinge->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
    Glow->SetIntensity(Light);
    Glow->SetLightColor(Color);
    const bool bShowSeaweed = Open > .3f && Cycle.Phase != EHumanFishingClamPhase::Emptied;
    for (UStaticMeshComponent* Tuft : Seaweed)
    {
        Tuft->SetVisibility(bShowSeaweed);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Spawning

void UHumanFishingClamSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Random.Initialize(int32(FPlatformTime::Cycles()));
}

bool UHumanFishingClamSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHumanFishingClamSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UHumanFishingClamSubsystem, STATGROUP_Tickables);
}

bool UHumanFishingClamSubsystem::FindClamSpot(UWorld* World, const FBox& SwimBounds, const TArray<FVector>& Avoid,
    float MinSpacing, FRandomStream& Random, FVector& OutLocation, FVector& OutNormal)
{
    if (!World || !SwimBounds.IsValid)
    {
        return false;
    }
    // Only level geometry counts as floor: not the fish, sharks or visitors.
    const FCollisionObjectQueryParams Floor(ECC_WorldStatic);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ClamSpot), false);
    const FVector Margin(300.f, 300.f, 0.f);
    const FBox Inner(SwimBounds.Min + Margin, SwimBounds.Max - Margin);

    auto FarFromLandmarks = [&](const FVector& Point)
    {
        if (FVector::DistSquared2D(Point, ShopLocation) < FMath::Square(ShopClearance))
        {
            return false;
        }
        for (TActorIterator<AHumanFishingTravelZone> It(World); It; ++It)
        {
            if (FVector::DistSquared2D(Point, It->GetActorLocation()) < FMath::Square(GateClearance)) return false;
        }
        for (TActorIterator<AHumanFishingGallery> It(World); It; ++It)
        {
            FBox Box = It->GetComponentsBoundingBox();
            Box.Min.Z = Point.Z - 1.f;
            Box.Max.Z = Point.Z + 1.f;
            if (Box.ComputeSquaredDistanceToPoint(Point) < FMath::Square(GalleryClearance)) return false;
        }
        for (const FVector& Other : Avoid)
        {
            if (FVector::DistSquared2D(Point, Other) < FMath::Square(MinSpacing)) return false;
        }
        return true;
    };

    for (int32 Attempt = 0; Attempt < 48; ++Attempt)
    {
        const FVector Top(Random.FRandRange(Inner.Min.X, Inner.Max.X), Random.FRandRange(Inner.Min.Y, Inner.Max.Y), SwimBounds.Max.Z);
        if (!FarFromLandmarks(Top))
        {
            continue;
        }
        FHitResult Hit;
        const FVector Bottom(Top.X, Top.Y, SwimBounds.Min.Z - ReachBelowSwimArea - 300.f);
        if (!World->LineTraceSingleByObjectType(Hit, Top, Bottom, Floor, Query))
        {
            continue;
        }
        // Level enough to sit on, deep enough to be seafloor, and shallow enough for the fish to reach.
        if (Hit.ImpactNormal.Z < .85f || Hit.ImpactPoint.Z > SwimBounds.Max.Z - 200.f
            || Hit.ImpactPoint.Z < SwimBounds.Min.Z - ReachBelowSwimArea)
        {
            continue;
        }
        // Open seafloor only: if anything else lies below what was hit, it was the top of a wreck, coral or
        // sea grass, and a clam there would perch on a prop or float in mid-water.
        FCollisionQueryParams BelowQuery(SCENE_QUERY_STAT(ClamSpotBelow), false);
        BelowQuery.AddIgnoredComponent(Hit.GetComponent());
        FHitResult Below;
        if (World->LineTraceSingleByObjectType(Below, Hit.ImpactPoint, Bottom, Floor, BelowQuery))
        {
            continue;
        }
        // Room above it for the fish, so it isn't tucked under a rock.
        if (World->OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0.f, 0.f, 140.f), FQuat::Identity, Floor,
            FCollisionShape::MakeSphere(70.f), Query))
        {
            continue;
        }
        OutLocation = Hit.ImpactPoint;
        OutNormal = Hit.ImpactNormal;
        return true;
    }
    return false;
}

AHumanFishingClam* UHumanFishingClamSubsystem::SpawnClam(UWorld* World, const FVector& Location, const FVector& Normal,
    FRandomStream& Random)
{
    if (!World)
    {
        return nullptr;
    }
    const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, Normal.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector));
    const FQuat Facing = Tilt * FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f).Quaternion();
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    return World->SpawnActor<AHumanFishingClam>(Location + Normal * 4.f, Facing.Rotator(), Params);
}

void UHumanFishingClamSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UWorld* World = GetWorld();
    if (!World || !World->HasBegunPlay() || UGameplayStatics::IsGamePaused(World)
        || FName(*UGameplayStatics::GetCurrentLevelName(World)) != UHumanFishingSaveSubsystem::OceanLevel)
    {
        return;
    }
    Clock += DeltaTime;

    TArray<FVector> Avoid;
    int32 Count = 0;
    for (TActorIterator<AHumanFishingClam> It(World); It; ++It)
    {
        Avoid.Add(It->GetActorLocation());
        if (!It->IsCollected())
        {
            ++Count;
        }
    }
    // A clam was collected or moved on: replace it after a short wait.
    if (Count < LastCount)
    {
        NextSpawnAt = FMath::Max(NextSpawnAt, Clock + Random.FRandRange(20.f, 40.f));
    }
    LastCount = Count;
    const APawn* Fish = UGameplayStatics::GetPlayerPawn(World, 0);
    if (Count >= MaxClams || Clock < NextSpawnAt || !Fish)
    {
        return;
    }

    // Don't pop a clam into existence right next to the fish.
    Avoid.Add(Fish->GetActorLocation());
    const auto* Threat = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UHumanFishingOceanThreatSubsystem>() : nullptr;
    const FBox Bounds = Threat ? Threat->GetSwimBounds() : GetDefault<UHumanFishingOceanThreatSubsystem>()->GetSwimBounds();
    FVector Location, Normal;
    if (FindClamSpot(World, Bounds, Avoid, MinClamSpacing, Random, Location, Normal) && SpawnClam(World, Location, Normal, Random))
    {
        LastCount = Count + 1;
        NextSpawnAt = Clock + .5;
    }
    else
    {
        NextSpawnAt = Clock + 5.;
    }
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs SpawnClamCommand(
    TEXT("hf.clam"), TEXT("Place a giant clam on the floor ahead of the fish for testing: hf.clam [distance, default 300]"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        APawn* Fish = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
        if (!Fish)
        {
            return;
        }
        const float Distance = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 300.f;
        FVector Ahead = Fish->GetViewRotation().Vector();
        Ahead.Z = 0.f;
        Ahead = Ahead.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const FVector Start = Fish->GetActorLocation() + Ahead * Distance;
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ClamCommand), false, Fish);
        auto* UI = Fish->FindComponentByClass<UHumanFishingPlayerUI>();
        if (!World->LineTraceSingleByObjectType(Hit, Start, Start - FVector(0.f, 0.f, 5000.f), FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        {
            if (UI) UI->ShowAlert(LOCTEXT("NoFloor", "No floor below that spot for a clam."), 2.f);
            return;
        }
        FRandomStream Random{int32(FPlatformTime::Cycles())};
        UHumanFishingClamSubsystem::SpawnClam(World, Hit.ImpactPoint, Hit.ImpactNormal, Random);
    }));
#endif

#undef LOCTEXT_NAMESPACE
