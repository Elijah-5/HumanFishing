#include "HumanFishingBeachCrowd.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "HumanFishingTutorial.h"
#include "HumanFishingAudio.h"
#include "Engine/StaticMesh.h"

#include "AIController.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HumanFishingBeachLayout.h"
#include "HumanFishingInventory.h"
#include "HumanFishingLifeguard.h"
#include "HumanFishingSave.h"
#include "HumanFishingVisitorAnimation.h"
#include "Math/UnrealMathUtility.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UObject/UnrealType.h"

namespace
{
const FName Tourist(TEXT("BeachTourist"));
constexpr float EdgeInset = 115.f;
constexpr float ArrivalRadius = 75.f;
constexpr float FullInterest = 100.f;
constexpr double BraceMarks[] = {.20, .40, .60, .80};
constexpr double MinPullSeconds = 3.2;
constexpr double DryCatchRadius = 80.;
constexpr double DiverLandSpeed = 305.;
constexpr double DiverWaterSpeed = 345.;
constexpr double DiverWaterWear = 8.;
constexpr double DiverReturnSpeed = 300.;

double GetDecayWithInspectionBonus(double DecayPerSecond, double BonusSeconds)
{
    // Convert extra inspection time at full interest into a slower decay rate.
    return DecayPerSecond / (1. + BonusSeconds * DecayPerSecond / FullInterest);
}

UHumanFishingVisitorAnimation* VisitorAnimation(ACharacter& Pawn)
{
    return Cast<UHumanFishingVisitorAnimation>(Pawn.GetMesh()->GetAnimInstance());
}

bool CapsulesTouch(const ACharacter& Pawn, const ACharacter& Fish)
{
    const auto* A = Pawn.GetCapsuleComponent();
    const auto* B = Fish.GetCapsuleComponent();
    const FVector AHalf = A->GetUpVector() * (A->GetScaledCapsuleHalfHeight() - A->GetScaledCapsuleRadius());
    const FVector BHalf = B->GetUpVector() * (B->GetScaledCapsuleHalfHeight() - B->GetScaledCapsuleRadius());
    const FVector ACenter = A->GetComponentLocation();
    const FVector BCenter = B->GetComponentLocation();
    FVector ClosestA;
    FVector ClosestB;
    FMath::SegmentDistToSegmentSafe(ACenter - AHalf, ACenter + AHalf, BCenter - BHalf, BCenter + BHalf,
        ClosestA, ClosestB);
    return FVector::DistSquared(ClosestA, ClosestB) <= FMath::Square(
        A->GetScaledCapsuleRadius() + B->GetScaledCapsuleRadius() + .5);
}

void MoveDiver(ACharacter& Pawn, FVector Goal, double Speed, float DeltaSeconds, FHitResult& Hit)
{
    const FVector Here = Pawn.GetActorLocation();
    const FVector Offset = Goal - Here;
    if (Offset.SizeSquared2D() > 1.)
    {
        Pawn.SetActorRotation(FRotator(0., Offset.Rotation().Yaw, 0.));
    }
    Pawn.SetActorLocation(FMath::VInterpConstantTo(Here, Goal, DeltaSeconds, Speed), true, &Hit);
}

void AttachAccessory(ACharacter& Pawn, const FHumanFishingAccessory& Accessory)
{
    USkeletalMeshComponent* Body = Pawn.GetMesh();
    const USkeletalMesh* Mesh = Body->GetSkeletalMeshAsset();
    if (!Accessory.Mesh || !Mesh)
    {
        return;
    }
    const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
    int32 Index = Skeleton.FindBoneIndex(Accessory.Bone);
    if (Index == INDEX_NONE)
    {
        return;
    }

    FTransform Reference = FTransform::Identity;
    for (; Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
    {
        Reference = Reference * Skeleton.GetRefBonePose()[Index];
    }

    UStaticMeshComponent* Prop = NewObject<UStaticMeshComponent>(&Pawn);
    Pawn.AddInstanceComponent(Prop);
    Prop->SetupAttachment(Body, Accessory.Bone);
    Prop->SetRelativeTransform(Reference.Inverse());
    Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Prop->SetCanEverAffectNavigation(false);
    Prop->SetStaticMesh(Accessory.Mesh.Get());
    Prop->RegisterComponent();
}

}

AHumanFishingBeachCrowd::AHumanFishingBeachCrowd()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorEnableCollision(false);
    InputPriority=150;

#if WITH_EDITORONLY_DATA
    BeachLayout = CreateEditorOnlyDefaultSubobject<UHumanFishingBeachLayoutComponent>(TEXT("BeachLayout"));
#endif
}

#if !UE_BUILD_SHIPPING
FAutoConsoleCommandWithWorldArgsAndOutputDevice AHumanFishingBeachCrowd::DeveloperCommand(
    TEXT("hf.dev"), TEXT("Beach developer tools: hf.dev on | off | list | spawn <type>"),
    FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
        [](const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
        {
            if (World && World->IsGameWorld() && World->GetNetMode() != NM_Client)
            {
                UGameInstance* Game = World->GetGameInstance();
                auto* Save = Game ? Game->GetSubsystem<UHumanFishingSaveSubsystem>() : nullptr;
                if (Save && Args.Num() == 1 && Args[0].Equals(TEXT("on"), ESearchCase::IgnoreCase))
                {
                    Output.Log(Save->EnterDeveloperMode(World)
                        ? TEXT("Developer mode on. Field Guide preview enabled. Random arrivals paused.")
                        : TEXT("Could not enter developer mode. Start a game and check save status."));
                    return;
                }
                if (Save && Args.Num() == 1 && Args[0].Equals(TEXT("off"), ESearchCase::IgnoreCase))
                {
                    Output.Log(Save->LeaveDeveloperMode(World)
                        ? TEXT("Developer mode off. Restoring the previous checkpoint.")
                        : TEXT("Developer mode is already off."));
                    return;
                }
                for (TActorIterator<AHumanFishingBeachCrowd> Crowd(World); Crowd; ++Crowd)
                {
                    Crowd->RunDeveloperCommand(Args, Output);
                    return;
                }
            }
            Output.Log(TEXT("Use hf.dev on or off in a game. List and spawn are available on the beach."));
        }), ECVF_Cheat);

void AHumanFishingBeachCrowd::RunDeveloperCommand(const TArray<FString>& Args, FOutputDevice& Output)
{
    if (!Catalog || !PedestrianClass || !BeachBounds.IsValid)
    {
        Output.Log(TEXT("Beach crowd is not ready."));
        return;
    }

    const auto* Save = GetGameInstance()->GetSubsystem<UHumanFishingSaveSubsystem>();
    const bool bDeveloperMode = Save && Save->IsDeveloperMode();
    if (Args.Num() == 1 && Args[0].Equals(TEXT("list"), ESearchCase::IgnoreCase))
    {
        TArray<FString> Ids;
        for (const auto& Pair : Catalog->Types)
        {
            Ids.Add(Pair.Key.ToString());
        }
        Ids.Sort();
        Output.Logf(TEXT("Visitor IDs: %s"), *FString::Join(Ids, TEXT(", ")));
    }
    else if (Args.Num() == 2 && Args[0].Equals(TEXT("spawn"), ESearchCase::IgnoreCase))
    {
        if (!bDeveloperMode)
        {
            Output.Log(TEXT("Run hf.dev on first."));
            return;
        }
        const FName RequestedType(*Args[1]);
        FName Type = NAME_None;
        for (const auto& Pair : Catalog->Types)
        {
            if (Pair.Key == RequestedType)
            {
                Type = Pair.Key;
                break;
            }
        }
        if (Type.IsNone())
        {
            Output.Logf(TEXT("Unknown visitor ID '%s'. Use hf.dev list."), *Args[1]);
            return;
        }

        FVector Point = BeachBounds.GetCenter();
        const APlayerController* Player = GetWorld()->GetFirstPlayerController();
        if (const APawn* Fish = Player ? Player->GetPawn() : nullptr)
        {
            const FVector Here = Fish->GetActorLocation();
            const FVector Extent = BeachBounds.GetExtent();
            const double MarginX = FMath::Min(Extent.X, EdgeInset);
            const double MarginY = FMath::Min(Extent.Y, EdgeInset);
            Point.X = FMath::Clamp(Here.X + 250., BeachBounds.Min.X + MarginX, BeachBounds.Max.X - MarginX);
            Point.Y = FMath::Clamp(Here.Y, BeachBounds.Min.Y + MarginY, BeachBounds.Max.Y - MarginY);
        }
        Point.Z = BeachBounds.Max.Z;
        const double Now = GetWorld()->GetTimeSeconds();
        const bool bNorth = Point.Y >= BeachBounds.GetCenter().Y;
        const bool bSpawned = SpawnVisitor(Now, bNorth, Type, Point, true) ||
            SpawnVisitor(Now, bNorth, Type, SidePoint(bNorth), true) ||
            SpawnVisitor(Now, !bNorth, Type, SidePoint(!bNorth), true);
        if (bSpawned)
        {
            Output.Logf(TEXT("Spawned %s."), *Type.ToString());
        }
        else
        {
            Output.Logf(TEXT("Could not spawn %s on a clear beach NavMesh point."), *Type.ToString());
        }
    }
    else
    {
        Output.Logf(TEXT("Developer mode %s. Usage: hf.dev on | off | list | spawn <type>"),
            bDeveloperMode ? TEXT("on") : TEXT("off"));
    }
}
#endif

