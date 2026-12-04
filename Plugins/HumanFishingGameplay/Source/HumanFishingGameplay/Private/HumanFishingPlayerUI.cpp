#include "HumanFishingPlayerUI.h"
#include "HumanFishingBeachCrowd.h"
#include "HumanFishingAbilities.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HumanFishingHUD.h"
#include "UObject/UnrealType.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingTravelZone.h"
#include "Camera/PlayerCameraManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

UHumanFishingPlayerUI::UHumanFishingPlayerUI()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHumanFishingPlayerUI::BeginPlay()
{
    Super::BeginPlay();
    Abilities=GetOwner()->FindComponentByClass<UHumanFishingAbilities>();
    if(!Abilities)
    {
        Abilities=NewObject<UHumanFishingAbilities>(GetOwner(),TEXT("OceanAbilities"));
        GetOwner()->AddInstanceComponent(Abilities);Abilities->RegisterComponent();
    }
    const FName Level(*UGameplayStatics::GetCurrentLevelName(this));
    bDeepOcean = Level == UHumanFishingSaveSubsystem::OceanLevel;
    if (auto* PC = GetLocalController())
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1, 0, .25f, FLinearColor::Black);
    if (auto* Save = GetSaveSubsystem())
    {
        Save->LevelReady(Level);
    }
}

APlayerController* UHumanFishingPlayerUI::GetLocalController() const
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
    return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

UHumanFishingInventory* UHumanFishingPlayerUI::GetInventory() const
{
    UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    return Instance ? Instance->GetSubsystem<UHumanFishingInventory>() : nullptr;
}

UHumanFishingSaveSubsystem* UHumanFishingPlayerUI::GetSaveSubsystem() const
{
    UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
    return Instance ? Instance->GetSubsystem<UHumanFishingSaveSubsystem>() : nullptr;
}

void UHumanFishingPlayerUI::EnsureOverlay(APlayerController* Controller)
{
    ULocalPlayer* Player = Controller->GetLocalPlayer();
    if (!Overlay && Player && Player->ViewportClient)
    {
        Overlay = SNew(SHumanFishingHUD, this);
        OverlayPlayer = Player;
        Player->ViewportClient->AddViewportWidgetForPlayer(Player, Overlay.ToSharedRef(), 20);
    }
}

void UHumanFishingPlayerUI::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    APlayerController* Controller = GetLocalController();
    if (!Controller)
    {
        return;
    }

    EnsureOverlay(Controller);
    if (bDeepOcean && GetWorld()->GetTimeSeconds() >= HealingPausedUntil)
    {
        if (UHumanFishingInventory* Inventory = GetInventory())
        {
            Inventory->ChangeHealth(OceanHealingPerSecond * DeltaTime);
        }
    }
    if (Controller->WasInputKeyJustPressed(EKeys::Tab))
    {
        SetBackpackOpen(true);
    }
}

bool UHumanFishingPlayerUI::AdvanceBeachHealth(bool bInWater, bool bGrounded)
{
    if (bDeepOcean || UGameplayStatics::IsGamePaused(this))
    {
        return false;
    }

    bOnBeach = !bInWater && (bOnBeach || bGrounded);
    UHumanFishingInventory* Inventory = GetInventory();
    if (!bOnBeach || !Inventory || bEvacuating)
    {
        return false;
    }

    const float DamageMultiplier = Inventory->HasMudskipper() ? .5f : 1.f;
    Inventory->ChangeHealth(-BeachDamagePerSecond * DamageMultiplier * GetWorld()->GetDeltaSeconds());
    bEvacuating = Inventory->GetHealth() <= 0.f;
    if (bEvacuating) Inventory->FinishBaitUse(false);
    return bEvacuating;
}

