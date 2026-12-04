#include "HumanFishingBeachCrowd.h"
#include "Components/StaticMeshComponent.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingVisitorAnimation.h"
#include "HumanFishingAudio.h"
#include "HumanFishingTutorial.h"
#include "AIController.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr double EscapeSeconds = 6.;

UHumanFishingPlayerUI* PlayerUI(const AActor* Actor)
{
    APawn* Fish = UGameplayStatics::GetPlayerPawn(Actor, 0);
    return Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
}
}

bool AHumanFishingBeachCrowd::PlaceNet(FVector Landing)
{
    if (GetCastBait() != EHumanFishingBait::Net) return false;
    if (!IsOnBeach(Landing)) return true;

    Net = NewObject<UStaticMeshComponent>(this);
    Net->SetStaticMesh(Catalog->NetMesh);
    Net->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Net->SetCanEverAffectNavigation(false);
    Net->RegisterComponent();

    SetActorEnableCollision(true);
    NetTrigger = NewObject<UBoxComponent>(this);
    NetTrigger->SetupAttachment(Net);
    const FBoxSphereBounds Bounds = Net->CalcBounds(FTransform::Identity);
    NetTrigger->SetRelativeLocation(Bounds.Origin);
    NetTrigger->InitBoxExtent(Bounds.BoxExtent);
    NetTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NetTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    NetTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    NetTrigger->SetCanEverAffectNavigation(false);
    NetTrigger->RegisterComponent();
    Net->SetWorldLocation(Landing);
    HumanFishingAudio::Play(this,EHumanFishingSFX::BaitLandSand);
    UHumanFishingTutorial::Notify(this,TEXT("Net"));
    if (auto* UI = PlayerUI(this))
        UI->ShowAlert(NSLOCTEXT("HFNet", "PlacedWithBait", "Net placed | Cast again to bait it | B to choose bait"), 4.f);
    return true;
}

bool AHumanFishingBeachCrowd::DidNetEscape() const
{
    return NetEscapeAt > 0. && !HeldVisitor.IsValid() && GetWorld()->GetTimeSeconds() >= NetEscapeAt;
}

void AHumanFishingBeachCrowd::NotifyActorBeginOverlap(AActor* OtherActor)
{
    Super::NotifyActorBeginOverlap(OtherActor);
    EnterNet(Cast<ACharacter>(OtherActor));
}

void AHumanFishingBeachCrowd::NotifyActorEndOverlap(AActor* OtherActor)
{
    Super::NotifyActorEndOverlap(OtherActor);
    if (bNetBaited && !HeldVisitor.IsValid())
        NetOccupants.Remove(Cast<ACharacter>(OtherActor));
}

void AHumanFishingBeachCrowd::EnterNet(ACharacter* Pawn)
{
    if (!IsValid(Pawn) || Pawn->IsActorBeingDestroyed() || !bNetBaited || HeldVisitor.IsValid() || DidNetEscape() || NetOccupants.Contains(Pawn))
        return;

    const FVisitor* Visitor = FindVisitor(Pawn);
    if (!Visitor || Visitor->WaterPhase != EWaterReelPhase::Dry)
        return;

    NetOccupants.Add(Pawn);
    // A rare encounter cannot bypass its challenge by becoming a passenger.
    if(UsesDoctorReel(*Visitor))NetOccupants.Swap(0,NetOccupants.Num()-1);
    if (NetEscapeAt == 0.)
    {
        GetGameInstance()->GetSubsystem<UHumanFishingInventory>()->CommitHookedBait();
        NetEscapeAt = GetWorld()->GetTimeSeconds() + EscapeSeconds;
    }
}