void AHumanFishingBeachCrowd::BeginPlay()
{
    Super::BeginPlay();
    if(auto* PC=GetWorld()->GetFirstPlayerController())
    {
        EnableInput(PC);
        InputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&AHumanFishingBeachCrowd::ClickPressed).bConsumeInput=true;
        InputComponent->BindKey(EKeys::MouseScrollUp,IE_Pressed,this,&AHumanFishingBeachCrowd::WheelPressed).bConsumeInput=true;
        InputComponent->BindKey(EKeys::MouseScrollDown,IE_Pressed,this,&AHumanFishingBeachCrowd::WheelPressed).bConsumeInput=true;
        InputComponent->BindAxisKey(EKeys::MouseWheelAxis,this,&AHumanFishingBeachCrowd::ReelWheelAxis).bConsumeInput=true;
        DisableInput(PC);
    }
    if (!IsValid(Beach) || !PedestrianClass || !Catalog)
    {
        SetActorTickEnabled(false);
        return;
    }

    BeachBounds = Beach->GetComponentsBoundingBox();
    RefreshFishingBounds();
    if (!BeachBounds.IsValid)
    {
        SetActorTickEnabled(false);
        return;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    for (TActorIterator<ACharacter> It(GetWorld(), PedestrianClass); It && Visitors.Num() < MaxPedestrians; ++It)
    {
        FVisitor& Visitor = Visitors.AddDefaulted_GetRef();
        Visitor.Pawn = *It;
        Visitor.Type = Tourist;
        Visitor.bExitNorth = (*It)->GetActorLocation().Y <= BeachBounds.GetCenter().Y;
        if (auto* Anim = VisitorAnimation(**It))
        {
            Anim->Configure(FindProfile(&Visitor));
        }
        BeginStay(Visitor, Now);
    }
    InitialVisitorsRemaining = FMath::Max(0, FMath::Min(InitialVisitors, MaxPedestrians) - Visitors.Num());
    QueueSpawn(Now);
    // Spawned after the placed visitors are registered, so the captain never joins the catchable crowd.
    if (AHumanFishingLifeguard::PatrolsRegion(SpawnRegion))
    {
        AHumanFishingLifeguard::SpawnFor(*this);
    }
}

bool AHumanFishingBeachCrowd::IsOnBeach(FVector Position) const
{
    return BeachBounds.IsValid && Position.X >= BeachBounds.Min.X && Position.X <= BeachBounds.Max.X &&
        Position.Y >= BeachBounds.Min.Y && Position.Y <= BeachBounds.Max.Y &&
        Position.Z >= BeachBounds.Max.Z - 5 && Position.Z <= BeachBounds.Max.Z + 130;
}

void AHumanFishingBeachCrowd::QueueSpawn(double Now)
{
    const float Min = FMath::Max(.25f, SpawnIntervalMin);
    SpawnAt = Now + FMath::FRandRange(Min, FMath::Max(Min, SpawnIntervalMax));
    if (InitialVisitorsRemaining > 0) SpawnAt = Now + .45;
}

void AHumanFishingBeachCrowd::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const double Now = GetWorld()->GetTimeSeconds();
    for (FVisitor& Visitor : Visitors)
    {
        if(Visitor.bReelActive)if(auto* Pawn=Visitor.Pawn.Get())TickReel(Visitor,*Pawn,DeltaSeconds);
        if (Visitor.WaterPhase == EWaterReelPhase::Returning)
        {
            if (ACharacter* Pawn = Visitor.Pawn.Get())
            {
                AdvanceReturn(Visitor, *Pawn, DeltaSeconds);
            }
        }
    }
    bool bNeedsInput=false;
    for(const auto& V:Visitors)if(V.bReelActive)bNeedsInput=true;
    if(bNeedsInput!=bQTEInputEnabled)if(auto* PC=GetWorld()->GetFirstPlayerController())
    {if(bNeedsInput)EnableInput(PC);else DisableInput(PC);bQTEInputEnabled=bNeedsInput;}
    if (Now < NextCrowdUpdate)
    {
        return;
    }
    NextCrowdUpdate = Now + .25;
    WalkVisitors(Now);

#if !UE_BUILD_SHIPPING
    const auto* Save = GetGameInstance()->GetSubsystem<UHumanFishingSaveSubsystem>();
    if (Save && Save->IsDeveloperMode())
    {
        return;
    }
#endif
    if (Now >= SpawnAt)
    {
        if (Visitors.Num() < MaxPedestrians)
        {
            const bool bNorth = RepeatedSide >= 2 ? !bLastSpawnNorth : FMath::RandBool();
            const bool bInitial = InitialVisitorsRemaining > 0;
            const FName Type=ChooseType();bool bSpawned=false;
            // Retry another position/entry for the same rolled visitor. A prop
            // blocking one entry must not discard a whole arrival interval.
            bool bSpawnNorth=bNorth;
            for(int32 Attempt=0;Attempt<4 && !bSpawned;++Attempt)
            {
                bSpawnNorth=Attempt<2?bNorth:!bNorth;
                FVector Point = SidePoint(bSpawnNorth);
                if (bInitial)
                {
                    // Spread the opening wave along the expanded coast instead
                    // of occasionally rolling every visitor at one remote end.
                    const int32 Target=FMath::Clamp(InitialVisitors,1,MaxPedestrians);
                    const int32 Index=Target-InitialVisitorsRemaining;
                    const double Band=(BeachBounds.GetSize().Y-400.)/Target;
                    Point.Y=BeachBounds.Min.Y+200.+Band*(Index+FMath::FRandRange(.15f,.85f));
                }
                bSpawned=SpawnVisitor(Now,bSpawnNorth,Type,Point,bInitial);
            }
            if (bSpawned)
            {
                if (bInitial) --InitialVisitorsRemaining;
                RepeatedSide = RepeatedSide > 0 && bSpawnNorth == bLastSpawnNorth ? RepeatedSide + 1 : 1;
                bLastSpawnNorth = bSpawnNorth;
            }
            QueueSpawn(Now);
            if(!bSpawned)SpawnAt=Now+1.;
        }
        else QueueSpawn(Now);
    }
}

FVector AHumanFishingBeachCrowd::SidePoint(bool bNorth) const
{
    const double NearShore = BeachBounds.Min.X + EdgeInset + 45.;
    const double Far = FMath::Max(NearShore, BeachBounds.Min.X + BeachBounds.GetSize().X * .61);
    return FVector(FMath::FRandRange(NearShore, Far),
        bNorth ? BeachBounds.Max.Y - EdgeInset : BeachBounds.Min.Y + EdgeInset, BeachBounds.Max.Z);
}

bool AHumanFishingBeachCrowd::ProjectToBeach(FVector Point, FVector& Projected) const
{
    const auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Result;
    if (!Nav || !Nav->ProjectPointToNavigation(Point, Result, FVector(90, 90, 150)))
    {
        return false;
    }
    Projected = Result.Location;
    return IsOnBeach(Projected);
}

bool AHumanFishingBeachCrowd::CanReach(ACharacter& Pawn, FVector Goal) const
{
    const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
        GetWorld(), Pawn.GetActorLocation(), Goal, &Pawn);
    return Path && Path->IsValid() && !Path->IsPartial();
}

bool AHumanFishingBeachCrowd::IsTypeEligible(const FHumanFishingCatchType& Type, FName Region, int32 Captures,
    bool bIgnoreRequirements, bool bAllowRecapture, bool bPreviouslyCaught, bool bAlreadyPresent)
{
    return (Type.SpawnRegions.IsEmpty() || Type.SpawnRegions.Contains(Region)) &&
        (bIgnoreRequirements || Captures >= Type.RequiredCatches) &&
        (!Type.bUniquePerSession || (!bAlreadyPresent && (bAllowRecapture || !bPreviouslyCaught)));
}

int32 AHumanFishingBeachCrowd::MoonPhase(double Elapsed)
{
    const double Position = FMath::Fmod(FMath::Max(0.,Elapsed),4.2);
    return Position < 2.4 ? 0 : Position < 3. ? 1 : 2;
}

bool AHumanFishingBeachCrowd::IsFirstDoctorBoostActive(const TMap<FName,FHumanFishingCatchType>& Types,
    const TSet<FName>& CaughtTypes,FName Region)
{
    static const FName Doctor(TEXT("Elijah"));
    if(Region!=TEXT("MoonlitRuins") || Types.Num()<2 || !Types.Contains(Doctor) || CaughtTypes.Contains(Doctor))return false;
    for(const auto& Pair:Types)if(Pair.Key!=Doctor && !CaughtTypes.Contains(Pair.Key))return false;
    return true;
}

FName AHumanFishingBeachCrowd::ChooseType() const
{
    const UGameInstance* Game = GetWorld()->GetGameInstance();
    const UHumanFishingInventory* Inventory = Game ? Game->GetSubsystem<UHumanFishingInventory>() : nullptr;
    const int32 Captures = Inventory ? Inventory->GetLifetimeCatchCount() : 0;
    const TSet<FName> Empty;
    return ChooseTypeForProgress(Inventory?Inventory->GetProgress().CaughtTypes:Empty,Captures);
}

