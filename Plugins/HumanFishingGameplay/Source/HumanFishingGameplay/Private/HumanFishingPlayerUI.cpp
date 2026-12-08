#include "HumanFishingPlayerUI.h"
#include "EngineUtils.h"
#include "HumanFishingTutorial.h"
#include "HumanFishingBeachCrowd.h"
#include "HumanFishingAbilities.h"
#include "HumanFishingOrbitCamera.h"
#include "HumanFishingClam.h"
#include "HumanFishingAudio.h"
#include "HumanFishingAchievements.h"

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
#include "HumanFishingGallery.h"
#include "HumanFishingOceanThreat.h"
#include "Camera/PlayerCameraManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

UHumanFishingPlayerUI::UHumanFishingPlayerUI()
{
    PrimaryComponentTick.bCanEverTick = true;
}

bool UHumanFishingPlayerUI::IsTutorialOpen() const
{auto* T=UHumanFishingTutorial::Get(this);return T && T->IsModalOpen();}

void UHumanFishingPlayerUI::BeginPlay()
{
    Super::BeginPlay();
    Abilities=GetOwner()->FindComponentByClass<UHumanFishingAbilities>();
    if(!Abilities)
    {
        Abilities=NewObject<UHumanFishingAbilities>(GetOwner(),TEXT("OceanAbilities"));
        GetOwner()->AddInstanceComponent(Abilities);Abilities->RegisterComponent();
    }
    if (!GetOwner()->FindComponentByClass<UHumanFishingOrbitCamera>())
    {
        auto* Orbit = NewObject<UHumanFishingOrbitCamera>(GetOwner(), TEXT("OrbitCamera"));
        GetOwner()->AddInstanceComponent(Orbit);
        Orbit->RegisterComponent();
    }
    const FName Level(*UGameplayStatics::GetCurrentLevelName(this));
    bDeepOcean = Level == UHumanFishingSaveSubsystem::OceanLevel;
    if(!GetOwner()->FindComponentByClass<UHumanFishingTutorial>()){auto* T=NewObject<UHumanFishingTutorial>(GetOwner(),TEXT("ContextualTutorial"));GetOwner()->AddInstanceComponent(T);T->RegisterComponent();}
    if (auto* PC = GetLocalController())
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1, 0, .25f, FLinearColor::Black);
    if (auto* Save = GetSaveSubsystem())
    {
        Save->LevelReady(Level);
    }
    // Saves from before achievements existed earn their progress ones quietly.
    HumanFishingAchievements::Evaluate(this, false);
    if(bDeepOcean)if(auto* GI=GetWorld()->GetGameInstance())
        if(auto* Threat=GI->GetSubsystem<UHumanFishingOceanThreatSubsystem>())Threat->EnterOcean(GetWorld());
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
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))
        Audio->UpdatePlayer(this,bDeepOcean || (Abilities && Abilities->IsUnderwater()),bBackpackOpen || bShopOpen);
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
    if (UHumanFishingInventory* Inventory = GetInventory())
    {
        Inventory->AddPlayTime(DeltaTime);
        if (!Inventory->HasSeenEnding() && Inventory->IsGalleryComplete() && !bBackpackOpen && !bShopOpen && !bGalleryOpen && !IsTutorialOpen())
        {
            ShowEnding();
        }
    }
}

