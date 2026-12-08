#include "HumanFishingShark.h"
#include "HumanFishingAchievements.h"
#include "HumanFishingAudio.h"
#include "HumanFishingSharkAnimation.h"
#include "HumanFishingOceanThreat.h"
#include "Engine/GameInstance.h"

#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/PackageName.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "HumanFishingShark"

namespace
{
constexpr float ReachedPatrolPoint = 200.f;
constexpr float PatrolPointTimeout = 12.f;
constexpr float MaxSwimPitch = 40.f;
const FLinearColor SharkGrey(.32f, .38f, .44f);

TAutoConsoleVariable<bool> CVarSharkDebug(TEXT("hf.SharkDebug"), false,
    TEXT("Draw where each chasing shark is aiming: red to the intercept point, yellow from the fish."));

UStaticMeshComponent* MakePart(AActor* Owner, USceneComponent* Parent, FName Name, UStaticMesh* Mesh,
    const FVector& Location, const FRotator& Rotation, const FVector& Scale)
{
    auto* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Part->SetupAttachment(Parent);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeTransform(FTransform(Rotation, Location, Scale));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    return Part;
}

#if WITH_EDITORONLY_DATA
USphereComponent* MakePreview(AActor* Owner, USceneComponent* Parent, FName Name, const FColor& Color)
{
    auto* Preview = Owner->CreateDefaultSubobject<USphereComponent>(Name);
    Preview->SetupAttachment(Parent);
    Preview->bIsEditorOnly = true;
    Preview->SetHiddenInGame(true);
    Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Preview->SetGenerateOverlapEvents(false);
    Preview->SetCanEverAffectNavigation(false);
    Preview->ShapeColor = Color;
    Preview->bDrawOnlyIfSelected = true;
    return Preview;
}
#endif
}

AHumanFishingShark::AHumanFishingShark()
{
    PrimaryActorTick.bCanEverTick = true;

    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    Collision->InitSphereRadius(90.f);
    // The shark sweeps against level geometry so it can't swim through rocks, but it never blocks the fish.
    Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Collision->SetCollisionObjectType(ECC_WorldDynamic);
    Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
    Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Collision->SetGenerateOverlapEvents(false);
    Collision->SetCanEverAffectNavigation(false);
    RootComponent = Collision;

    VisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SharkVisual"));
    VisualMesh->SetupAttachment(Collision);
    VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VisualMesh->SetCanEverAffectNavigation(false);
    VisualMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
    Body = MakePart(this, Collision, TEXT("Body"), SphereMesh.Object,
        FVector::ZeroVector, FRotator::ZeroRotator, FVector(3.2f, 1.f, 1.1f));
    Fin = MakePart(this, Collision, TEXT("Fin"), ConeMesh.Object,
        FVector(10.f, 0.f, 60.f), FRotator(0.f, 0.f, 0.f), FVector(.55f, .12f, .65f));
    Tail = MakePart(this, Collision, TEXT("Tail"), ConeMesh.Object,
        FVector(-175.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f), FVector(.7f, .12f, .6f));

#if WITH_EDITORONLY_DATA
    DetectionPreview = MakePreview(this, Collision, TEXT("DetectionPreview"), FColor(255, 170, 40));
    LosePreview = MakePreview(this, Collision, TEXT("LosePreview"), FColor(90, 160, 255));
    PatrolPreview = MakePreview(this, Collision, TEXT("PatrolPreview"), FColor(80, 220, 120));
#endif
}

EHumanFishingSharkState AHumanFishingShark::ChooseState(EHumanFishingSharkState Current,
    const FHumanFishingSharkSenses& Senses, const FHumanFishingSharkRanges& Ranges, bool& bOutSteal)
{
    bOutSteal = false;
    if (Senses.bCoolingDown)
    {
        return EHumanFishingSharkState::Retreat;
    }
    if (!Senses.bTargetAvailable)
    {
        return EHumanFishingSharkState::Patrol;
    }

    const float Lose = FMath::Max(Ranges.LoseRadius, Ranges.DetectionRadius);
    if (Current == EHumanFishingSharkState::Chase)
    {
        if (Senses.TargetDistance <= Ranges.ContactRadius)
        {
            bOutSteal = true;
            return EHumanFishingSharkState::Retreat;
        }
        return Senses.TargetDistance > Lose ? EHumanFishingSharkState::Patrol : EHumanFishingSharkState::Chase;
    }
    return Senses.TargetDistance <= Ranges.DetectionRadius ? EHumanFishingSharkState::Chase
        : EHumanFishingSharkState::Patrol;
}