FName AHumanFishingBeachCrowd::ChooseTypeForProgress(const TSet<FName>& CaughtTypes,int32 Captures) const
{
    if(!Catalog)return NAME_None;
    constexpr int32 RarityCount = static_cast<int32>(EHumanFishingRarity::Count);
    TArray<FName> Eligible[RarityCount];
    for (const auto& Pair : Catalog->Types)
    {
        const FHumanFishingCatchType& Type = Pair.Value;
        const int32 Index = static_cast<int32>(Type.Rarity);
        const bool bPresent = Visitors.ContainsByPredicate([&Pair](const FVisitor& Visitor)
            { return Visitor.Pawn.IsValid() && Visitor.Type == Pair.Key; });
        if (Index >= RarityCount || !IsTypeEligible(Type,SpawnRegion,Captures,bIgnoreCatchRequirements,
            bAllowUniqueVisitorRecapture,CaughtTypes.Contains(Pair.Key),bPresent))
        {
            continue;
        }
        Eligible[Index].Add(Pair.Key);
    }

    if(IsFirstDoctorBoostActive(Catalog->Types,CaughtTypes,SpawnRegion))
    {
        static const FName Doctor(TEXT("Elijah"));
        const int32 Index=static_cast<int32>(Catalog->Types.FindChecked(Doctor).Rarity);
        if(Index>=0 && Index<RarityCount && Eligible[Index].Contains(Doctor))
        {
            // Exactly 30% of eligible arrivals, not 30% plus the normal red roll.
            // Existing presence, regional and capture gates were checked above.
            if(FMath::FRand()<.30f)return Doctor;
            Eligible[Index].RemoveSingleSwap(Doctor);
        }
    }

    int32 Weights[RarityCount] = {};
    int32 TotalWeight = 0;
    for (int32 Index = 0; Index < RarityCount; ++Index)
    {
        if (!Eligible[Index].IsEmpty())
        {
            const auto Rarity = static_cast<EHumanFishingRarity>(Index);
            const int32* Override = SpawnWeightOverrides.Find(Rarity);
            Weights[Index] = Override ? FMath::Max(0, *Override) : UHumanFishingCatalog::GetRarityRules(Rarity).SpawnWeight;
            TotalWeight += Weights[Index];
        }
    }
    if (TotalWeight == 0)
    {
        return NAME_None;
    }
    int32 Ticket = FMath::RandRange(1, TotalWeight);
    for (int32 Index = 0; Index < RarityCount; ++Index)
    {
        Ticket -= Weights[Index];
        if (Ticket <= 0)
        {
            return Eligible[Index][FMath::RandRange(0, Eligible[Index].Num() - 1)];
        }
    }
    return NAME_None;
}

bool AHumanFishingBeachCrowd::SpawnVisitor(double Now, bool bNorth, FName Type, FVector Point, bool bStartInland)
{
    const FHumanFishingCatchType* Profile = Catalog->Types.Find(Type);
    FVector Entry;
    if (!Profile || !ProjectToBeach(Point, Entry))
    {
        return false;
    }

    const auto* Default = PedestrianClass->GetDefaultObject<ACharacter>();
    const float HalfHeight = Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FActorSpawnParameters Parameters;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    ACharacter* Pawn = GetWorld()->SpawnActor<ACharacter>(PedestrianClass,
        Entry + FVector(0, 0, HalfHeight + 2.f), FRotator(0, bNorth ? -90 : 90, 0), Parameters);
    if (!Pawn)
    {
        return false;
    }

    if (Profile->BeachMesh)
    {
        Pawn->GetMesh()->SetSkeletalMeshAsset(Profile->BeachMesh.Get());
    }
    for (const FHumanFishingAccessory& Accessory : Profile->Accessories)
    {
        AttachAccessory(*Pawn, Accessory);
    }
    Pawn->GetCharacterMovement()->MaxWalkSpeed = Profile->WalkSpeed;
    if (auto* Anim = VisitorAnimation(*Pawn))
    {
        Anim->Configure(Profile);
    }
    Pawn->SpawnDefaultController();

    FVisitor& Visitor = Visitors.AddDefaulted_GetRef();
    Visitor.Pawn = Pawn;
    Visitor.Type = Type;
    Visitor.bExitNorth = !bNorth;
    Visitor.RouteAfter = Now;
    if (bStartInland)
    {
        BeginStay(Visitor, Now);
    }
    // A spawn can overlap the Net before the new visitor is registered.
    if (NetTrigger && NetTrigger->IsOverlappingActor(Pawn)) EnterNet(Pawn);
    return true;
}

void AHumanFishingBeachCrowd::WalkVisitors(double Now)
{
    for (int32 Index = Visitors.Num() - 1; Index >= 0; --Index)
    {
        FVisitor& Visitor = Visitors[Index];
        ACharacter* Pawn = Visitor.Pawn.Get();
        if (!Pawn || Pawn->IsActorBeingDestroyed())
        {
            Visitors.RemoveAt(Index);
            continue;
        }
        if (Pawn != GetReeledPassenger() && Pawn != HeldVisitor.Get() && Visitor.WaterPhase != EWaterReelPhase::Returning &&
            AdvanceVisitor(Visitor, *Pawn, Now))
        {
            Pawn->Destroy();
            Visitors.RemoveAt(Index);
        }
    }
}

void AHumanFishingBeachCrowd::BeginStay(FVisitor& Visitor, double Now)
{
    const FHumanFishingCatchType* Profile = FindProfile(&Visitor);
    const auto& Rules = UHumanFishingCatalog::GetRarityRules(Profile ? Profile->Rarity : EHumanFishingRarity::White);
    const FVector2D Override = Profile ? Profile->StaySecondsOverride : FVector2D::ZeroVector;
    const FVector2D Duration = Override.X > 0 && Override.Y >= Override.X ? Override : Rules.StaySeconds;
    Visitor.Phase = EVisitPhase::Staying;
    Visitor.StayUntil = Now + FMath::FRandRange(Duration.X, Duration.Y);
    Visitor.RouteAfter = Now + FMath::FRandRange(3., 6.);
}

bool AHumanFishingBeachCrowd::FindInlandPoint(ACharacter& Pawn, bool bRoaming, FVector& Destination) const
{
    const FVector Here = Pawn.GetActorLocation();
    const FVector Extent = BeachBounds.GetSize();
    const FVector2D Near(BeachBounds.Min.X + Extent.X * .12, BeachBounds.Min.Y + Extent.Y * .22);
    const FVector2D Far(BeachBounds.Min.X + Extent.X * .45, BeachBounds.Max.Y - Extent.Y * .22);
    for (int32 Attempt = 0; Attempt < 6; ++Attempt)
    {
        FVector Point;
        if (bRoaming)
        {
            const FVector Offset = FRotator(0, FMath::FRandRange(0., 360.), 0).Vector() * FMath::FRandRange(200., 460.);
            Point.X = FMath::Clamp(Here.X + Offset.X, Near.X, Far.X);
            Point.Y = FMath::Clamp(Here.Y + Offset.Y, Near.Y, Far.Y);
        }
        else
        {
            Point.X = FMath::FRandRange(Near.X, Far.X);
            Point.Y = FMath::FRandRange(Near.Y, Far.Y);
        }
        Point.Z = BeachBounds.Max.Z;
        if (ProjectToBeach(Point, Destination) &&
            FVector::DistSquared2D(Here, Destination) >= FMath::Square(120.) && CanReach(Pawn, Destination))
        {
            return true;
        }
    }
    return false;
}

bool AHumanFishingBeachCrowd::StartRoute(FVisitor& Visitor, AAIController& AI, FVector Goal, double Now)
{
    if (AI.MoveToLocation(Goal, 50.f, false, true, true, false, nullptr, false) == EPathFollowingRequestResult::Failed)
    {
        return false;
    }
    Visitor.Destination = Goal;
    Visitor.RouteStartedAt = Now;
    return true;
}