bool UHumanFishingPlayerUI::AdvanceBeachHealth(bool bInWater, bool bGrounded)
{
    if (bDeepOcean || UGameplayStatics::IsGamePaused(this))
    {
        return false;
    }

    bOnBeach = !bInWater && (bOnBeach || bGrounded);
    if(bOnBeach)UHumanFishingTutorial::Notify(this,TEXT("Land"));
    UHumanFishingInventory* Inventory = GetInventory();
    if (!bOnBeach || !Inventory || bEvacuating)
    {
        return false;
    }

    const float DamageMultiplier = Inventory->HasMudskipper() ? .5f : 1.f;
    Inventory->ChangeHealth(-BeachDamagePerSecond * DamageMultiplier * GetWorld()->GetDeltaSeconds());
    bEvacuating = Inventory->GetHealth() <= 0.f;
    if (bEvacuating)
    {
        Inventory->FinishBaitUse(false);
        if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->StopWorldAudio();
        HumanFishingAudio::Play(this,EHumanFishingSFX::Respawn);
    }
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
    HumanFishingAudio::Play(this,EHumanFishingSFX::Hurt);
    HealingPausedUntil = GetWorld()->GetTimeSeconds() + HealingDelay;
    LastHurtAt = GetWorld()->GetTimeSeconds();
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
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->StopWorldAudio();
    HumanFishingAudio::Play(this,EHumanFishingSFX::Respawn);
    return true;
}

float UHumanFishingPlayerUI::GetHurtFlash() const
{
    return GetWorld()?FMath::Clamp(1.f-static_cast<float>(GetWorld()->GetTimeSeconds()-LastHurtAt)/.6f,0.f,1.f):0.f;
}

bool UHumanFishingPlayerUI::TryStoreCatch(FName Type, TArray<FHumanFishingCaptureNotice>* Haul)
{
    AHumanFishingBeachCrowd* Award=nullptr;
    if(Type==TEXT("Elijah"))for(TActorIterator<AHumanFishingBeachCrowd> It(GetWorld());It;++It)
    {const int32 Status=It->DoctorCaptureStatus();if(Status==1 || Status==3)return false;if(Status==2){Award=*It;break;}}
    const bool Added=TryStoreCatchWithAppearance(Type,Award?EHumanFishingCatchAppearance::Ragged:EHumanFishingCatchAppearance::Original,Haul);
    if(Added && Award)Award->MarkDoctorCaptureStored();return Added;
}

bool UHumanFishingPlayerUI::TryStoreCatchWithAppearance(FName Type,EHumanFishingCatchAppearance Appearance,TArray<FHumanFishingCaptureNotice>* Haul)
{
    UHumanFishingInventory* Inventory = GetInventory();
    const FHumanFishingCatchType* Definition = Catalog ? Catalog->Types.Find(Type) : nullptr;
    if (!Inventory || !Definition)
    {
        return false;
    }
    const bool bAlreadyCaught = Inventory->HasCaughtType(Type);
    if (!Inventory->TryAddCatchWithAppearance(Type, Definition->Size,Appearance))
    {
        UHumanFishingTutorial::Notify(this,TEXT("Full"));return false;
    }
    UHumanFishingTutorial::Notify(this,TEXT("Captured"));
    NewGuideType = bAlreadyCaught ? NAME_None : Type;
    LastStoredType=Type;LastStoredAppearance=Appearance;
    if (Haul) Haul->Add({Type, !bAlreadyCaught,Appearance});
    else if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->PlayCatch(Definition->Rarity);
    HumanFishingAchievements::Evaluate(this);
    return true;
}

void UHumanFishingPlayerUI::ShowCaptureToast(FName Type)
{
    ShowHaulToast({{Type, Type == NewGuideType,Type==LastStoredType?LastStoredAppearance:EHumanFishingCatchAppearance::Original}}, false);
}

EHumanFishingCatchAppearance UHumanFishingPlayerUI::GetToastAppearance(int32 Index) const
{return ToastCatches.IsValidIndex(Index)?ToastCatches[Index].Appearance:EHumanFishingCatchAppearance::Original;}