void AHumanFishingShark::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ConfigureVisual();
    for (UStaticMeshComponent* Part : { Body.Get(), Fin.Get(), Tail.Get() })
    {
        if (Part && Part->GetStaticMesh() && !Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
        {
            if (UMaterialInstanceDynamic* Material = Part->CreateAndSetMaterialInstanceDynamic(0))
            {
                Material->SetVectorParameterValue(TEXT("Color"), SharkGrey);
            }
        }
    }
#if WITH_EDITORONLY_DATA
    // The spheres scale with the actor, so cancel that out to show the real ranges.
    const float Scale = FMath::Max(GetActorScale3D().GetAbsMax(), KINDA_SMALL_NUMBER);
    if (DetectionPreview) DetectionPreview->SetSphereRadius(DetectionRadius / Scale);
    if (LosePreview) LosePreview->SetSphereRadius(FMath::Max(LoseRadius, DetectionRadius) / Scale);
    if (PatrolPreview) PatrolPreview->SetSphereRadius(PatrolRadius / Scale);
#endif
}

void AHumanFishingShark::BeginPlay()
{
    Super::BeginPlay();
    ConfigureVisual();
    Home = GetActorLocation();
    PickPatrolPoint(Home);
}

float AHumanFishingShark::ScaleForLoad(float Base, float Load, float FullLoadBonus)
{
    return Base * (1.f + FMath::Clamp(Load, 0.f, 1.f) * FMath::Max(FullLoadBonus, 0.f));
}

FVector AHumanFishingShark::PredictIntercept(const FVector& SharkLocation, float SharkSpeed,
    const FVector& TargetLocation, const FVector& TargetVelocity, float MaxLeadTime)
{
    if (!(MaxLeadTime > 0.f) || !(SharkSpeed > 0.f) || TargetVelocity.IsNearlyZero())
    {
        return TargetLocation;
    }

    // Find the earliest time t > 0 when the target, moving in a straight line, is exactly
    // SharkSpeed * t away from the shark: |Offset + Velocity * t| = Speed * t.
    const FVector Offset = TargetLocation - SharkLocation;
    const double A = TargetVelocity.SizeSquared() - double(SharkSpeed) * SharkSpeed;
    const double B = 2.0 * FVector::DotProduct(Offset, TargetVelocity);
    const double C = Offset.SizeSquared();

    double Time = -1.0;
    if (FMath::Abs(A) < UE_KINDA_SMALL_NUMBER)
    {
        // Equal speeds: the equation is linear, and only a target coming closer can be met.
        if (B < 0.0)
        {
            Time = -C / B;
        }
    }
    else
    {
        const double Discriminant = B * B - 4.0 * A * C;
        if (Discriminant >= 0.0)
        {
            const double Root = FMath::Sqrt(Discriminant);
            const double First = (-B - Root) / (2.0 * A);
            const double Second = (-B + Root) / (2.0 * A);
            const double Earliest = FMath::Min(First, Second);
            Time = Earliest > 0.0 ? Earliest : FMath::Max(First, Second);
        }
    }

    // The target is too fast to meet: lead by roughly how long the shark needs to get there.
    if (!(Time > 0.0))
    {
        Time = FMath::Sqrt(C) / SharkSpeed;
    }
    return TargetLocation + TargetVelocity * float(FMath::Min(Time, double(MaxLeadTime)));
}

FHumanFishingSharkRanges AHumanFishingShark::GetRanges(float Load) const
{
    FHumanFishingSharkRanges Ranges;
    Ranges.DetectionRadius = ScaleForLoad(DetectionRadius, Load, FullLoadDetectionBonus);
    Ranges.LoseRadius = ScaleForLoad(FMath::Max(LoseRadius, DetectionRadius), Load, FullLoadDetectionBonus);
    Ranges.ContactRadius = ContactRadius;
    return Ranges;
}