bool AHumanFishingBeachCrowd::AdvanceVisitor(FVisitor& Visitor, ACharacter& Pawn, double Now)
{
    AAIController* AI = Cast<AAIController>(Pawn.GetController());
    if (!AI)
    {
        return false;
    }
    if (Visitor.Phase == EVisitPhase::Staying && Now >= Visitor.StayUntil)
    {
        AI->StopMovement();
        Visitor.Destination.Reset();
        Visitor.Phase = EVisitPhase::Leaving;
        Visitor.RouteAfter = Now;
    }
    if (Visitor.Destination.IsSet())
    {
        const bool bArrived = FVector::DistSquared2D(Pawn.GetActorLocation(), Visitor.Destination.GetValue()) <=
            FMath::Square(ArrivalRadius);
        if (bArrived)
        {
            AI->StopMovement();
            Visitor.Destination.Reset();
            if (Visitor.Phase == EVisitPhase::Leaving)
            {
                return true;
            }
            if (Visitor.Phase == EVisitPhase::Entering)
            {
                BeginStay(Visitor, Now);
            }
            else
            {
                Visitor.RouteAfter = Now + FMath::FRandRange(3., 6.);
            }
        }
        else if (AI->GetMoveStatus() == EPathFollowingStatus::Idle || Now - Visitor.RouteStartedAt >= 30.)
        {
            AI->StopMovement();
            Visitor.Destination.Reset();
            if (Visitor.Phase == EVisitPhase::Leaving)
            {
                Visitor.bExitNorth = !Visitor.bExitNorth;
            }
            Visitor.RouteAfter = Now + 1.;
        }
        return false;
    }
    if (Now < Visitor.RouteAfter)
    {
        return false;
    }
    Visitor.RouteAfter = Now + 1.;

    FVector Goal;
    if (Visitor.Phase == EVisitPhase::Leaving)
    {
        for (bool bNorth : {Visitor.bExitNorth, !Visitor.bExitNorth})
        {
            if (ProjectToBeach(SidePoint(bNorth), Goal) && CanReach(Pawn, Goal) && StartRoute(Visitor, *AI, Goal, Now))
            {
                Visitor.bExitNorth = bNorth;
                break;
            }
        }
    }
    else if (FindInlandPoint(Pawn, Visitor.Phase == EVisitPhase::Staying, Goal))
    {
        StartRoute(Visitor, *AI, Goal, Now);
    }
    return false;
}

void AHumanFishingBeachCrowd::ToggleBait()
{
    if (auto* Inventory = GetGameInstance()->GetSubsystem<UHumanFishingInventory>())
    {
        Inventory->ToggleBait();
        HumanFishingAudio::Play(this,EHumanFishingSFX::BaitSwitch);
        if (Net && !bNetBaited && !Inventory->HasActiveBaitUse() && Inventory->GetSelectedBait() == EHumanFishingBait::Net)
            ReleaseNet(false);
    }
}

EHumanFishingBait AHumanFishingBeachCrowd::GetCastBait() const
{
    const auto* Inventory = GetGameInstance()->GetSubsystem<UHumanFishingInventory>();
    const auto Selected = Inventory ? Inventory->GetSelectedBait() : EHumanFishingBait::Dollar;
    return Net && Selected == EHumanFishingBait::Net ? EHumanFishingBait::Dollar : Selected;
}

void AHumanFishingBeachCrowd::SetCastBaitMesh(UStaticMeshComponent* Visual) const
{
    if (!Visual || !Catalog) return;
    const auto Bait = GetCastBait();
    if (auto* Mesh = Catalog->GetBaitDefinition(Bait).Mesh)
    {
        Visual->SetStaticMesh(Mesh);
    }
}

bool AHumanFishingBeachCrowd::ObserveBait(int32 CastId, FVector Bait, FVector Goal, double Appeal,
    ACharacter*& Candidate, double& Interest)
{
    Candidate = nullptr;
    Interest = 0;
    if (HeldVisitor.IsValid())
    {
        return false;
    }

    const bool bNewCast = ObservedCast != CastId;
    ObservedCast = CastId;
    if (bNewCast)
    {
        CastBait = GetCastBait();
        bNetBaited = Net && Net->Bounds.GetBox().ExpandBy(FVector(0., 0., 35.)).IsInsideOrOn(Bait);
        if (NetTrigger)
            NetTrigger->SetCollisionEnabled(bNetBaited ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    }
    const double Now = GetWorld()->GetTimeSeconds();
    const double Delta = GetWorld()->GetDeltaSeconds();
    if (bNetBaited)
    {
        NetOccupants.RemoveAll([](const TWeakObjectPtr<ACharacter>& Pawn) { return !Pawn.IsValid(); });
        if (DidNetEscape()) return false;
    }
    const auto* BaitCatalog = Catalog ? Catalog.Get() : GetDefault<UHumanFishingCatalog>();
    const auto Definition = BaitCatalog->GetBaitDefinition(CastBait);
    const double AppealPerTick = FullInterest * FMath::Max(0., Appeal) * Delta * Definition.InterestMultiplier;
    double BestDistance = TNumericLimits<double>::Max();
    int32 BestPriority = INDEX_NONE;

    for (FVisitor& Visitor : Visitors)
    {
        ACharacter* Pawn = Visitor.Pawn.Get();
        const FHumanFishingCatchType* Profile = FindProfile(&Visitor);
        if (bNewCast)
        {
            Visitor.Interest = 0;
            Visitor.CheckPathAfter = 0;
        }
        if (!Pawn || Pawn->IsActorBeingDestroyed() || !Profile || !Profile->AcceptsBait(CastBait) || Visitor.IgnoredCast == CastId ||
            Visitor.Phase == EVisitPhase::Leaving || Visitor.WaterPhase == EWaterReelPhase::Returning ||
            (Visitor.Phase == EVisitPhase::Staying && Now >= Visitor.StayUntil))
        {
            continue;
        }

        const double Distance = FVector::Dist2D(Pawn->GetActorLocation(), Bait);
        if (Distance > Profile->InterestRadius)
        {
            Visitor.Interest = 0;
            Visitor.CheckPathAfter = 0;
            continue;
        }
        if (bNetBaited)
        {
            const FVector NetCenter = Net->GetComponentLocation();
            if (Visitor.WaterPhase != EWaterReelPhase::Dry || Now < Visitor.CheckPathAfter) continue;
            Visitor.CheckPathAfter = Now + .5;
            // Aim past the far corner so the visitor clears the net before turning around.
            const double PassLength = Net->Bounds.BoxExtent.Size2D() + ArrivalRadius
                + Pawn->GetCapsuleComponent()->GetScaledCapsuleRadius();
            if (Visitor.Destination && FVector::Dist2D(*Visitor.Destination, NetCenter) <= PassLength + 1.) continue;

            const FVector TowardNet = (NetCenter - Pawn->GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::RightVector);
            const FVector Across = TowardNet.RotateAngleAxis(25., FVector::UpVector) * PassLength;
            FVector WalkTo;
            if (!ProjectToBeach(NetCenter + Across, WalkTo) || FVector::Dist2D(Pawn->GetActorLocation(), WalkTo) <= ArrivalRadius)
            {
                const FVector AlongShore(0., TowardNet.Y < 0. ? -PassLength : PassLength, 0.);
                if (!ProjectToBeach(NetCenter + AlongShore, WalkTo)) continue;
            }
            if (auto* AI = Cast<AAIController>(Pawn->GetController())) StartRoute(Visitor, *AI, WalkTo, Now);
            continue;
        }
        if (Now >= Visitor.CheckPathAfter)
        {
            Visitor.bCanReachBait = CanReach(*Pawn, Goal);
            Visitor.CheckPathAfter = Now + .25;
        }
        if (!Visitor.bCanReachBait)
        {
            Visitor.Interest = 0;
            continue;
        }

        const double DistanceFactor = FMath::Lerp(.50, .25, FMath::Clamp((Distance - 100.) / 500., 0., 1.));
        const double Gain = AppealPerTick * Profile->MoneyPreference * Profile->InterestGainMultiplier * DistanceFactor;
        Visitor.Interest = FMath::Clamp(Visitor.Interest + Gain, 0., static_cast<double>(FullInterest));
        const int32 Priority = Definition.bPrioritizeRarity ? static_cast<int32>(Profile->Rarity) : 0;
        if (Visitor.Interest > 0 && (Priority > BestPriority || (Priority == BestPriority &&
            (Visitor.Interest > Interest || (Visitor.Interest == Interest && Distance < BestDistance)))))
        {
            Candidate = Pawn;
            Interest = Visitor.Interest;
            BestDistance = Distance;
            BestPriority = Priority;
        }
    }

    if (Candidate && Interest >= FullInterest)
    {
        HeldVisitor = Candidate;
        HeldSince = Now;
        if (FVisitor* Visitor = FindVisitor(Candidate))
        {
            Visitor->Destination.Reset();
        }
        if (AAIController* AI = Cast<AAIController>(Candidate->GetController()))
        {
            AI->StopMovement();
        }
        for (FVisitor& Visitor : Visitors)
        {
            Visitor.Interest = 0;
        }
        return true;
    }
    return false;
}

bool AHumanFishingBeachCrowd::ReleaseTarget(ACharacter* Pedestrian)
{
    if (!Pedestrian || Pedestrian != HeldVisitor.Get())
    {
        return false;
    }

    HeldVisitor.Reset();
    if (FVisitor* Visitor = FindVisitor(Pedestrian))
    {
        if(UsesDoctorReel(*Visitor))SetDoctorAppearance(*Visitor,*Pedestrian,false);
        Visitor->Doctor={};Visitor->bDoctorRetry=false;Visitor->ClickQTE={};
        const double Now = GetWorld()->GetTimeSeconds();
        Visitor->RouteAfter = Now + .5;
        if (Visitor->Phase == EVisitPhase::Staying)
        {
            Visitor->StayUntil += Now - HeldSince;
        }
        Visitor->bReelActive = Visitor->bPulling = false;
        Visitor->Brace = {};
        if (Pedestrian == RescuedVisitor.Get())
        {
            RescuedVisitor.Reset();
            Visitor->Phase = EVisitPhase::Leaving;
            Visitor->Destination.Reset();
            Visitor->RouteAfter = Now;
        }
        if (const auto* Profile = FindProfile(Visitor))
        {
            Pedestrian->GetCharacterMovement()->MaxWalkSpeed = Profile->WalkSpeed;
        }
        if (Visitor->WaterPhase != EWaterReelPhase::Dry)
        {
            Visitor->WaterPhase = EWaterReelPhase::Returning;
            if (auto* Anim = VisitorAnimation(*Pedestrian))
            {
                Anim->BeginWaterReturn();
            }
        }
        else if (auto* Anim = VisitorAnimation(*Pedestrian))
        {
            Anim->ClearFishingAction();
        }
    }
    return true;
}

void AHumanFishingBeachCrowd::IgnoreCast(ACharacter* Pedestrian, int32 CastId)
{
    if (FVisitor* Visitor = FindVisitor(Pedestrian))
    {
        Visitor->IgnoredCast = CastId;
    }
}

FName AHumanFishingBeachCrowd::GetCatchType(const ACharacter* Pedestrian) const
{
    const FVisitor* Visitor = FindVisitor(Pedestrian);
    return Visitor ? Visitor->Type : Tourist;
}

double AHumanFishingBeachCrowd::GetInterestDecay(const ACharacter* Pedestrian) const
{
    const FHumanFishingCatchType* Profile = FindProfile(FindVisitor(Pedestrian));
    const double Decay = Profile ? Profile->InterestDecayPerSecond : 8.;
    const auto* BaitCatalog = Catalog ? Catalog.Get() : GetDefault<UHumanFishingCatalog>();
    return GetDecayWithInspectionBonus(Decay, BaitCatalog->GetBaitDefinition(CastBait).InspectBonusSeconds);
}

double AHumanFishingBeachCrowd::GetLineWear(const ACharacter* Pedestrian) const
{
    const FHumanFishingCatchType* Profile = FindProfile(FindVisitor(Pedestrian));
    // A restrained swimmer wears the line at the ordinary steady rate.
    if (!Profile || (Profile->CatchFinish == EHumanFishingCatchFinish::WaterContact && NetOccupants.Contains(Pedestrian)))
        return 8.;
    return Profile->LineWearPerSecond;
}

bool AHumanFishingBeachCrowd::NeedsWaterContact(const ACharacter* Pedestrian) const
{
    const auto* Profile = FindProfile(FindVisitor(Pedestrian));
    return Profile && Profile->CatchFinish == EHumanFishingCatchFinish::WaterContact && !NetOccupants.Contains(Pedestrian);
}

bool AHumanFishingBeachCrowd::IsWaterReel(const ACharacter* Pedestrian) const
{
    const FVisitor* Visitor = FindVisitor(Pedestrian);
    return Visitor && (Visitor->WaterPhase == EWaterReelPhase::Crossing || Visitor->WaterPhase == EWaterReelPhase::InWater);
}

bool AHumanFishingBeachCrowd::UsesBraceReel(const ACharacter* Pedestrian) const
{
    const auto* Profile = FindProfile(FindVisitor(Pedestrian));
    return Profile && Profile->Struggle == EHumanFishingStruggle::CapFeint;
}

bool AHumanFishingBeachCrowd::UsesMoonReel(const ACharacter* Pedestrian) const
{
    const auto* Profile=FindProfile(FindVisitor(Pedestrian));
    return Profile && Profile->Struggle==EHumanFishingStruggle::MoonTide;
}

bool AHumanFishingBeachCrowd::UsesDoctorReel(const FVisitor& V) const
{const auto* P=FindProfile(&V);return V.Type==TEXT("Elijah") && P && P->PhaseTwoMesh;}

int32 AHumanFishingBeachCrowd::DoctorCaptureStatus() const
{
    if(DoctorAwardUntil>=GetWorld()->GetTimeSeconds())return bDoctorAwardStored?3:2;
    for(const auto& V:Visitors)if(V.bReelActive && UsesDoctorReel(V))return 1;
    return 0;
}

void AHumanFishingBeachCrowd::DoctorBurst(const FVector& Position) const
{
    if(auto* System=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/HumanFishing/Gallery/Particles/NS_GalleryBloomGold.NS_GalleryBloomGold")))
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),System,Position+FVector(0,0,40),FRotator::ZeroRotator,FVector(.7f),true,true,ENCPoolMethod::AutoRelease);
}