bool UHumanFishingPlayerUI::ApplyAttackDamage(float Damage, float HealingDelay)
{
    UHumanFishingInventory* Inventory = GetInventory();
    if (!Inventory || Damage <= 0.f)
    {
        return false;
    }
    Inventory->ChangeHealth(-Damage);
    HealingPausedUntil = GetWorld()->GetTimeSeconds() + HealingDelay;
    if (!bDeepOcean || Inventory->GetHealth() > 0.f)
    {
        return false;
    }

    // Knocked out at sea: return to where the fish entered the deep ocean.
    if(Abilities)Abilities->CancelSprint();
    APawn* Fish = Cast<APawn>(GetOwner());
    AController* Controller = Fish ? Fish->GetController() : nullptr;
    AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
    AActor* Start = Mode && Controller ? Mode->FindPlayerStart(Controller) : nullptr;
    if (!Start)
    {
        return false;
    }
    if (UPawnMovementComponent* Movement = Fish->GetMovementComponent())
    {
        Movement->StopMovementImmediately();
    }
    Fish->TeleportTo(Start->GetActorLocation(), Start->GetActorRotation());
    Controller->SetControlRotation(Start->GetActorRotation());
    return true;
}

bool UHumanFishingPlayerUI::TryStoreCatch(FName Type, TArray<FHumanFishingCaptureNotice>* Haul)
{
    UHumanFishingInventory* Inventory = GetInventory();
    const FHumanFishingCatchType* Definition = Catalog ? Catalog->Types.Find(Type) : nullptr;
    if (!Inventory || !Definition)
    {
        return false;
    }
    const bool bAlreadyCaught = Inventory->HasCaughtType(Type);
    if (!Inventory->TryAddCatch(Type, Definition->Size))
    {
        return false;
    }
    NewGuideType = bAlreadyCaught ? NAME_None : Type;
    if (Haul) Haul->Add({Type, !bAlreadyCaught});
    return true;
}

void UHumanFishingPlayerUI::ShowCaptureToast(FName Type)
{
    ShowHaulToast({{Type, Type == NewGuideType}}, false);
}

void UHumanFishingPlayerUI::ShowHaulToast(TArray<FHumanFishingCaptureNotice> Catches, bool bOutOfRoom)
{
    ToastCatches = MoveTemp(Catches);
    bHaulOutOfRoom = bOutOfRoom;
    ToastUntil = GetWorld()->GetTimeSeconds() + 2.5;
}

void UHumanFishingPlayerUI::ShowAlert(const FText& Text, float Seconds)
{
    AlertText = Text;
    AlertUntil = GetWorld()->GetTimeSeconds() + Seconds;
}

FText UHumanFishingPlayerUI::GetAlert() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() < AlertUntil ? AlertText : FText::GetEmpty();
}

FName UHumanFishingPlayerUI::GetToastType(int32 Index) const
{
    return ToastCatches.IsValidIndex(Index) && GetWorld() && GetWorld()->GetTimeSeconds() < ToastUntil
        ? ToastCatches[Index].Type : NAME_None;
}

bool UHumanFishingPlayerUI::IsNewGuideToast(int32 Index) const
{
    const auto* Save = GetSaveSubsystem();
    return !GetToastType(Index).IsNone() && ToastCatches[Index].bNewGuideEntry && (!Save || !Save->IsDeveloperMode());
}

void UHumanFishingPlayerUI::SetShopOpen(bool bOpen)
{
    bShopOpen=bOpen;
    if(bOpen && Abilities)Abilities->CancelSprint();
}

void UHumanFishingPlayerUI::SetBackpackOpen(bool bOpen)
{
    APlayerController* Controller = GetLocalController();
    if ((bOpen && bShopOpen) || !Controller || !Overlay || bBackpackOpen == bOpen || !UGameplayStatics::SetGamePaused(this, bOpen))
    {
        return;
    }

    bBackpackOpen = bOpen;
    if(bOpen && Abilities)Abilities->CancelSprint();
    Controller->FlushPressedKeys();
    Controller->SetShowMouseCursor(bOpen);
    if (bOpen)
    {
        Overlay->ResetPausePage();
        AHUD* HUD = Controller->GetHUD();
        if (HUD && HUD->Implements<UHumanFishingBackpackListener>())
        {
            IHumanFishingBackpackListener::Execute_OnBackpackOpening(HUD);
        }
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(Overlay->GetPausePanel());
        Controller->SetInputMode(InputMode);
    }
    else
    {
        Controller->SetInputMode(FInputModeGameOnly());
    }
}