APawn* AHumanFishingShark::FindTarget(UHumanFishingPlayerUI*& OutUI) const
{
    if(auto* GI=GetGameInstance())if(auto* Threat=GI->GetSubsystem<UHumanFishingOceanThreatSubsystem>())
        if(ManagedId.IsValid() && Threat->IsEntryProtected()){OutUI=nullptr;return nullptr;}
    APawn* Fish = UGameplayStatics::GetPlayerPawn(this, 0);
    OutUI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    if (!Fish)
    {
        return nullptr;
    }
    // Trading at the stall or looking at the backpack is a safe moment.
    if (OutUI && (OutUI->IsShopOpen() || OutUI->IsBackpackOpen()))
    {
        return nullptr;
    }
    if (bOnlyChaseWhenCarrying)
    {
        const UHumanFishingInventory* Inventory = OutUI ? OutUI->GetInventory() : nullptr;
        if (!Inventory || Inventory->GetCatches().Num() == 0)
        {
            return nullptr;
        }
    }
    return Fish;
}

void AHumanFishingShark::BeginArrival(const FVector& Ingress)
{bArriving=true;ArrivalGoal=Ingress;ArrivalAge=0.f;}

void AHumanFishingShark::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(ShockFlash>0.f)
    {
        ShockFlash=FMath::Max(0.f,ShockFlash-DeltaSeconds);
        if(ShockOverlay)ShockOverlay->SetScalarParameterValue(TEXT("Strength"),ShockFlash*1.6f);
        if(ShockFlash<=0.f)VisualMesh->SetOverlayMaterial(nullptr);
    }
    if(StunLeft>0.f)
    {
        auto* Threat=GetGameInstance()?GetGameInstance()->GetSubsystem<UHumanFishingOceanThreatSubsystem>():nullptr;
        StunLeft=ManagedId.IsValid() && Threat?Threat->StunRemaining(ManagedId):FMath::Max(0.f,StunLeft-DeltaSeconds);
        if(StunLeft>0 && StunLeft<=5.f && !bWakeWarningPlayed)
        {bWakeWarningPlayed=true;HumanFishingAudio::Play(this,EHumanFishingSFX::SharkArrival);
         if(auto* Fish=UGameplayStatics::GetPlayerPawn(this,0))if(auto* UI=Fish->FindComponentByClass<UHumanFishingPlayerUI>())
            UI->ShowAlert(NSLOCTEXT("HFShark","Waking","A stunned shark is waking up."),2.f);}
        CurrentSpeed=0.f;JawOpen=FMath::FInterpTo(JawOpen,0.f,DeltaSeconds,12.f);
        VisualBank=FMath::FInterpTo(VisualBank,18.f,DeltaSeconds,3.f);
        VisualMesh->SetRelativeRotation(FRotator(0,VisualYaw,VisualBank));
        if(StunLeft<=0.f)
        {CooldownLeft=FMath::Max(CooldownLeft,10.f);SetState(EHumanFishingSharkState::Retreat,nullptr);PickPatrolPoint(GetActorLocation());}
        return;
    }
    if(bArriving)
    {
        ArrivalAge+=DeltaSeconds;
        if((ArrivalAge>=5.f && FVector::Dist(GetActorLocation(),ArrivalGoal)<180.f) || ArrivalAge>=16.f)
        {bArriving=false;Home=GetActorLocation();PickPatrolPoint(Home);}
        else {SwimToward(ArrivalGoal,PatrolSpeed,PatrolTurnRate,DeltaSeconds);return;}
    }
    CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaSeconds);

    UHumanFishingPlayerUI* UI = nullptr;
    APawn* Target = FindTarget(UI);
    FHumanFishingSharkSenses Senses;
    Senses.bTargetAvailable = Target != nullptr;
    Senses.TargetDistance = Target ? FVector::Dist(Target->GetActorLocation(), GetActorLocation())
        : TNumericLimits<float>::Max();
    Senses.bCoolingDown = CooldownLeft > 0.f;
    const float JawTarget=Target && !Senses.bCoolingDown && Senses.TargetDistance<350.f ? 1.f : 0.f;
    JawOpen=FMath::FInterpTo(JawOpen,JawTarget,DeltaSeconds,10.f);

    // A heavier backpack is easier to notice and worth chasing harder.
    const UHumanFishingInventory* Inventory = UI ? UI->GetInventory() : nullptr;
    const float Load = Inventory ? Inventory->GetLoadFraction() : 0.f;

    bool bSteal = false;
    const EHumanFishingSharkState Next = ChooseState(State, Senses, GetRanges(Load), bSteal);
    if (bSteal)
    {
        StealFrom(UI);
    }
    else
    {
        SetState(Next, UI);
    }

    // Keep watching how the fish moves even before a chase, so the first intercept aim is already sensible.
    TargetVelocityEstimate = Target
        ? FMath::VInterpTo(TargetVelocityEstimate, Target->GetVelocity(), DeltaSeconds, InterceptReaction)
        : FVector::ZeroVector;

    if (State == EHumanFishingSharkState::Chase && Target)
    {
        const float Speed = ScaleForLoad(ChaseSpeed, Load, FullLoadChaseSpeedBonus);
        // A heavier backpack makes the shark commit to cutting the fish off from farther ahead.
        const float LeadTime = bInterceptTarget ? ScaleForLoad(InterceptLeadTime, Load, FullLoadInterceptBonus) : 0.f;
        const FVector Aim = ClampToSwimArea(PredictIntercept(GetActorLocation(), Speed, Target->GetActorLocation(),
            TargetVelocityEstimate, LeadTime));
#if ENABLE_DRAW_DEBUG
        if (CVarSharkDebug.GetValueOnGameThread())
        {
            DrawDebugLine(GetWorld(), GetActorLocation(), Aim, FColor::Red, false, 0.f, 0, 4.f);
            DrawDebugSphere(GetWorld(), Aim, 60.f, 12, FColor::Red);
            DrawDebugLine(GetWorld(), Target->GetActorLocation(), Aim, FColor::Yellow, false, 0.f, 0, 2.f);
        }
#endif
        SwimToward(Aim, Speed, ChaseTurnRate, DeltaSeconds);
        return;
    }

    PatrolPointTimeLeft -= DeltaSeconds;
    if (PatrolPointTimeLeft <= 0.f || FVector::Dist(GetActorLocation(), PatrolPoint) < ReachedPatrolPoint)
    {
        PickPatrolPoint(Target ? Target->GetActorLocation() : GetActorLocation());
    }
    SwimToward(PatrolPoint, PatrolSpeed, PatrolTurnRate, DeltaSeconds);
}