bool AHumanFishingBeachCrowd::RelocateDoctor(FVisitor& V,ACharacter& Pawn)
{
    const float Half=Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Radius=Pawn.GetCapsuleComponent()->GetScaledCapsuleRadius();
    for(float Distance:{900.f,1000.f,800.f})for(float Angle:{0.f,30.f,-30.f,60.f,-60.f,90.f,-90.f})
    {
        FVector Floor;
        if(!ProjectToBeach(V.ShoreGoal+FVector(Distance,0,0).RotateAngleAxis(Angle,FVector::UpVector),Floor))continue;
        if(FVector::Dist2D(Floor,V.ShoreGoal)<750.)continue;
        const auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),Floor,V.ShoreGoal,&Pawn);
        if(!Path || !Path->IsValid() || Path->IsPartial() || Path->GetPathLength()<800.f || Path->GetPathLength()>1050.f)continue;
        const FVector Center=Floor+FVector(0,0,Half+2.f);FCollisionQueryParams Query;Query.AddIgnoredActor(&Pawn);
        if(GetWorld()->OverlapBlockingTestByChannel(Center,Pawn.GetActorQuat(),ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Query))continue;
        DoctorBurst(Pawn.GetActorLocation());Pawn.SetActorLocation(Center,false,nullptr,ETeleportType::TeleportPhysics);DoctorBurst(Center);
        V.Brace.StartDistance=FMath::Max(double(DryCatchRadius+1.f),FVector::Dist2D(Center,V.ShoreGoal));
        V.RouteBlockedAt=-1.;V.RetryRouteAt=0.;V.Brace.bNeedsRoute=true;return true;
    }
    // Checkpoint/time gates still apply when a decorated coast has no safe far spot.
    V.Brace.StartDistance=FMath::Max(double(DryCatchRadius+1.f),FVector::Dist2D(Pawn.GetActorLocation(),V.ShoreGoal));
    V.Brace.bNeedsRoute=true;return false;
}

void AHumanFishingBeachCrowd::SetDoctorAppearance(FVisitor& V,ACharacter& Pawn,bool PhaseTwo)
{
    const auto* P=FindProfile(&V);if(!P)return;
    if(auto* Mesh=PhaseTwo?P->PhaseTwoMesh.Get():P->BeachMesh.Get())
    {
        // CapeMotion creates a material-instance override. Skeletal mesh swaps
        // retain it unless explicitly cleared, incorrectly reusing outfit I's UV maps.
        Pawn.GetMesh()->EmptyOverrideMaterials();Pawn.GetMesh()->SetSkeletalMeshAsset(Mesh);
    }
    if(auto* Anim=VisitorAnimation(Pawn)){Anim->Configure(P);Anim->SetDoctorPhaseTwo(PhaseTwo);}
}

void AHumanFishingBeachCrowd::StartDoctorChallenge(FVisitor& V,ACharacter& Pawn)
{StartClickQTE(V,Pawn,8,3.);V.Doctor.BeginChallenge(V.ClickQTE);V.bDoctorRetry=false;}

int32 AHumanFishingBeachCrowd::AdvanceDoctorReel(FVisitor& V,ACharacter& Pawn,double& Progress)
{
    auto& D=V.Doctor;Progress=V.Brace.Progress;
    if(D.TransitionLeft>0. || V.ClickQTE.IsBlocking() || !V.bPulling)return 0;
    const double Distance=FVector::Dist2D(Pawn.GetActorLocation(),V.ShoreGoal);
    const double Travel=FMath::Clamp(1.-FMath::Max(0.,Distance-DryCatchRadius)/FMath::Max(1.,V.Brace.StartDistance-DryCatchRadius),0.,1.);
    const double Raw=D.bSecondPhase?.5+.5*FMath::Min(Travel,D.PhasePullSeconds/3.):FMath::Min(Travel,V.Brace.PullSeconds/6.);
    const double Gate=!D.bSecondPhase?FMath::Min(.5,D.Gate()):D.Gate();
    V.Brace.Progress=Progress=FMath::Max(V.Brace.Progress,FMath::Min(Raw,Gate));
    if(!D.bSecondPhase && Progress>=.5-1.e-6 && D.Checkpoint>=2)
    {
        D.bSecondPhase=true;D.bSwapped=false;D.TransitionLeft=1.;D.PhasePullSeconds=0.;V.bPulling=false;
        if(auto* AI=Cast<AAIController>(Pawn.GetController()))AI->StopMovement();Pawn.GetCharacterMovement()->StopMovementImmediately();
        DoctorBurst(Pawn.GetActorLocation());HumanFishingAudio::Play(this,EHumanFishingSFX::QTEStart);return 0;
    }
    if(!D.Complete() && Progress>=D.Gate()-1.e-6){StartDoctorChallenge(V,Pawn);return 0;}
    if(D.Complete() && Distance<=DryCatchRadius && Progress>=1.-1.e-6)
    {if(!D.bReadyForCapture){D.bReadyForCapture=true;DoctorAwardUntil=GetWorld()->GetTimeSeconds()+2.;bDoctorAwardStored=false;}return 1;}
    if(Distance<=DryCatchRadius)return 0;
    auto* AI=Cast<AAIController>(Pawn.GetController());
    if(V.Brace.bNeedsRoute)
    {V.Brace.bNeedsRoute=false;if(AI)AI->MoveToLocation(V.ShoreGoal,40.,false,true,true,false,nullptr,false);}
    return 0;
}