void UHumanFishingPlayerUI::ShowHaulToast(TArray<FHumanFishingCaptureNotice> Catches, bool bOutOfRoom, bool bCelebrate)
{
    // A net haul is one success, with the best caught rarity owning the music.
    if(bCelebrate && Catches.Num()>0)
    {
        EHumanFishingRarity Best=EHumanFishingRarity::White;
        for(const auto& C:Catches)if(const auto* P=Catalog?Catalog->Types.Find(C.Type):nullptr)
            if(static_cast<int32>(P->Rarity)>static_cast<int32>(Best))Best=P->Rarity;
        if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->PlayCatch(Best);
        if(Catches.Num()>=2)HumanFishingAchievements::Unlock(this,EHumanFishingAchievement::NetHaul);
    }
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

void UHumanFishingPlayerUI::ShowAchievement(FName Id)
{
    if(!Id.IsNone())AchievementQueue.Add(Id);
}

FName UHumanFishingPlayerUI::GetAchievementBanner()
{
    constexpr double BannerSeconds=4.;
    const double Now=FPlatformTime::Seconds();
    while(AchievementQueue.Num()>0)
    {
        if(AchievementShownAt<0.)AchievementShownAt=Now;
        if(Now-AchievementShownAt<BannerSeconds)return AchievementQueue[0];
        AchievementQueue.RemoveAt(0);AchievementShownAt=-1.;
    }
    return NAME_None;
}

void UHumanFishingPlayerUI::ShowEnding()
{
    APlayerController* Controller=GetLocalController();
    if(bEndingOpen || !Controller || !Overlay || bShopOpen || bGalleryOpen)return;
    if(bBackpackOpen)SetBackpackOpen(false);
    if(!UGameplayStatics::IsGamePaused(this) && !UGameplayStatics::SetGamePaused(this,true))return;
    bEndingOpen=true;
    if(auto* Inventory=GetInventory())Inventory->MarkEndingSeen();
    if(Abilities)Abilities->CancelSprint();
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->PlayCatch(EHumanFishingRarity::Red);
    Controller->FlushPressedKeys();
    Controller->SetShowMouseCursor(true);
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(Overlay->GetEndingPanel());
    Controller->SetInputMode(InputMode);
}

void UHumanFishingPlayerUI::CloseEnding()
{
    if(!bEndingOpen)return;
    bEndingOpen=false;
    UGameplayStatics::SetGamePaused(this,false);
    HumanFishingAudio::Play(this,EHumanFishingSFX::Close);
    if(auto* Save=GetSaveSubsystem())Save->Flush();
    if(APlayerController* Controller=GetLocalController())
    {Controller->FlushPressedKeys();Controller->SetShowMouseCursor(false);Controller->SetInputMode(FInputModeGameOnly());}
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
    if(bShopOpen!=bOpen)HumanFishingAudio::Play(this,bOpen?EHumanFishingSFX::Open:EHumanFishingSFX::Close);
    bShopOpen=bOpen;
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))
        Audio->UpdatePlayer(this,bDeepOcean || (Abilities && Abilities->IsUnderwater()),bBackpackOpen || bShopOpen);
    if(bOpen && Abilities)Abilities->CancelSprint();
}

void UHumanFishingPlayerUI::SetGalleryOpen(bool bOpen)
{
    if(bGalleryOpen==bOpen)return;
    bGalleryOpen=bOpen;HumanFishingAudio::Play(this,bOpen?EHumanFishingSFX::Open:EHumanFishingSFX::Close);
    if(bOpen && Abilities)Abilities->CancelSprint();
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->UpdatePlayer(this,bDeepOcean,bBackpackOpen||bShopOpen||bGalleryOpen);
}

void UHumanFishingPlayerUI::SetBackpackOpen(bool bOpen)
{
    APlayerController* Controller = GetLocalController();
    if ((bOpen && (bShopOpen || bGalleryOpen || bEndingOpen || IsTutorialOpen())) || !Controller || !Overlay || bBackpackOpen == bOpen || !UGameplayStatics::SetGamePaused(this, bOpen))
    {
        return;
    }

    bBackpackOpen = bOpen;
    if(!bOpen)if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->SaveVolumes();
    HumanFishingAudio::Play(this,bOpen?EHumanFishingSFX::Open:EHumanFishingSFX::Close);
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))
        Audio->UpdatePlayer(this,bDeepOcean || (Abilities && Abilities->IsUnderwater()),bBackpackOpen || bShopOpen);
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