void AHumanFishingShark::SetState(EHumanFishingSharkState NewState, UHumanFishingPlayerUI* UI)
{
    if (NewState == State)
    {
        return;
    }
    const EHumanFishingSharkState Previous = State;
    State = NewState;
    if (UI)
    {
        if (NewState == EHumanFishingSharkState::Chase)
        {
            HumanFishingAudio::Play(this,EHumanFishingSFX::SharkAlert);
            UI->ShowAlert(LOCTEXT("Chasing", "A shark is chasing you!"), 2.5f);
        }
        else if (Previous == EHumanFishingSharkState::Chase && NewState == EHumanFishingSharkState::Patrol)
        {
            UI->ShowAlert(LOCTEXT("Escaped", "You escaped the shark."), 2.f);
        }
    }
    OnSharkStateChanged(NewState);
}

void AHumanFishingShark::StealFrom(UHumanFishingPlayerUI* UI)
{
    // Swim away from where the bite happened, before a knockout moves the fish.
    const AActor* Fish = UI ? UI->GetOwner() : nullptr;
    PickPatrolPoint(Fish ? Fish->GetActorLocation() : GetActorLocation());
    CooldownLeft = StealCooldown;
    SetState(EHumanFishingSharkState::Retreat, nullptr);

    // Each bite takes the most valuable catch, so escaping early saves the rest.
    UHumanFishingInventory* Inventory = UI ? UI->GetInventory() : nullptr;
    const UHumanFishingCatalog* Catalog = UI ? UI->GetCatalog() : nullptr;
    FHumanFishingCatch Stolen;
    const bool bStole = Inventory && Inventory->StealMostValuableCatch(Catalog, Stolen);
    const bool bKnockedOut = UI && UI->ApplyAttackDamage(BiteDamage, HealingDelayAfterBite);
    JawOpen=0.f;

    if (UI)
    {
        const FHumanFishingCatchType* Profile = bStole && Catalog ? Catalog->Types.Find(Stolen.Type) : nullptr;
        const FText Name = Profile ? Profile->DisplayName : FText::FromName(Stolen.Type);
        FText Message;
        if (bStole)
        {
            Message = bKnockedOut
                ? FText::Format(LOCTEXT("StoleKnockedOut", "The shark stole your {0} and knocked you out!"), Name)
                : FText::Format(LOCTEXT("Stole", "The shark bit you and stole your {0}!"), Name);
        }
        else
        {
            Message = bKnockedOut ? LOCTEXT("KnockedOut", "The shark knocked you out!")
                : LOCTEXT("Bit", "The shark bit you!");
        }
        UI->ShowAlert(Message, 3.5f);
    }
    OnCatchesStolen(bStole ? 1 : 0);
}