bool AHumanFishingBeachCrowd::CanStartSpecialReel(const ACharacter* Pedestrian) const
{
    const auto* V=FindVisitor(Pedestrian);return V && V->bReelActive;
}

bool AHumanFishingBeachCrowd::UsesSpecialReel(const ACharacter* Pedestrian) const
{
    const auto* V=FindVisitor(Pedestrian);return V && V->bReelActive;
}

bool AHumanFishingBeachCrowd::HasMissedBrace(const ACharacter* Pedestrian) const
{
    const auto* Visitor = FindVisitor(Pedestrian);
    return Visitor && Visitor->Brace.IsBracing() && Visitor->Brace.bMissed;
}

FString AHumanFishingBeachCrowd::GetInterestCaption(const ACharacter* Pedestrian) const
{
    const auto* Profile = FindProfile(FindVisitor(Pedestrian));
    return Profile && Profile->InterestGainMultiplier < 1.f && Profile->InterestRadius > 600.f
        ? TEXT("Observing") : TEXT("Interest");
}

FString AHumanFishingBeachCrowd::GetReelPrompt(const ACharacter* Pedestrian, const FString& DefaultText) const
{
    if (bNetBaited && !HeldVisitor.IsValid())
    {
        if (NetEscapeAt == 0.) return TEXT("Net baited | Waiting for visitors | X Retrieve");
        const int32 Seconds = FMath::Max(0, FMath::CeilToInt(NetEscapeAt - GetWorld()->GetTimeSeconds()));
        if (NetOccupants.IsEmpty()) return FString::Printf(TEXT("Net empty | Bait expires in %ds"), Seconds);
        return FString::Printf(TEXT("%d in Net | Click to close | Escape in %ds"), FMath::Min(2, NetOccupants.Num()), Seconds);
    }
    const FVisitor* Visitor = FindVisitor(Pedestrian);
    const auto* Profile = FindProfile(Visitor);
    if (!Visitor || !Visitor->bReelActive || !Profile)
    {
        return DefaultText;
    }
    if(Visitor->ClickQTE.IsBlocking())return FString();
    if(UsesDoctorReel(*Visitor))return Visitor->Doctor.TransitionLeft>0.?TEXT("THE DOCTOR — BREAKING THE SEAL"):
        Visitor->Doctor.bSecondPhase?TEXT("THE DOCTOR · STAGE II | Scroll to reel"):TEXT("THE DOCTOR · STAGE I | Scroll to reel");
    if(Visitor->RouteBlockedAt>=0)return TEXT("Path blocked — retrying...");
    if(!Visitor->bPulling)return TEXT("Paused | Scroll to reel");
    if(UsesMoonReel(Pedestrian))return TEXT("Rising tide | Scroll to reel");
    if (Visitor->WaterPhase == EWaterReelPhase::InWater)
    {
        return TEXT("Water drag | Keep scrolling");
    }
    return IsWaterReel(Pedestrian) ? TEXT("Scroll to pull the diver to you") : DefaultText;
}

UAnimMontage* AHumanFishingBeachCrowd::GetInspectAnimation(const ACharacter* Pedestrian, UAnimMontage* DefaultAnimation) const
{
    const auto* Profile = FindProfile(FindVisitor(Pedestrian));
    return Profile && Profile->InspectAnimation ? Profile->InspectAnimation.Get() : DefaultAnimation;
}

void AHumanFishingBeachCrowd::BeginReelSession(ACharacter* Pedestrian, const ACharacter* Fish, FVector ShoreGoal)
{
    FVisitor* Visitor = FindVisitor(Pedestrian);
    if (!Visitor || !Fish)
    {
        return;
    }
    UHumanFishingTutorial::Notify(this,TEXT("Hook"));
    if (bNetBaited && Pedestrian == GetNetHookTarget())
        StartNetReel(Pedestrian);
    Visitor->bReelActive = true;
    if(!HeldVisitor.IsValid()){HeldVisitor=Pedestrian;HeldSince=GetWorld()->GetTimeSeconds();}
    Visitor->bPulling = false;
    Visitor->ReelStartedAt = GetWorld()->GetTimeSeconds();
    Visitor->LastWearSample = Visitor->ExtraWear = Visitor->TensionSeconds = 0.;
    Visitor->AudioWarning={};
    Visitor->ClickQTE={};Visitor->WearSeconds=Visitor->WaterWearSeconds=Visitor->PullSinceQTE=Visitor->ReelQuietSeconds=0.;
    Visitor->bWheelRearm=false;Visitor->LastWheelAt=-100.;
    Visitor->bScrollDriven=false;Visitor->RouteBlockedAt=-1.;Visitor->RetryRouteAt=0.;
    Visitor->ShoreGoal=ShoreGoal;Visitor->Brace={};
    Visitor->Doctor={};Visitor->bDoctorRetry=false;
    Visitor->Brace.StartDistance=FVector::Dist2D(Pedestrian->GetActorLocation(),ShoreGoal);
    if (UsesBraceReel(Pedestrian) || UsesMoonReel(Pedestrian))
    {
        Visitor->Brace = {};
        Visitor->MoonPenaltyCycle = Visitor->LastMoonPhase = INDEX_NONE;
        Visitor->Brace.StartDistance = FVector::Dist2D(Pedestrian->GetActorLocation(), ShoreGoal);
        Visitor->ShoreGoal = ShoreGoal;
    }
    if (NeedsWaterContact(Pedestrian))
    {
        Visitor->ShoreGoal = ShoreGoal;
        Visitor->FishAnchor = Fish->GetActorLocation();
        const auto* Capsule = Pedestrian->GetCapsuleComponent();
        const FVector DryCenter(ShoreGoal.X, ShoreGoal.Y, BeachBounds.Max.Z + Capsule->GetScaledCapsuleHalfHeight() + 2.);
        Visitor->WaterAnchor = FVector(BeachBounds.Min.X - Capsule->GetScaledCapsuleRadius() - 10., DryCenter.Y, DryCenter.Z);
        Visitor->TotalReelDistance = FMath::Max(1., FVector::Dist2D(Pedestrian->GetActorLocation(), ShoreGoal) +
            FVector::Dist(DryCenter, Visitor->WaterAnchor) + FVector::Dist(Visitor->WaterAnchor, Visitor->FishAnchor));
        Pedestrian->GetCharacterMovement()->MaxWalkSpeed = DiverLandSpeed;
    }
    if(UsesDoctorReel(*Visitor))
    {DoctorAwardUntil=-1.;bDoctorAwardStored=false;SetDoctorAppearance(*Visitor,*Pedestrian,false);
     if(NetOccupants.IsEmpty())Pedestrian->GetCharacterMovement()->MaxWalkSpeed=FMath::Max(160.f,Pedestrian->GetCharacterMovement()->MaxWalkSpeed);
     RelocateDoctor(*Visitor,*Pedestrian);Visitor->Doctor.TransitionLeft=.6;}
}

void AHumanFishingBeachCrowd::SetReelInput(ACharacter* Pedestrian, bool bPulling)
{
    if (FVisitor* Visitor = FindVisitor(Pedestrian); Visitor && Visitor->bReelActive)
    {
        if(Visitor->ClickQTE.IsBlocking() || Visitor->Doctor.TransitionLeft>0.)bPulling=false;
        if (bPulling && !Visitor->bPulling)
        {
            Visitor->Brace.bNeedsRoute = true;
        }
        Visitor->bPulling = bPulling;
        if(!bPulling)Visitor->RouteBlockedAt=-1.;
        if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->SetLoop(EHumanFishingSFX::Reel,bPulling);
    }
}

const FHumanFishingClickQTE* AHumanFishingBeachCrowd::GetActiveClickQTE() const
{
    for(const auto& V:Visitors)if(V.bReelActive && V.ClickQTE.IsBlocking())return &V.ClickQTE;
    return nullptr;
}

bool AHumanFishingBeachCrowd::HasActiveReel() const
{for(const auto& V:Visitors)if(V.bReelActive)return true;return false;}

bool AHumanFishingBeachCrowd::SubmitReelClick()
{
    for(const auto& V:Visitors)if(V.bReelActive && V.Doctor.TransitionLeft>0.)return true;
    for(auto& V:Visitors)if(V.bReelActive && V.ClickQTE.IsBlocking())
    {if(V.ClickQTE.Click())HumanFishingAudio::Play(this,EHumanFishingSFX::QTEClick);return true;}
    return false;
}

bool AHumanFishingBeachCrowd::FilterReelWheel()
{
    for(auto& V:Visitors)if(V.bReelActive && (V.ClickQTE.IsBlocking() || V.Doctor.TransitionLeft>0.))return true;
    return false;
}

