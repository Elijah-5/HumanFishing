#include "HumanFishingTutorial.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingGallery.h"
#include "HumanFishingTravelZone.h"
#include "HumanFishingBeachCrowd.h"
#include "HumanFishingAudio.h"
#include "HumanFishingAbilities.h"
#include "HumanFishingOceanThreat.h"
#include "HumanFishingShark.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/UnrealType.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

TSharedRef<SWidget> MakeHumanFishingTutorialSurface(UHumanFishingTutorial* Tutorial);

const TArray<FHumanFishingTip>& UHumanFishingTutorial::Tips()
{
    static const TArray<FHumanFishingTip> Data={
        {TEXT("Cast"),TEXT("FISH FROM THE SHALLOWS"),TEXT("Face the beach near the surface. Press E to aim, then LEFT CLICK when the landing ring is green. Esc cancels aiming."),TEXT("Cast"),true,70},
        {TEXT("Hook"),TEXT("BRING YOUR CATCH HOME"),TEXT("Scroll in either direction to reel. Stop scrolling to pause. X ends the cast. Before hooking, Q skips a visitor and X retrieves your bait."),TEXT(""),false,60},
        {TEXT("QTE"),TEXT("CLICK QUICKLY!"),TEXT("When the window opens, LEFT CLICK anywhere until the shown count is reached. Holding does not count. Reeling pauses automatically. Afterwards, scroll again to continue."),TEXT("QTE"),true,95},
        {TEXT("Capture"),TEXT("YOUR FIRST HUMAN!"),TEXT("Your catch is in the backpack. Follow the Deep Ocean entrance, then visit the Seaweed Exchange to sell it. Tab opens your backpack."),TEXT(""),false,50},
        {TEXT("Trade"),TEXT("TURN CATCHES INTO SEAWEED"),TEXT("Drag a human into either Sell band beside the backpack, or use Sell all. Your Field Guide discoveries stay with you."),TEXT(""),false,55},
        {TEXT("Buy"),TEXT("READY TO RESTOCK"),TEXT("Use your seaweed for bait, defense or permanent upgrades. Buy any item to finish your first trading trip."),TEXT(""),false,45},
        {TEXT("Shark"),TEXT("A SHARK HAS NOTICED YOU"),TEXT("A bite costs HP and can steal your most valuable backpack catch. Swim clear to escape. The Seaweed Exchange sells blue stun capsules and stronger violet capsules. Displayed humans stay safe."),TEXT(""),true,100},
        {TEXT("Bait"),TEXT("A NEW KIND OF BAIT"),TEXT("Press B before casting to cycle bait. Advanced bait is counted; an empty type stays selectable but cannot fire. Retrieving before a hook refunds it."),TEXT(""),false,40},
        {TEXT("Net"),TEXT("MAKE ROOM FOR TWO"),TEXT("Press B to select your Net, then cast it onto sand. Cast bait onto the mesh. Left-click within 6 seconds of the first visitor entering to close it around up to two people, then scroll to reel. The Net is reusable; heavier catches pull slower."),TEXT(""),false,45},
        {TEXT("Blue"),TEXT("BOTTLED LIGHTNING"),TEXT("Press F underwater to launch a blue Jellyshock. Aim at the shark: a hit stuns it for 3 minutes. Rocks block the shot."),TEXT(""),false,45},
        {TEXT("Violet"),TEXT("A VIOLET NOVA"),TEXT("Press G underwater to launch a Violet Jellyshock. A hit defeats one shark and delays reinforcements for 6 minutes."),TEXT(""),false,45},
        {TEXT("Fins"),TEXT("CATCH THE CURRENT"),TEXT("Hold Shift underwater for a burst of speed. Release to recharge; watch the fins meter."),TEXT(""),false,40},
        {TEXT("KeyCove"),TEXT("SCENIC COVE IS OPEN"),TEXT("Follow the western reef arch in Deep Ocean. Approach the entrance and press E to travel."),TEXT(""),false,35},
        {TEXT("KeyMoon"),TEXT("THE MOON GATE IS OPEN"),TEXT("Follow the northern moon gate in Deep Ocean. Approach it and press E. Returning is free."),TEXT(""),false,35},
        {TEXT("Gallery"),TEXT("MAKE YOUR FIRST DISPLAY"),TEXT("Drag a backpack human into an empty berth. Drag back to retrieve; drag between berths to move or swap. One person uses one berth."),TEXT("Gallery"),false,65},
        {TEXT("Full"),TEXT("YOUR BACKPACK IS FULL"),TEXT("Sell catches at the Seaweed Exchange or buy the next backpack expansion. A visitor that does not fit stays on the beach."),TEXT(""),false,65},
        {TEXT("Land"),TEXT("KEEP YOUR GILLS WET"),TEXT("Being on land drains HP, even while jumping. Return to the water; Deep Ocean restores health."),TEXT(""),false,75}
    };return Data;
}
UHumanFishingTutorial::UHumanFishingTutorial()
{PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.bTickEvenWhenPaused=true;PrimaryComponentTick.TickInterval=0.f;}
UHumanFishingTutorial* UHumanFishingTutorial::Get(const UObject* C)
{auto* W=C?C->GetWorld():nullptr;auto* P=W?UGameplayStatics::GetPlayerPawn(W,0):nullptr;return P?P->FindComponentByClass<UHumanFishingTutorial>():nullptr;}
UHumanFishingPlayerUI* UHumanFishingTutorial::GetUI() const{return GetOwner()?GetOwner()->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;}
UHumanFishingInventory* UHumanFishingTutorial::Inventory() const{auto* UI=GetUI();return UI?UI->GetInventory():nullptr;}
bool UHumanFishingTutorial::IsEnabled() const{return Inventory() && Inventory()->GetProgress().bTutorialEnabled;}
bool UHumanFishingTutorial::Allowed() const
{
    if(!IsEnabled() || UGameplayStatics::GetCurrentLevelName(this)==TEXT("L_SaveMenu"))return false;
    auto* UI=GetUI();auto* Save=UI?UI->GetSaveSubsystem():nullptr;
    if(Save && Save->IsDeveloperMode())return false;
    return !FParse::Param(FCommandLine::Get(),TEXT("HFValidation")) || FParse::Param(FCommandLine::Get(),TEXT("HFTutorialSmoke"));
}
const FHumanFishingTip* UHumanFishingTutorial::Active() const{return Tips().FindByPredicate([this](const auto& T){return T.Id==ActiveId;});}
bool UHumanFishingTutorial::IsModalOpen() const{const auto* T=Active();return T && (T->bModal || bManual);}
void UHumanFishingTutorial::Notify(const UObject* C,FName Event)
{
    auto* T=Get(C);if(!T || !T->Allowed())return;auto* I=T->Inventory();
    if(Event==TEXT("Captured")){I->MarkTutorialStep(TEXT("Captured"));T->Request(TEXT("Capture"));}
    else if(Event==TEXT("Sold")){I->MarkTutorialStep(TEXT("Sold"));T->Request(TEXT("Buy"));}
    else if(Event==TEXT("Purchased"))I->MarkTutorialStep(TEXT("Purchased"));
    else if(Event==TEXT("Deposited")){I->MarkTutorialStep(TEXT("Deposited"));I->MarkTutorialTip(TEXT("Gallery"));if(T->ActiveId==TEXT("Gallery"))T->Dismiss();}
    else T->Request(Event);
}
void UHumanFishingTutorial::Request(FName Id)
{
    if(!Allowed() || Inventory()->GetProgress().TutorialSeen.Contains(Id) || ActiveId==Id || Pending.Contains(Id))return;
    if(Tips().ContainsByPredicate([=](const auto& T){return T.Id==Id;}))Pending.Add(Id);
}
void UHumanFishingTutorial::BeginPlay()
{
    Super::BeginPlay();NextAt=FPlatformTime::Seconds()+2.;
    const auto Level=UGameplayStatics::GetCurrentLevelName(this);
    if(Allowed())
    {if(Level==TEXT("L_ScenicCove"))Inventory()->MarkTutorialStep(TEXT("VisitedCove"));if(Level==TEXT("L_MoonlitRuins"))Inventory()->MarkTutorialStep(TEXT("VisitedMoon"));}
}
bool UHumanFishingTutorial::ContextReady(const FHumanFishingTip& T) const
{
    auto* UI=GetUI();if(!UI)return false;
    if(T.Id==TEXT("Gallery"))return UI->IsGalleryOpen() && Inventory()->GetExhibitCapacity()>0 && !Inventory()->GetCatches().IsEmpty();
    if(T.Id==TEXT("Trade"))return UI->IsShopOpen() && !Inventory()->GetCatches().IsEmpty();
    if(T.Id==TEXT("Buy"))return UI->IsShopOpen() && !Inventory()->GetProgress().TutorialSteps.Contains(TEXT("Purchased"));
    if(UI->IsShopOpen() || UI->IsGalleryOpen() || UI->IsBackpackOpen())return false;
    if(T.Id==TEXT("QTE")){for(TActorIterator<AHumanFishingBeachCrowd> It(GetWorld());It;++It)if(It->GetActiveClickQTE())return true;return false;}
    bool Reeling=false;for(TActorIterator<AHumanFishingBeachCrowd> It(GetWorld());It;++It)if(It->HasActiveReel())Reeling=true;
    if(T.Id!=TEXT("Shark") && T.Id!=TEXT("Hook") && Reeling)return false;
    if(T.Id==TEXT("Hook"))return Reeling;
    if(T.Id==TEXT("Shark"))
    {for(TActorIterator<AHumanFishingShark> It(GetWorld());It;++It)if(FVector::Dist(It->GetActorLocation(),GetOwner()->GetActorLocation())<2200.f && It->GetStunTimeRemaining()<=0)return true;return false;}
    if(T.Id==TEXT("Capture") && !UI->GetToastType().IsNone())return false;
    if(T.Id==TEXT("Cast"))
    {
        for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->FindFunction(TEXT("BeginFishingAim")))
            if(const auto* P=FindFProperty<FNumericProperty>(It->GetClass(),TEXT("Phase")))
                if(P->GetSignedIntPropertyValue(P->ContainerPtrToValuePtr<void>(*It))!=0)return false;
        return !UI->IsDeepOcean();
    }
    if(T.Id==TEXT("Bait"))return !UI->IsDeepOcean();
    if(T.Id==TEXT("Net"))return !UI->IsDeepOcean() && Inventory()->HasNet();
    if(T.Id==TEXT("Blue"))return UI->IsDeepOcean() && Inventory()->GetJellyshockCount()>0;
    if(T.Id==TEXT("Violet"))return UI->IsDeepOcean() && Inventory()->GetVioletJellyshockCount()>0;
    if(T.Id==TEXT("Fins"))return UI->IsDeepOcean() && Inventory()->HasTidalFins();
    if(T.Id==TEXT("KeyCove"))return UI->IsDeepOcean() && Inventory()->HasCoveKey() && !Inventory()->GetProgress().TutorialSteps.Contains(TEXT("VisitedCove"));
    if(T.Id==TEXT("KeyMoon"))return UI->IsDeepOcean() && Inventory()->HasMoonlitRuinsKey() && !Inventory()->GetProgress().TutorialSteps.Contains(TEXT("VisitedMoon"));
    return true;
}
void UHumanFishingTutorial::Show(FName Id,bool Manual)
{
    auto* UI=GetUI();auto* PC=UI?UGameplayStatics::GetPlayerController(this,0):nullptr;if(!UI || !PC)return;
    Atlas=nullptr;ActiveId=Id;bManual=Manual;ShownAt=FPlatformTime::Seconds();Pending.Remove(Id);const auto* T=Active();if(!T)return;
    if(FCString::Strlen(T->Clip))Atlas=LoadObject<UTexture2D>(nullptr,*(FString(TEXT("/Game/HumanFishing/UI/Tutorial/T_Tutorial"))+T->Clip));
    PreviousFocus=FSlateApplication::Get().GetKeyboardFocusedWidget();
    if(!IsModalOpen()){Inventory()->MarkTutorialTip(Id);return;}
    bOwnsPause=!UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this,true);
    if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Audio->UpdatePlayer(UI,UI->IsDeepOcean() || (UI->GetAbilities() && UI->GetAbilities()->IsUnderwater()),true);
    PC->FlushPressedKeys();PC->SetShowMouseCursor(true);FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Overlay);PC->SetInputMode(Mode);
    FSlateApplication::Get().SetKeyboardFocus(Overlay,EFocusCause::SetDirectly);HumanFishingAudio::Play(UI,EHumanFishingSFX::Open);
}
void UHumanFishingTutorial::Dismiss()
{
    const bool Modal=IsModalOpen();if(!bManual && !ActiveId.IsNone() && Inventory())Inventory()->MarkTutorialTip(ActiveId);
    if(bOwnsPause){UGameplayStatics::SetGamePaused(this,false);bOwnsPause=false;}
    ActiveId=NAME_None;Atlas=nullptr;bManual=false;NextAt=FPlatformTime::Seconds()+2.;
    if(auto* UI=GetUI())if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Audio->UpdatePlayer(UI,UI->IsDeepOcean() || (UI->GetAbilities() && UI->GetAbilities()->IsUnderwater()),UI->IsBackpackOpen()||UI->IsShopOpen()||UI->IsGalleryOpen());
    if(!Modal && PreviousFocus.IsValid())if(auto* UI=GetUI();UI && (UI->IsGalleryOpen() || UI->IsShopOpen() || UI->IsBackpackOpen()))FSlateApplication::Get().SetKeyboardFocus(PreviousFocus.Pin());
    if(Modal)if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {PC->FlushPressedKeys();auto* UI=GetUI();if(UI && (UI->IsBackpackOpen() || UI->IsShopOpen() || UI->IsGalleryOpen()))
        {FInputModeUIOnly Mode;Mode.SetWidgetToFocus(PreviousFocus.Pin());PC->SetInputMode(Mode);if(PreviousFocus.IsValid())FSlateApplication::Get().SetKeyboardFocus(PreviousFocus.Pin());}
     else {PC->SetShowMouseCursor(false);PC->SetInputMode(FInputModeGameOnly());}}
}
void UHumanFishingTutorial::SetEnabled(bool Enabled,bool Reset)
{Dismiss();Pending.Reset();if(auto* I=Inventory())I->SetTutorialEnabled(Enabled,Reset);}
void UHumanFishingTutorial::Preview(FName Id){Dismiss();Show(Id,true);}
void UHumanFishingTutorial::TickComponent(float Delta,ELevelTick TickType,FActorComponentTickFunction* F)
{
    Super::TickComponent(Delta,TickType,F);auto* UI=GetUI();auto* PC=UI?UGameplayStatics::GetPlayerController(this,0):nullptr;
    if(!UI || !PC || !PC->GetLocalPlayer())return;
    if(!Overlay){Overlay=MakeHumanFishingTutorialSurface(this);OverlayPlayer=PC->GetLocalPlayer();OverlayPlayer->ViewportClient->AddViewportWidgetContent(Overlay.ToSharedRef(),200);}
    if(IsModalOpen())return;
    const double Now=FPlatformTime::Seconds();if(Now<NextScan)return;NextScan=Now+.1;
    if(!Allowed()){if(Active())Dismiss();return;}
    if(const auto* T=Active();T && (!ContextReady(*T) || (T->Id!=TEXT("Gallery") && Now-ShownAt>7.)))Dismiss();
    if(!UGameplayStatics::IsGamePaused(this) && !UI->IsDeepOcean())
    {
        const FVector P=GetOwner()->GetActorLocation();
        if(P.X>-950 && P.X<80 && P.Z>-400)Request(TEXT("Cast"));
    }
    if(UI->IsDeepOcean() && !UGameplayStatics::IsGamePaused(this) && !Inventory()->GetProgress().TutorialSeen.Contains(TEXT("Shark")))
    {
        int32 Width=0,Height=0;PC->GetViewportSize(Width,Height);
        for(TActorIterator<AHumanFishingShark> It(GetWorld());It;++It)
        {FVector2D Screen;const bool Visible=PC->ProjectWorldLocationToScreen(It->GetActorLocation(),Screen,true) && Screen.X>=0 && Screen.Y>=0 && Screen.X<Width && Screen.Y<Height && PC->LineOfSightTo(*It);
         if(It->GetStunTimeRemaining()<=0 && (It->GetState()==EHumanFishingSharkState::Chase || (Visible && FVector::Dist(It->GetActorLocation(),GetOwner()->GetActorLocation())<2000.f))){Request(TEXT("Shark"));break;}}
    }
    if(UI->IsShopOpen() && !Inventory()->GetCatches().IsEmpty())Request(TEXT("Trade"));
    if(UI->IsShopOpen() && Inventory()->GetProgress().TutorialSteps.Contains(TEXT("Sold")) && !Inventory()->GetProgress().TutorialSteps.Contains(TEXT("Purchased")))Request(TEXT("Buy"));
    if(UI->IsGalleryOpen() && Inventory()->GetExhibitCapacity()>0 && !Inventory()->GetProgress().TutorialSteps.Contains(TEXT("Deposited")))Request(TEXT("Gallery"));
    // Purchase hints survive leaving the shop or travelling before their turn.
    if(UI->IsDeepOcean())
    {if(Inventory()->GetJellyshockCount()>0)Request(TEXT("Blue"));if(Inventory()->GetVioletJellyshockCount()>0)Request(TEXT("Violet"));if(Inventory()->HasTidalFins())Request(TEXT("Fins"));
     if(Inventory()->HasCoveKey())Request(TEXT("KeyCove"));if(Inventory()->HasMoonlitRuinsKey())Request(TEXT("KeyMoon"));}
    else {if(Inventory()->GetBaitCount(EHumanFishingBait::Flash)>0 || Inventory()->HasHundredDollarBill())Request(TEXT("Bait"));if(Inventory()->HasNet())Request(TEXT("Net"));}
    if(Now<NextAt)return;
    const FHumanFishingTip* Best=nullptr;
    for(auto Id:Pending)if(const auto* T=Tips().FindByPredicate([=](const auto& Tip){return Tip.Id==Id;});T && ContextReady(*T) && (!Best || T->Priority>Best->Priority))Best=T;
    if(Best && (!Active() || Best->Priority>Active()->Priority))Show(Best->Id);
}
bool UHumanFishingTutorial::GetObjective(FVector& Position,FText& Text) const
{
    if(!Allowed() || IsModalOpen() || !Inventory())return false;
    const auto& Steps=Inventory()->GetProgress().TutorialSteps;const auto* UI=GetUI();
    FName Destination;
    if(Steps.Contains(TEXT("Captured")) && !Steps.Contains(TEXT("Sold")))
    {
        if(UI->IsDeepOcean())
        {if(Inventory()->GetCatches().IsEmpty())Destination=UHumanFishingSaveSubsystem::ShoreLevel;
         else {Position=FVector(600,0,-950);Text=FText::FromString(TEXT("Seaweed Exchange | E to trade"));return !UI->IsShopOpen();}}
        else Destination=UHumanFishingSaveSubsystem::OceanLevel;
    }
    else if(Steps.Contains(TEXT("Sold")) && !Steps.Contains(TEXT("Purchased")) && UI->IsDeepOcean())
    {Position=FVector(600,0,-950);Text=FText::FromString(TEXT("Buy bait or an upgrade"));return !UI->IsShopOpen();}
    else if(Inventory()->GetExhibitCapacity()>0 && !Steps.Contains(TEXT("Deposited")) && UI->IsDeepOcean())
    {for(TActorIterator<AHumanFishingGallery> It(GetWorld());It;++It){Position=It->ConsoleLocation();Text=FText::FromString(TEXT("Pearl Conservatory | Make a display"));return !UI->IsGalleryOpen();}}
    else if(Inventory()->HasCoveKey() && !Steps.Contains(TEXT("VisitedCove")))Destination=UI->IsDeepOcean()?UHumanFishingSaveSubsystem::CoveLevel:UHumanFishingSaveSubsystem::OceanLevel;
    else if(Inventory()->HasMoonlitRuinsKey() && !Steps.Contains(TEXT("VisitedMoon")))Destination=UI->IsDeepOcean()?UHumanFishingSaveSubsystem::MoonlitRuinsLevel:UHumanFishingSaveSubsystem::OceanLevel;
    if(Destination.IsNone())return false;
    for(TActorIterator<AHumanFishingTravelZone> It(GetWorld());It;++It)if(It->DestinationMap.GetAssetName()==Destination.ToString())
    {Position=It->GetActorLocation();Text=FText::FromString(Destination==UHumanFishingSaveSubsystem::OceanLevel?TEXT("Return to Deep Ocean"):Destination==UHumanFishingSaveSubsystem::ShoreLevel?TEXT("Catch another human"):TEXT("Your unlocked beach | E to enter"));return true;}
    return false;
}
void UHumanFishingTutorial::EndPlay(const EEndPlayReason::Type R)
{if(bOwnsPause)UGameplayStatics::SetGamePaused(this,false);if(Overlay.IsValid() && OverlayPlayer.IsValid() && OverlayPlayer->ViewportClient)OverlayPlayer->ViewportClient->RemoveViewportWidgetContent(Overlay.ToSharedRef());Overlay.Reset();Super::EndPlay(R);}