void AHumanFishingShark::PickPatrolPoint(const FVector& AvoidLocation)
{
    // Try a few random points and keep the one farthest from whatever the shark should swim away from.
    float BestDistance = -1.f;
    for (int32 Attempt = 0; Attempt < 4; ++Attempt)
    {
        const FVector2D Flat = FMath::RandPointInCircle(PatrolRadius);
        const FVector Candidate = ClampToSwimArea(Home + FVector(Flat.X, Flat.Y, FMath::FRandRange(-VerticalRange, VerticalRange)));
        const float Distance = FVector::DistSquared(Candidate, AvoidLocation);
        if (Distance > BestDistance)
        {
            BestDistance = Distance;
            PatrolPoint = Candidate;
        }
    }
    PatrolPointTimeLeft = PatrolPointTimeout;
}

FVector AHumanFishingShark::ClampToSwimArea(FVector Location) const
{
    if(ManagedId.IsValid())if(auto* GI=GetGameInstance())if(auto* Threat=GI->GetSubsystem<UHumanFishingOceanThreatSubsystem>())
        return Threat->GetSwimBounds().GetClosestPointTo(Location);
    Location.Z = FMath::Clamp(Location.Z, Home.Z - VerticalRange, Home.Z + VerticalRange);
    return Location;
}

void AHumanFishingShark::SwimToward(const FVector& Goal, float Speed, float TurnRate, float DeltaSeconds)
{
    const FVector ToGoal = Goal - GetActorLocation();
    if (ToGoal.IsNearlyZero() || DeltaSeconds <= 0.f)
    {
        return;
    }

    FRotator Desired = ToGoal.Rotation();
    Desired.Pitch = FMath::Clamp(Desired.Pitch, -MaxSwimPitch, MaxSwimPitch);
    Desired.Roll = 0.f;
    const FRotator Facing = FMath::RInterpConstantTo(GetActorRotation(), Desired, DeltaSeconds, TurnRate);
    const float Turn=FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,Desired.Yaw);
    VisualBank=FMath::FInterpTo(VisualBank,FMath::Clamp(-Turn*.3f,-18.f,18.f),DeltaSeconds,4.f);
    VisualMesh->SetRelativeRotation(FRotator(0,VisualYaw,VisualBank));
    SetActorRotation(Facing);

    CurrentSpeed = FMath::FInterpTo(CurrentSpeed, Speed, DeltaSeconds, 2.f);
    const FVector Move = Facing.Vector() * CurrentSpeed * DeltaSeconds;
    FHitResult Hit;
    AddActorWorldOffset(Move, true, &Hit);
    if (Hit.bBlockingHit)
    {
        // Slide along rocks instead of stopping dead, and pick a new patrol point.
        AddActorWorldOffset(FVector::VectorPlaneProject(Move * (1.f - Hit.Time), Hit.Normal), true);
        PatrolPointTimeLeft = 0.f;
    }

    const FVector Location = GetActorLocation();
    const FVector Clamped = ClampToSwimArea(Location);
    if (!Clamped.Equals(Location))
    {
        SetActorLocation(Clamped);
    }
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs SpawnSharkCommand(
    TEXT("hf.shark"), TEXT("Spawn a shark ahead of the fish for testing: hf.shark [distance, default 2000]"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        APawn* Fish = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
        if (!Fish)
        {
            return;
        }
        const float Distance = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 2000.f;
        FVector Ahead = Fish->GetViewRotation().Vector();
        Ahead.Z = 0.f;
        Ahead = Ahead.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
        const FVector Location = Fish->GetActorLocation() + Ahead * Distance;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        World->SpawnActor<AHumanFishingShark>(Location, (-Ahead).Rotation(), Params);
    }));
#endif

#undef LOCTEXT_NAMESPACE