void AHumanFishingBeachCrowd::StartClickQTE(FVisitor& V,ACharacter& Pawn,int32 Count,double Window)
{
    UHumanFishingTutorial::Notify(this,TEXT("QTE"));
    V.ClickQTE.Begin(Count,Window);V.bPulling=false;V.bWheelRearm=false;
    V.LastWheelAt=GetWorld()->GetTimeSeconds();V.Brace.CueStarted=V.WearSeconds;
    if(auto* AI=Cast<AAIController>(Pawn.GetController()))AI->StopMovement();
    Pawn.GetCharacterMovement()->StopMovementImmediately();V.Brace.bNeedsRoute=true;
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->SetLoop(EHumanFishingSFX::Reel,false);
}

void AHumanFishingBeachCrowd::TickReel(FVisitor& V,ACharacter& Pawn,float Delta)
{
    const auto* Profile=FindProfile(&V);if(!Profile)return;
    if(UsesDoctorReel(V) && V.Doctor.TransitionLeft>0.)
    {
        V.bPulling=false;V.Doctor.TransitionLeft=FMath::Max(0.,V.Doctor.TransitionLeft-Delta);
        if(auto* AI=Cast<AAIController>(Pawn.GetController()))AI->StopMovement();Pawn.GetCharacterMovement()->StopMovementImmediately();
        if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->SetLoop(EHumanFishingSFX::Reel,false);
        if(V.Doctor.bSecondPhase && !V.Doctor.bSwapped && V.Doctor.TransitionLeft<=.5)
        {SetDoctorAppearance(V,Pawn,true);RelocateDoctor(V,Pawn);V.Doctor.bSwapped=true;}
        if(V.Doctor.TransitionLeft<=0.){V.LastWheelAt=-100.;V.Brace.bNeedsRoute=true;}
        return;
    }
    const bool bBlocked=V.ClickQTE.IsBlocking();
    const auto Previous=V.ClickQTE.Phase;
    V.ClickQTE.Advance(Delta);
    if(V.ClickQTE.TakeBeatCue())HumanFishingAudio::Play(this,EHumanFishingSFX::QTEStart);
    if(Previous==EHumanFishingQTEPhase::Prepare && V.ClickQTE.Phase==EHumanFishingQTEPhase::Active)
        HumanFishingAudio::Play(this,EHumanFishingSFX::QTEStart);
    const auto Result=V.ClickQTE.TakeResult();
    if(Result!=EHumanFishingQTEResult::None)
    {
        V.Brace.bMissed=Result==EHumanFishingQTEResult::Failure;
        if(V.Brace.bMissed)V.ExtraWear+=V.ClickQTE.FailureCost;
        if(UsesDoctorReel(V)){V.Doctor.Resolve(Result);V.bDoctorRetry=V.Brace.bMissed;}
        else ++V.Brace.Resolved;
        V.PullSinceQTE=0.;
        HumanFishingAudio::Play(this,V.Brace.bMissed?EHumanFishingSFX::QTEFail:EHumanFishingSFX::QTESuccess);
    }
    if(bBlocked || V.ClickQTE.IsBlocking())
    {
        V.bPulling=false;
        if(auto* AI=Cast<AAIController>(Pawn.GetController()))AI->StopMovement();
        Pawn.GetCharacterMovement()->StopMovementImmediately();
        if(auto* Anim=VisitorAnimation(Pawn))Anim->ShowStruggle(FMath::Fmod(GetWorld()->GetTimeSeconds(),1.7));
        if(!V.ClickQTE.IsBlocking())
        {V.Brace.CueStarted=-1.;V.LastWheelAt=-100.;if(auto* Anim=VisitorAnimation(Pawn))Anim->ShowStruggle(-1.);
         if(UsesDoctorReel(V) && V.bDoctorRetry)StartDoctorChallenge(V,Pawn);}
        return;
    }
    if(V.bScrollDriven && V.bPulling && GetWorld()->GetTimeSeconds()-V.LastWheelAt>.4)
    {SetReelInput(&Pawn,false);if(auto* AI=Cast<AAIController>(Pawn.GetController()))AI->StopMovement();Pawn.GetCharacterMovement()->StopMovementImmediately();}
    if(V.RouteBlockedAt>=0)return;
    V.WearSeconds+=Delta;
    if(V.WaterPhase==EWaterReelPhase::InWater)V.WaterWearSeconds+=Delta;
    if(V.bPulling)
    {
        V.ReelQuietSeconds=0.;V.PullSinceQTE+=Delta;V.Brace.PullSeconds+=Delta;V.Doctor.PhasePullSeconds+=Delta;
        const double Trigger=Profile->Struggle==EHumanFishingStruggle::MoonTide?2.4:4.;
        if(Profile->Struggle!=EHumanFishingStruggle::CapFeint && V.PullSinceQTE>=Trigger &&
            (Profile->CatchFinish==EHumanFishingCatchFinish::Shore || Profile->Struggle!=EHumanFishingStruggle::Steady))
        {const int32 Count=Profile->Struggle==EHumanFishingStruggle::MoonTide?6:Profile->Struggle==EHumanFishingStruggle::Pulse?5:4;
         StartClickQTE(V,Pawn,Count,Count==6?3.:Count==5?2.5:2.);}
    }
    else if(Profile->Struggle==EHumanFishingStruggle::Steady)
    {V.ReelQuietSeconds+=Delta;if(V.ReelQuietSeconds>=.5)V.PullSinceQTE=0.;}
}

double AHumanFishingBeachCrowd::SampleLineWear(ACharacter* Pedestrian)
{
    auto* V=FindVisitor(Pedestrian);const auto* Profile=FindProfile(V);
    return V && V->bReelActive && Profile?V->WearSeconds*GetLineWear(Pedestrian)+V->ExtraWear+V->WaterWearSeconds*DiverWaterWear:0.;
}

void AHumanFishingBeachCrowd::SampleBrace(FVisitor&,ACharacter&,double) {}

int32 AHumanFishingBeachCrowd::AdvanceSpecialReel(ACharacter* Pedestrian, const ACharacter* Fish, double& Progress)
{
    if(const auto* V=FindVisitor(Pedestrian);V && V->bReelActive && V->ClickQTE.IsBlocking())
    {Progress=V->Brace.Progress;return 0;}
    if(const auto* V=FindVisitor(Pedestrian);V && V->bReelActive && !V->bPulling)
    {Progress=V->Brace.Progress;return 0;}
    auto* Session=FindVisitor(Pedestrian);
    if(!Session || !Session->bReelActive)return -1;
    if(!CanAdvanceReel(Pedestrian))
    {Progress=Session->Brace.Progress;return Session->RouteBlockedAt>=0 && GetWorld()->GetTimeSeconds()-Session->RouteBlockedAt>=2.?-1:0;}
    if(UsesDoctorReel(*Session))return AdvanceDoctorReel(*Session,*Pedestrian,Progress);
    if (UsesMoonReel(Pedestrian))
    {
        auto* Visitor=FindVisitor(Pedestrian);
        return Visitor && Visitor->bReelActive?AdvanceMoonReel(*Visitor,*Pedestrian,Progress):-1;
    }
    if (UsesBraceReel(Pedestrian))
    {
        if (auto* Visitor = FindVisitor(Pedestrian); Visitor && Visitor->bReelActive && Visitor->bPulling)
        {
            return AdvanceBraceReel(*Visitor, *Pedestrian, Progress);
        }
        Progress = 0.;
        return -1;
    }
    if(NeedsWaterContact(Pedestrian))return AdvanceContactReel(Pedestrian, Fish, Progress);
    const double Distance=FVector::Dist2D(Pedestrian->GetActorLocation(),Session->ShoreGoal);
    const double Travel=FMath::Clamp(1.-FMath::Max(0.,Distance-DryCatchRadius)/FMath::Max(1.,Session->Brace.StartDistance-DryCatchRadius),0.,1.);
    Session->Brace.Progress=Progress=FMath::Max(Session->Brace.Progress,FMath::Min(Travel,Session->Brace.PullSeconds/MinPullSeconds));
    return Distance<=DryCatchRadius && Progress>=1.?1:0;
}

int32 AHumanFishingBeachCrowd::AdvanceMoonReel(FVisitor& Visitor, ACharacter& Pawn, double& Progress)
{
    auto& Reel=Visitor.Brace;
    Progress=Reel.Progress;
    const bool bRest=Visitor.ClickQTE.IsBlocking();
    auto* AI=Cast<AAIController>(Pawn.GetController());
    if (bRest || !Visitor.bPulling)
    {
        if(AI)AI->StopMovement();
        Pawn.GetCharacterMovement()->StopMovementImmediately();Reel.bNeedsRoute=true;return 0;
    }
    const double Distance=FVector::Dist2D(Pawn.GetActorLocation(),Visitor.ShoreGoal);
    const double Travel=FMath::Clamp(1.-FMath::Max(0.,Distance-DryCatchRadius)/FMath::Max(1.,Reel.StartDistance-DryCatchRadius),0.,1.);
    Reel.Progress=Progress=FMath::Max(Reel.Progress,FMath::Min(Travel,Reel.PullSeconds/MinPullSeconds));
    if (Distance<=DryCatchRadius) return Progress>=1.?1:0;
    if (Reel.bNeedsRoute)
    {
        Reel.bNeedsRoute=false;
        return AI && CanReach(Pawn,Visitor.ShoreGoal) && AI->MoveToLocation(Visitor.ShoreGoal,40.,false,true,true,false,nullptr,false)!=EPathFollowingRequestResult::Failed?0:-1;
    }
    return AI && AI->GetMoveStatus()!=EPathFollowingStatus::Idle?0:-1;
}