namespace
{
UHumanFishingInventory* ProgressInventory(const UObject* WorldContextObject)
{
    UGameInstance* Game = UGameplayStatics::GetGameInstance(WorldContextObject);
    return Game ? Game->GetSubsystem<UHumanFishingInventory>() : nullptr;
}
}

int32 UHumanFishingBlueprintLibrary::GetCaptureCount(const UObject* WorldContextObject)
{
    const auto* Inventory = ProgressInventory(WorldContextObject);
    // Catches currently held. Rarity unlocks use the lifetime count instead.
    return Inventory ? Inventory->GetCatches().Num() : 0;
}

double UHumanFishingBlueprintLibrary::GetLineCapacity(const UObject* WorldContextObject, double BaseCapacity)
{
    const auto* Inventory = ProgressInventory(WorldContextObject);
    return Inventory && Inventory->HasBraidedLine() ? BaseCapacity * 1.25 : BaseCapacity;
}

int32 UHumanFishingBlueprintLibrary::GetSeaweedBalance(const UObject* WorldContextObject)
{
    const auto* Inventory = ProgressInventory(WorldContextObject);
    return Inventory ? Inventory->GetSeaweed() : 0;
}

void UHumanFishingPlayerUI::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (auto* Inventory = GetInventory()) Inventory->FinishBaitUse(true);
    ResetFishingCamera();
    if (ULocalPlayer* Player = OverlayPlayer.Get())
    {
        if (Player->ViewportClient && Overlay)
        {
            Player->ViewportClient->RemoveViewportWidgetForPlayer(Player, Overlay.ToSharedRef());
        }
    }
    Overlay.Reset();
    Super::EndPlay(EndPlayReason);
}

void UHumanFishingPlayerUI::UpdateFishingCamera(bool bFishing)
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    if (!Pawn)
    {
        return;
    }
    USpringArmComponent* Boom = FishingCameraBoom.Get();
    if (!Boom)
    {
        if (!bFishing)
        {
            return;
        }
        Boom = Pawn->FindComponentByClass<USpringArmComponent>();
        if (!Boom || !Boom->bUsePawnControlRotation || !Boom->bInheritPitch || Boom->IsUsingAbsoluteRotation())
        {
            return;
        }
        DefaultCameraRotation = Boom->GetRelativeRotation();
        FishingCameraBoom = Boom;
        FishingCameraBlend = 0.f;
        Boom->bInheritPitch = false;
    }

    constexpr float BlendSeconds = .4f;
    FishingCameraBlend = FMath::FInterpConstantTo(
        FishingCameraBlend, bFishing ? 1.f : 0.f, GetWorld()->GetDeltaSeconds(), 1.f / BlendSeconds);
    if (!bFishing && FishingCameraBlend <= 0.f)
    {
        ResetFishingCamera();
        return;
    }

    const float ViewPitch = FRotator::NormalizeAxis(Pawn->GetViewRotation().Pitch);
    const float FishingPitch = FMath::Min(ViewPitch,
        FMath::GetMappedRangeValueClamped(FVector2f(-55.f, 25.f), FVector2f(-55.f, -20.f), ViewPitch));
    FRotator Rotation = DefaultCameraRotation;
    Rotation.Pitch = FMath::Lerp(ViewPitch, FishingPitch, FMath::SmoothStep(0.f, 1.f, FishingCameraBlend));
    Boom->SetRelativeRotation(Rotation);
}

void UHumanFishingPlayerUI::ResetFishingCamera()
{
    if (USpringArmComponent* Boom = FishingCameraBoom.Get())
    {
        Boom->SetRelativeRotation(DefaultCameraRotation);
        Boom->bInheritPitch = true;
    }
    FishingCameraBoom.Reset();
    FishingCameraBlend = 0.f;
}