void AHumanFishingBeachCrowd::ReleaseNet(bool bHaul)
{
    NetTrigger->DestroyComponent();
    NetTrigger = nullptr;
    auto* UI = PlayerUI(this);
    TArray<FHumanFishingCaptureNotice> Stored;
    const int32 Trapped = NetOccupants.Num();
    // Give the first visitor first claim on backpack space.
    for (const auto& WeakPawn : NetOccupants)
    {
        ACharacter* Pawn = WeakPawn.Get();
        if (!Pawn) continue;
        const FVisitor* Visitor = FindVisitor(Pawn);
        if (bHaul && UI && Visitor && UI->TryStoreCatch(Visitor->Type, &Stored))
        {
            Pawn->Destroy();
            continue;
        }
        if (Pawn->GetRootComponent()->GetAttachParent() == Net)
        {
            // The reel can end over water. Put the passenger back on navigable sand.
            Pawn->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
            Pawn->SetActorTransform(PassengerStart, false, nullptr, ETeleportType::TeleportPhysics);
            Pawn->SetActorEnableCollision(bPassengerCollision);
            Pawn->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        }
        if (auto* Anim = Cast<UHumanFishingVisitorAnimation>(Pawn->GetMesh()->GetAnimInstance()))
            Anim->ClearFishingAction();
    }
    GetGameInstance()->GetSubsystem<UHumanFishingInventory>()->EquipNet();
    NetOccupants.Reset();
    NetEscapeAt = 0.;
    if (bHaul && UI && Trapped)
    {
        if (Stored.IsEmpty())
            UI->ShowAlert(NSLOCTEXT("HFNet", "BackpackFull", "Backpack out of room | Catch released"));
        else
        {
            const bool bOutOfRoom = Stored.Num() < Trapped;
            UI->ShowHaulToast(MoveTemp(Stored), bOutOfRoom, true);
        }
    }
    bNetBaited = false;
    Net->DestroyComponent();
    Net = nullptr;
}

ACharacter* AHumanFishingBeachCrowd::GetNetHookTarget() const
{
    return HeldVisitor.IsValid() || NetOccupants.IsEmpty() || DidNetEscape() ? nullptr : NetOccupants[0].Get();
}

FVector AHumanFishingBeachCrowd::GetFishingRingAnchor(const ACharacter* Visitor) const
{
    if (bNetBaited && HeldVisitor.IsValid()) return Net->Bounds.Origin;
    return Visitor ? Visitor->GetMesh()->GetSocketLocation(TEXT("Head_end")) : FVector::ZeroVector;
}

ACharacter* AHumanFishingBeachCrowd::GetReeledPassenger() const
{
    return HeldVisitor.IsValid() && NetOccupants.Num() == 2 ? NetOccupants[1].Get() : nullptr;
}

void AHumanFishingBeachCrowd::StartNetReel(ACharacter* Lead)
{
    HeldVisitor = Lead;
    NetOccupants.SetNum(FMath::Min(2, NetOccupants.Num()));
    NetTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // A two-cell tourist reels at 160 cm/s. Each occupied cell adds the same weight.
    int32 LoadCells = 0;
    for (const auto& Occupant : NetOccupants)
    {
        ACharacter* Pawn = Occupant.Get();
        if (!Pawn) continue;
        if (auto* AI = Cast<AAIController>(Pawn->GetController())) AI->StopMovement();
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        FVisitor* Visitor = FindVisitor(Pawn);
        Visitor->Destination.Reset();
        if (const auto* Profile = FindProfile(Visitor))
            LoadCells += Profile->Size.X * Profile->Size.Y;
        if (auto* Anim = Cast<UHumanFishingVisitorAnimation>(Pawn->GetMesh()->GetAnimInstance()))
            Anim->BeginNetStruggle();
    }
    Lead->GetCharacterMovement()->MaxWalkSpeed = 320.f / FMath::Max(1, LoadCells);
    if(const auto* V=FindVisitor(Lead);V && UsesDoctorReel(*V))
        Lead->GetCharacterMovement()->MaxWalkSpeed=FMath::Max(120.f,Lead->GetCharacterMovement()->MaxWalkSpeed);
    HeldSince = GetWorld()->GetTimeSeconds();
    Net->SetStaticMesh(Catalog->ClosedNetMesh);
    Net->AttachToComponent(Lead->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);

    if (ACharacter* Passenger = GetReeledPassenger())
    {
        PassengerStart = Passenger->GetActorTransform();
        bPassengerCollision = Passenger->GetActorEnableCollision();
        Passenger->GetCharacterMovement()->DisableMovement();
        Passenger->SetActorEnableCollision(false);
        Passenger->AttachToComponent(Net, FAttachmentTransformRules::KeepWorldTransform);
    }
}

bool AHumanFishingBeachCrowd::LandReeledNet()
{
    if (!bNetBaited || !HeldVisitor.IsValid()) return false;
    if(const auto* V=FindVisitor(HeldVisitor.Get());V && UsesDoctorReel(*V) && !V->Doctor.bReadyForCapture)return false;
    ReleaseNet(true);
    return true;
}

void AHumanFishingBeachCrowd::CancelNetBait()
{
    if (!bNetBaited) return;
    if (DidNetEscape())
        if (auto* UI = PlayerUI(this))
            UI->ShowAlert(NSLOCTEXT("HFNet", "Escape", "The bait is gone and the Net is empty"));
    ReleaseNet(false);
}