int32 AHumanFishingBeachCrowd::AdvanceBraceReel(FVisitor& Visitor, ACharacter& Pawn, double& Progress)
{
    FBraceReel& Brace = Visitor.Brace;
    Progress = Brace.Progress;
    if (Visitor.ClickQTE.IsBlocking())
    {
        return 0;
    }

    const double Distance = FVector::Dist2D(Pawn.GetActorLocation(), Visitor.ShoreGoal);
    const double Travel = FMath::Clamp(1. - FMath::Max(0., Distance - DryCatchRadius) /
        FMath::Max(1., Brace.StartDistance - DryCatchRadius), 0., 1.);
    Brace.Progress = FMath::Max(Brace.Progress, FMath::Min(Travel, Brace.PullSeconds / MinPullSeconds));
    auto* AI = Cast<AAIController>(Pawn.GetController());
    if (Brace.Resolved < UE_ARRAY_COUNT(BraceMarks) && Brace.Progress >= BraceMarks[Brace.Resolved])
    {
        Brace.Progress = Progress = BraceMarks[Brace.Resolved];
        StartClickQTE(Visitor,Pawn,6,3.);
        Brace.bStruck = Brace.bMissed = false;
        if (AI)
        {
            AI->StopMovement();
        }
        Pawn.GetCharacterMovement()->StopMovementImmediately();
        return 0;
    }
    Progress = Brace.Progress;
    if (Distance <= DryCatchRadius)
    {
        return Progress >= 1. ? 1 : 0;
    }
    if (Brace.bNeedsRoute)
    {
        Brace.bNeedsRoute = false;
        return AI && CanReach(Pawn, Visitor.ShoreGoal) &&
            AI->MoveToLocation(Visitor.ShoreGoal, 40., false, true, true, false, nullptr, false) !=
                EPathFollowingRequestResult::Failed ? 0 : -1;
    }
    return AI && AI->GetMoveStatus() != EPathFollowingStatus::Idle ? 0 : -1;
}

// The shared Slate HUD renders QTEs once, in logical coordinates for Retina.
void AHumanFishingBeachCrowd::DrawBraceReel(AHUD*,const ACharacter*,int32,int32) const {}

int32 AHumanFishingBeachCrowd::AdvanceContactReel(ACharacter* Pedestrian, const ACharacter* Fish, double& Progress)
{
    Progress = 0.;
    FVisitor* Visitor = FindVisitor(Pedestrian);
    if(Visitor && Visitor->ClickQTE.IsBlocking())return 0;
    if (!Visitor || !Fish)
    {
        return -1;
    }
    if(!Visitor->bPulling)return 0;
    const FVector Here = Pedestrian->GetActorLocation();
    double Remaining = 0.;
    if (Visitor->WaterPhase == EWaterReelPhase::Dry)
    {
        const double BankDistance = FVector::Dist2D(Here, Visitor->ShoreGoal);
        if (BankDistance > DryCatchRadius)
        {
            const AAIController* AI = Cast<AAIController>(Pedestrian->GetController());
            Remaining = BankDistance + FVector::Dist2D(Visitor->ShoreGoal, Visitor->WaterAnchor) +
                FVector::Dist(Visitor->WaterAnchor, Visitor->FishAnchor);
            Progress = FMath::Clamp(1. - Remaining / Visitor->TotalReelDistance, 0., .99);
            return AI && AI->GetMoveStatus() != EPathFollowingStatus::Idle ? 0 : -1;
        }
        if (auto* AI = Cast<AAIController>(Pedestrian->GetController()))
        {
            AI->StopMovement();
        }
        Pedestrian->GetCharacterMovement()->DisableMovement();
        Visitor->DryAnchor = Here;
        Visitor->WaterAnchor.Y = Here.Y;
        Visitor->WaterAnchor.Z = Here.Z;
        Visitor->bReachedWaterAnchor = false;
        Visitor->WaterPhase = EWaterReelPhase::Crossing;
    }
    const bool bCrossing = Visitor->WaterPhase == EWaterReelPhase::Crossing;
    const FVector Goal = bCrossing ? Visitor->WaterAnchor : Visitor->FishAnchor;
    FHitResult Hit;
    MoveDiver(*Pedestrian, Goal, DiverWaterSpeed, GetWorld()->GetDeltaSeconds(), Hit);
    const FVector After = Pedestrian->GetActorLocation();
    // A blocking sweep may leave a separation margin at the reported impact.
    const bool bHitFishCapsule = Hit.GetComponent() == Fish->GetCapsuleComponent();
    if (After.X < BeachBounds.Min.X && (bHitFishCapsule || CapsulesTouch(*Pedestrian, *Fish)))
    {
        return 1;
    }
    if (Hit.IsValidBlockingHit() || Hit.bStartPenetrating)
    {
        if(Visitor->RouteBlockedAt<0)Visitor->RouteBlockedAt=GetWorld()->GetTimeSeconds();
        return GetWorld()->GetTimeSeconds()-Visitor->RouteBlockedAt>=2.?-1:0;
    }
    Visitor->RouteBlockedAt=-1.;
    if (bCrossing && FVector::DistSquared(After, Goal) < 1.)
    {
        SampleLineWear(Pedestrian);
        Visitor->bReachedWaterAnchor = true;
        Visitor->WaterPhase = EWaterReelPhase::InWater;
        if (auto* Anim = VisitorAnimation(*Pedestrian))
        {
            Anim->BeginWaterEntry();
        }
    }
    Remaining = FVector::Dist(After, Goal) + (bCrossing ? FVector::Dist(Goal, Visitor->FishAnchor) : 0.);
    Progress = FMath::Clamp(1. - Remaining / Visitor->TotalReelDistance, 0., .99);
    return 0;
}

void AHumanFishingBeachCrowd::AdvanceReturn(FVisitor& Visitor, ACharacter& Pawn, float DeltaSeconds)
{
    const FVector Goal = Visitor.bReachedWaterAnchor ? Visitor.WaterAnchor : Visitor.DryAnchor;
    FHitResult Hit;
    MoveDiver(Pawn, Goal, DiverReturnSpeed, DeltaSeconds, Hit);
    if (FVector::DistSquared(Pawn.GetActorLocation(), Goal) >= 1.)
    {
        Visitor.StayUntil += DeltaSeconds;
        return;
    }
    if (Visitor.bReachedWaterAnchor)
    {
        Visitor.bReachedWaterAnchor = false;
        return;
    }
    Visitor.WaterPhase = EWaterReelPhase::Dry;
    Visitor.RouteAfter = GetWorld()->GetTimeSeconds() + .5;
    Pawn.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if (auto* Anim = VisitorAnimation(Pawn))
    {
        Anim->ClearFishingAction();
    }
}

AHumanFishingBeachCrowd::FVisitor* AHumanFishingBeachCrowd::FindVisitor(const ACharacter* Pedestrian)
{
    return Pedestrian
        ? Visitors.FindByPredicate([Pedestrian](const FVisitor& Visitor) { return Visitor.Pawn.Get() == Pedestrian; })
        : nullptr;
}

const AHumanFishingBeachCrowd::FVisitor* AHumanFishingBeachCrowd::FindVisitor(const ACharacter* Pedestrian) const
{
    return Pedestrian
        ? Visitors.FindByPredicate([Pedestrian](const FVisitor& Visitor) { return Visitor.Pawn.Get() == Pedestrian; })
        : nullptr;
}

const FHumanFishingCatchType* AHumanFishingBeachCrowd::FindProfile(const FVisitor* Visitor) const
{
    return Catalog ? Catalog->Types.Find(Visitor ? Visitor->Type : Tourist) : nullptr;
}

#if WITH_EDITOR
FHumanFishingBeachLayout AHumanFishingBeachCrowd::GetBeachLayout(const FBox& Bounds)
{
    // Mirrors FindInlandPoint and SidePoint. Update these together when retuning visitor routes.
    const FVector Size = Bounds.GetSize();
    FHumanFishingBeachLayout Layout;
    Layout.Roaming = FBox2D(FVector2D(Bounds.Min.X + Size.X * .12, Bounds.Min.Y + Size.Y * .22),
        FVector2D(Bounds.Min.X + Size.X * .45, Bounds.Max.Y - Size.Y * .22));
    Layout.EntryMinX = Bounds.Min.X + EdgeInset + 45.;
    Layout.EntryMaxX = FMath::Max(Layout.EntryMinX, Bounds.Min.X + Size.X * .61);
    Layout.NorthY = Bounds.Max.Y - EdgeInset;
    Layout.SouthY = Bounds.Min.Y + EdgeInset;
    return Layout;
}
#endif