bool UHumanFishingBlueprintLibrary::UpdateBeachHealth(APawn* Fish, bool bInWater, bool bGrounded)
{
    UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    return UI && UI->AdvanceBeachHealth(bInWater, bGrounded);
}

bool UHumanFishingBlueprintLibrary::TryStoreCatch(APawn* Fish, FName Type)
{
    UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    return UI && UI->TryStoreCatch(Type);
}

void UHumanFishingBlueprintLibrary::ShowCaptureToast(APawn* Fish, FName Type)
{
    if (UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr)
    {
        UI->ShowCaptureToast(Type);
    }
}

void UHumanFishingBlueprintLibrary::UpdateFishingCamera(APawn* Fish, bool bFishing)
{
    if (UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr)
    {
        UI->UpdateFishingCamera(bFishing);
    }
}

void UHumanFishingBlueprintLibrary::ResetFishingCamera(APawn* Fish)
{
    if (UHumanFishingPlayerUI* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr)
    {
        UI->ResetFishingCamera();
    }
}


FText UHumanFishingPlayerUI::GetTravelPrompt() const
{
    const auto* Fish = Cast<APawn>(GetOwner());
    const auto* Zone = AHumanFishingTravelZone::FindNearby(Fish);
    return Zone && !bShopOpen && !bBackpackOpen ? Zone->GetPrompt(Fish) : FText::GetEmpty();
}

int32 UHumanFishingPlayerUI::GetTravelUnlockCost() const
{
    const auto* Fish=Cast<APawn>(GetOwner());const auto* Zone=AHumanFishingTravelZone::FindNearby(Fish);
    return Zone && Zone->IsLocked(Fish)?UHumanFishingInventory::CoveKeyCost:0;
}

bool UHumanFishingBlueprintLibrary::CanUseFishingInput(const UObject* WorldContextObject)
{
    const auto* Fish = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0);
    const auto* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    return UI && !UI->IsDeepOcean() && !UI->IsShopOpen() && !UI->IsBackpackOpen()
        && !AHumanFishingTravelZone::FindNearby(Fish);
}

bool UHumanFishingBlueprintLibrary::ReserveFishingBait(const UObject* WorldContextObject)
{
    auto* Inventory = ProgressInventory(WorldContextObject);
    if (!CanUseFishingInput(WorldContextObject)) return false;
    if (Inventory && Inventory->ReserveSelectedBait()) return true;
    if (auto* Fish = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0))
        if (auto* UI = Fish->FindComponentByClass<UHumanFishingPlayerUI>())
            UI->ShowAlert(NSLOCTEXT("HumanFishingBait", "Empty", "Out of bait — restock at Seaweed Exchange."));
    return false;
}

void UHumanFishingBlueprintLibrary::HookFishingBait(const UObject* WorldContextObject)
{
    if (auto* Inventory = ProgressInventory(WorldContextObject)) Inventory->CommitHookedBait();
}

void UHumanFishingBlueprintLibrary::FinishFishingBait(const UObject* WorldContextObject, bool bRetrieveBeforeHook)
{
    if (auto* Inventory = ProgressInventory(WorldContextObject)) Inventory->FinishBaitUse(bRetrieveBeforeHook);
}

void UHumanFishingBlueprintLibrary::PrepareFishingPause(UObject* WorldContextObject)
{
    if (!WorldContextObject) return;
    const auto* Phase = FindFProperty<FIntProperty>(WorldContextObject->GetClass(), TEXT("Phase"));
    if (Phase && Phase->GetPropertyValue_InContainer(WorldContextObject) <= 5)
    {
        FinishFishingBait(WorldContextObject, true);
        if (auto* Reset = WorldContextObject->FindFunction(TEXT("ResetFishing"))) WorldContextObject->ProcessEvent(Reset, nullptr);
    }
}

void UHumanFishingBlueprintLibrary::CancelFishingNet(AHumanFishingBeachCrowd* Crowd)
{
    if (IsValid(Crowd)) Crowd->CancelNetBait();
}