void UHumanFishingPlayerUI::OpenAudioSettings()
{
    SetBackpackOpen(true);
    if(bBackpackOpen && Overlay)Overlay->ShowAudioPage();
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
    return Inventory ? BaseCapacity * Inventory->GetLineCapacityMultiplier() : BaseCapacity;
}

int32 UHumanFishingBlueprintLibrary::GetSeaweedBalance(const UObject* WorldContextObject)
{
    const auto* Inventory = ProgressInventory(WorldContextObject);
    return Inventory ? Inventory->GetSeaweed() : 0;
}

void UHumanFishingPlayerUI::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(this))Audio->StopWorldAudio(true);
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
        // Give the spring arm back from an orbit first, so the fishing camera saves its real settings.
        if (auto* Orbit = Pawn->FindComponentByClass<UHumanFishingOrbitCamera>())
        {
            Orbit->StopOrbit();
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
    if(bGalleryOpen)return FText::GetEmpty();
    if(!bShopOpen && !bBackpackOpen)if(const auto* Clam=AHumanFishingClam::FindNearby(Fish))return Clam->GetPrompt();
    if(!bShopOpen && !bBackpackOpen && AHumanFishingGallery::FindNearby(Fish))return NSLOCTEXT("HFGallery","Manage","E  Pearl Conservatory");
    const auto* Zone = AHumanFishingTravelZone::FindNearby(Fish);
    return Zone && !bShopOpen && !bBackpackOpen ? Zone->GetPrompt(Fish) : FText::GetEmpty();
}

int32 UHumanFishingPlayerUI::GetTravelUnlockCost() const
{
    const auto* Fish=Cast<APawn>(GetOwner());const auto* Zone=AHumanFishingTravelZone::FindNearby(Fish);
    return Zone && Zone->IsLocked(Fish)?Zone->GetUnlockCost():0;
}

bool UHumanFishingBlueprintLibrary::CanUseFishingInput(const UObject* WorldContextObject)
{
    const auto* Fish = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0);
    const auto* UI = Fish ? Fish->FindComponentByClass<UHumanFishingPlayerUI>() : nullptr;
    return UI && !UI->IsDeepOcean() && !UI->IsShopOpen() && !UI->IsBackpackOpen() && !UI->IsGalleryOpen() && !UI->IsTutorialOpen()
        && !AHumanFishingTravelZone::FindNearby(Fish);
}

bool UHumanFishingBlueprintLibrary::ReserveFishingBait(const UObject* WorldContextObject)
{
    auto* Inventory = ProgressInventory(WorldContextObject);
    if (!CanUseFishingInput(WorldContextObject)) return false;
    if (Inventory && Inventory->ReserveSelectedBait())
    {HumanFishingAudio::Play(WorldContextObject,EHumanFishingSFX::Cast);return true;}
    HumanFishingAudio::Play(WorldContextObject,EHumanFishingSFX::Denied);
    if (auto* Fish = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0))
        if (auto* UI = Fish->FindComponentByClass<UHumanFishingPlayerUI>())
            UI->ShowAlert(NSLOCTEXT("HumanFishingBait", "Empty", "Out of bait — restock at Seaweed Exchange."));
    return false;
}

void UHumanFishingBlueprintLibrary::HookFishingBait(const UObject* WorldContextObject)
{
    HumanFishingAudio::Play(WorldContextObject,EHumanFishingSFX::Hook);
    if (auto* Inventory = ProgressInventory(WorldContextObject)) Inventory->CommitHookedBait();
}

void UHumanFishingBlueprintLibrary::FinishFishingBait(const UObject* WorldContextObject, bool bRetrieveBeforeHook)
{
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(WorldContextObject))Audio->SetLoop(EHumanFishingSFX::Reel,false);
    if(bRetrieveBeforeHook)if(auto* Inventory=ProgressInventory(WorldContextObject))
        if(Inventory->HasActiveBaitUse())HumanFishingAudio::Play(WorldContextObject,EHumanFishingSFX::Retrieve);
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