void AHumanFishingShark::ConfigureVisual()
{
    if (FPackageName::DoesPackageExist(TEXT("/Game/HumanFishing/Ocean/Fauna/SK_Shark_Jaw")))
    {
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/HumanFishing/Ocean/Fauna/SK_Shark_Jaw.SK_Shark_Jaw"));
        if (Mesh)
        {
            if(VisualMesh->GetSkeletalMeshAsset()!=Mesh)VisualMesh->SetSkeletalMesh(Mesh);
            const FVector Size=Mesh->GetBounds().BoxExtent*2.;
            VisualMesh->SetRelativeScale3D(FVector(380.f/FMath::Max(Size.X,Size.Y)));
            VisualYaw=Size.Y>Size.X ? 90.f : 0.f;
            const FReferenceSkeleton& Skeleton=Mesh->GetRefSkeleton();
            auto BonePosition=[&Skeleton](FName Name)
            {
                int32 Index=Skeleton.FindBoneIndex(Name);if(Index==INDEX_NONE)return FVector::ZeroVector;
                FTransform Transform=Skeleton.GetRefBonePose()[Index];
                while((Index=Skeleton.GetParentIndex(Index))!=INDEX_NONE)Transform*=Skeleton.GetRefBonePose()[Index];
                return Transform.GetTranslation();
            };
            const FVector Nose=BonePosition(TEXT("Face"))-BonePosition(TEXT("Spine1"));
            if(!Nose.IsNearlyZero())VisualYaw=-FMath::RadiansToDegrees(FMath::Atan2(Nose.Y,Nose.X));
            VisualMesh->SetRelativeRotation(FRotator(0,VisualYaw,0));
        }
    }
    if(VisualMesh->GetSkeletalMeshAsset())
    {
        // Animation instance state is transient; always initialize it, even for a serialized mesh.
        VisualYaw=VisualMesh->GetRelativeRotation().Yaw;
        if(VisualMesh->GetAnimClass()!=UHumanFishingSharkAnimation::StaticClass())
            VisualMesh->SetAnimInstanceClass(UHumanFishingSharkAnimation::StaticClass());
        if(auto* Animation=Cast<UHumanFishingSharkAnimation>(VisualMesh->GetAnimInstance()))
            Animation->SwimAnimation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Ocean/Fauna/A_Shark_Jaw_Swim.A_Shark_Jaw_Swim"));
        VisualMesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        VisualMesh->bEnableUpdateRateOptimizations=true;
        if(!ShockOverlay)if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HumanFishing/Ocean/Fauna/M_JellyshockFlash.M_JellyshockFlash")))
            ShockOverlay=UMaterialInstanceDynamic::Create(Material,this);
    }
    const bool bHasVisual=VisualMesh->GetSkeletalMeshAsset()!=nullptr;
    for (auto* Part : {Body.Get(),Fin.Get(),Tail.Get()}) { Part->SetVisibility(!bHasVisual); Part->SetHiddenInGame(bHasVisual); }
}

float AHumanFishingShark::GetSwimAnimationRate() const
{return StunLeft>0.f?.12f:FMath::Clamp(CurrentSpeed/FMath::Max(1.f,PatrolSpeed),.5f,2.2f);}
void AHumanFishingShark::ApplyStun(float Seconds)
{
    if(!FMath::IsFinite(Seconds) || Seconds<=0.f)return;
    StunLeft=FMath::Clamp(Seconds,0.f,180.f);CurrentSpeed=0.f;JawOpen=0.f;bWakeWarningPlayed=false;
    if(ManagedId.IsValid())if(auto* GI=GetGameInstance())if(auto* Threat=GI->GetSubsystem<UHumanFishingOceanThreatSubsystem>())
        Threat->Stun(ManagedId,StunLeft);
    ShockFlash=.6f;if(ShockOverlay)VisualMesh->SetOverlayMaterial(ShockOverlay);
    SetState(EHumanFishingSharkState::Stunned,nullptr);
    if(auto* Fish=UGameplayStatics::GetPlayerPawn(this,0))if(auto* UI=Fish->FindComponentByClass<UHumanFishingPlayerUI>())
        UI->ShowAlert(FText::Format(NSLOCTEXT("HumanFishingShark","StunConfirmed","Shark stunned ({0}s)."),FMath::CeilToInt(StunLeft)),2.f);
}

void AHumanFishingShark::Defeat()
{
    HumanFishingAchievements::Unlock(this,EHumanFishingAchievement::SharkSlayer);
    if(ManagedId.IsValid())if(auto* GI=GetGameInstance())if(auto* Threat=GI->GetSubsystem<UHumanFishingOceanThreatSubsystem>())
        Threat->Defeat(ManagedId);
    Destroy();
}
