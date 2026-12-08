#include "HumanFishingGallery.h"
#include "HumanFishingEnding.h"
#include "HumanFishingCatchDrag.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingAudio.h"
#include "HumanFishingHUD.h"
#include "HumanFishingUIStyle.h"
#include "HumanFishingUIArt.h"
#include "HumanFishingUIAction.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Rendering/DrawElements.h"

namespace
{
class SGalleryBerth:public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SGalleryBerth){} SLATE_DEFAULT_SLOT(FArguments,Content)
        SLATE_ARGUMENT(TFunction<void()>,Select)
        SLATE_ARGUMENT(TFunction<bool(const FCatchDrag&)>,CanDrop)
        SLATE_ARGUMENT(TFunction<FReply(const TSharedPtr<FCatchDrag>&)>,Drop)
    SLATE_END_ARGS()
    void Construct(const FArguments& A,UHumanFishingPlayerUI* InUI,int32 InSlot)
    {UI=InUI;Slot=InSlot;Select=A._Select;CanDrop=A._CanDrop;Drop=A._Drop;ChildSlot[A._Content.Widget];}
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();if(Select)Select();return FReply::Handled().DetectDrag(SharedThis(this),EKeys::LeftMouseButton);}
    virtual FReply OnDragDetected(const FGeometry& G,const FPointerEvent&) override
    {if(UI.IsValid())for(const auto& E:UI->GetInventory()->GetExhibits())if(E.Slot==Slot)return FReply::Handled().BeginDragDrop(FCatchDrag::New(E.Catch.Id,FVector2D::ZeroVector,G,UI.Get(),Slot));return FReply::Handled();}
    virtual FReply OnDragOver(const FGeometry&,const FDragDropEvent& E) override
    {auto D=E.GetOperationAs<FCatchDrag>();if(!D || !D->bGallery || D->PlayerUI!=UI)return FReply::Unhandled();Hover=CanDrop&&CanDrop(*D)?1:-1;return FReply::Handled();}
    virtual void OnDragLeave(const FDragDropEvent&) override{Hover=0;}
    virtual FReply OnDrop(const FGeometry&,const FDragDropEvent& E) override
    {Hover=0;auto D=E.GetOperationAs<FCatchDrag>();return D && D->bGallery && D->PlayerUI==UI && !D->bSettled && Drop?Drop(D):FReply::Unhandled();}
    virtual int32 OnPaint(const FPaintArgs& A,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& S,bool Enabled) const override
    {L=SCompoundWidget::OnPaint(A,G,C,Out,L,S,Enabled);if(Hover && FSlateApplication::Get().IsDragDropping())
     {FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(),HumanFishingUI::White(),ESlateDrawEffect::None,Hover>0?FLinearColor(.2f,.9f,.65f,.24f):FLinearColor(1,.2f,.15f,.28f));}return L+1;}
private:
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;int32 Slot=0,Hover=0;
    TFunction<void()> Select;TFunction<bool(const FCatchDrag&)> CanDrop;TFunction<FReply(const TSharedPtr<FCatchDrag>&)> Drop;
};

class SGalleryMenu:public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SGalleryMenu){} SLATE_END_ARGS()
    virtual bool SupportsKeyboardFocus() const override{return true;}
    virtual FReply OnKeyDown(const FGeometry& G,const FKeyEvent& E) override
    {if(E.GetKey()==EKeys::Escape && FSlateApplication::Get().IsDragDropping()){FSlateApplication::Get().CancelDragDrop();return FReply::Handled();}if(E.GetKey()==EKeys::Escape || E.GetKey()==EKeys::E || E.GetKey()==EKeys::Tab){if(Owner.IsValid())Owner->CloseGallery();return FReply::Handled();}return SCompoundWidget::OnKeyDown(G,E);}
    void Construct(const FArguments&,UHumanFishingGalleryMenu* InOwner)
    {
        Owner=InOwner;
        if(auto* UI=PlayerUI())if(auto* Catalog=UI->GetCatalog())for(const auto& Pair:Catalog->Types)
        {auto& Brush=Portraits.Add(Pair.Key);Brush.SetResourceObject(Pair.Value.Portrait.Get());if(Pair.Value.Portrait)Brush.SetImageSize(FVector2D(Pair.Value.Portrait->GetSizeX(),Pair.Value.Portrait->GetSizeY()));
         if(auto* P=Pair.Value.PhaseTwoPortrait.Get()){auto& Second=Portraits.Add(FName(Pair.Key.ToString()+TEXT("_Ragged")));Second.SetResourceObject(P);Second.SetImageSize(FVector2D(P->GetSizeX(),P->GetSizeY()));}}
        auto Slots=SNew(SUniformGridPanel).SlotPadding(FMargin(5));
        for(int32 Slot=0;Slot<12;++Slot)Slots->AddSlot(Slot%4,Slot/4)[Berth(Slot)];
        ChildSlot[SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(FLinearColor(0,.012f,.02f,.86f)).Padding(24)
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [SNew(SBox).WidthOverride(1160).HeightOverride(720)
                    [SNew(SBorder).BorderImage(HumanFishingUI::Art(EHumanFishingUIArt::ShopPanel)).Padding(26)
                        [SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)
                            [SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().FillWidth(1)[Label(TEXT("PEARL CONSERVATORY"),26,true)]
                                +SHorizontalBox::Slot().AutoWidth()[HumanFishingUI::Currency(TAttribute<FText>::CreateLambda([this](){return FText::AsNumber(Inventory()?Inventory()->GetSeaweed():0);}),24)]]
                            +SVerticalBox::Slot().FillHeight(1)
                            [SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().AutoWidth().Padding(0,0,22,0)
                                [SNew(SBox).WidthOverride(390)
                                    [SNew(SVerticalBox)
                                        +SVerticalBox::Slot().AutoHeight()[Label(TEXT("BACKPACK"),17,true)]
                                        +SVerticalBox::Slot().FillHeight(1).Padding(0,10)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                                            [MakeHumanFishingBackpack(PlayerUI(),[this](int32 Id){SelectedCatch=Id;Message=FText::GetEmpty();})]]
                                        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(HumanFishingUI::Font(16)).ColorAndOpacity(HumanFishingUI::Text())
                                            .Text_Lambda([this](){auto* I=Inventory();const auto* C=I?I->FindCatch(SelectedCatch):nullptr;const auto* P=C&&PlayerUI()?PlayerUI()->GetCatalog()->Types.Find(C->Type):nullptr;return P?P->DisplayName:FText::FromString(TEXT("Select a catch to display"));})]
                                        +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
                                        [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(12).IsEnabled_Lambda([this](){return CanDeposit();})
                                            .OnClicked_Lambda([this](){return Action([this](){return Inventory()->DepositExhibit(SelectedCatch,SelectedSlot);},TEXT("Placed in your conservatory."));})[Label(TEXT("Place in selected berth →"),18,true)]]]]
                                +SHorizontalBox::Slot().FillWidth(1)
                                [SNew(SVerticalBox)
                                    +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(HumanFishingUI::Font(17,true)).ColorAndOpacity(HumanFishingUI::Cream())
                                        .Text_Lambda([this](){return FText::FromString(FString::Printf(TEXT("DISPLAYS   %d / %d"),Inventory()?Inventory()->GetExhibits().Num():0,Inventory()?Inventory()->GetExhibitCapacity():0));})]
                                    +SVerticalBox::Slot().FillHeight(1).Padding(0,8)[Slots]
                                    +SVerticalBox::Slot().AutoHeight().Padding(0,8)
                                    [SNew(SHorizontalBox)
                                        +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
                                        [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(10).IsEnabled_Lambda([this](){return SelectedEntry()!=nullptr;})
                                            .OnClicked_Lambda([this](){return Action([this](){return Inventory()->WithdrawExhibit(SelectedSlot);},TEXT("Returned to backpack."));})[Label(TEXT("Retrieve"),17,true)]]
                                        +SHorizontalBox::Slot().FillWidth(1)
                                        [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(10).IsEnabled_Lambda([this](){return SelectedEntry()!=nullptr;})
                                            .OnClicked_Lambda([this](){MovingFrom=SelectedSlot;Message=FText::FromString(TEXT("Choose a destination berth."));HumanFishingAudio::Play(PlayerUI(),EHumanFishingSFX::Select);return FReply::Handled();})[Label(TEXT("Move / swap"),17,true)]]]]]
                            +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
                            [SNew(STextBlock).Font(HumanFishingUI::Font(15)).ColorAndOpacity(HumanFishingUI::Gold()).Text_Lambda([this](){return Message;})]
                            +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)
                            [SNew(SHorizontalBox)
                                +SHorizontalBox::Slot().FillWidth(1)
                                [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(12)
                                    .IsEnabled_Lambda([this](){auto* I=Inventory();return I && !I->IsExhibitMaxed() && I->GetSeaweed()>=I->GetExhibitUpgradeCost();})
                                    .OnClicked_Lambda([this](){return Action([this](){return Inventory()->BuyExhibitSlot();},TEXT("New display berth ready."),EHumanFishingSFX::UIUpgrade);})
                                    [SNew(SHorizontalBox)
                                        +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Font(HumanFishingUI::Font(18,true)).ColorAndOpacity(HumanFishingUI::Cream())
                                            .Text_Lambda([this](){auto* I=Inventory();return FText::FromString(I&&I->IsExhibitMaxed()?TEXT("Max 12 berths"):FString::Printf(TEXT("Add berth %d"),I?I->GetExhibitCapacity()+1:1));})]
                                        +SHorizontalBox::Slot().AutoWidth()[HumanFishingUI::Currency(TAttribute<FText>::CreateLambda([this](){return FText::AsNumber(Inventory()?Inventory()->GetExhibitUpgradeCost():0);}),19)]]]
                                +SHorizontalBox::Slot().AutoWidth().Padding(20,0,0,0)
                                [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(12).OnClicked_Lambda([this](){if(Owner.IsValid())Owner->CloseGallery();return FReply::Handled();})[Label(TEXT("Close (Esc)"),17,true)]]]
                        ]]]]];
    }
private:
    TWeakObjectPtr<UHumanFishingGalleryMenu> Owner;
    TMap<FName,FSlateBrush> Portraits;
    int32 SelectedCatch=INDEX_NONE,SelectedSlot=0,MovingFrom=INDEX_NONE;
    FText Message;
    mutable TArray<FHumanFishingExhibit> Snapshot;
    UHumanFishingPlayerUI* PlayerUI() const{return Owner.IsValid()?Owner->GetPlayerUI():nullptr;}
    UHumanFishingInventory* Inventory() const{auto* UI=PlayerUI();return UI?UI->GetInventory():nullptr;}
    TSharedRef<SWidget> Label(const TCHAR* S,int32 Size,bool Bold=false) const
    {return SNew(STextBlock).Text(FText::FromString(S)).Font(HumanFishingUI::Font(Size,Bold)).ColorAndOpacity(HumanFishingUI::Text());}
    const FHumanFishingExhibit* Entry(int32 Slot) const
    {Snapshot=Inventory()?Inventory()->GetExhibits():TArray<FHumanFishingExhibit>();return Snapshot.FindByPredicate([=](const auto& E){return E.Slot==Slot;});}
    const FHumanFishingExhibit* SelectedEntry() const{return Entry(SelectedSlot);}
    bool CanDeposit() const{auto* I=Inventory();return I && I->FindCatch(SelectedCatch) && SelectedSlot<I->GetExhibitCapacity() && !SelectedEntry();}
    FReply Action(TFunctionRef<bool()> Work,const TCHAR* Success,EHumanFishingSFX Cue=EHumanFishingSFX::Select)
    {
        const bool Done=Work();HumanFishingAudio::Play(PlayerUI(),Done?Cue:EHumanFishingSFX::Denied);
        Message=FText::FromString(Done?Success:TEXT("Not enough backpack space, or this berth is unavailable."));
        if(Done && Owner.IsValid() && Owner->Gallery)Owner->Gallery->RefreshDisplays();
        if(Done)HumanFishingEnding::CheckGallery(Owner.Get());
        return FReply::Handled();
    }
    TSharedRef<SWidget> Berth(int32 Slot)
    {
        auto Image=SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [SNew(SImage).Image_Lambda([this,Slot](){const auto* E=Entry(Slot);if(!E)return static_cast<const FSlateBrush*>(nullptr);const auto* P=Portraits.Find(E->Catch.Appearance==EHumanFishingCatchAppearance::Ragged?FName(E->Catch.Type.ToString()+TEXT("_Ragged")):E->Catch.Type);return P?P:Portraits.Find(E->Catch.Type);})];
        return SNew(SGalleryBerth,PlayerUI(),Slot)
            .Select([this,Slot](){
                if(!Inventory() || Slot>=Inventory()->GetExhibitCapacity()){HumanFishingAudio::Play(PlayerUI(),EHumanFishingSFX::Denied);return;}
                if(MovingFrom!=INDEX_NONE){const int32 From=MovingFrom;MovingFrom=INDEX_NONE;SelectedSlot=Slot;Action([this,From,Slot](){return Inventory()->MoveExhibit(From,Slot);},TEXT("Display arrangement updated."));return;}
                SelectedSlot=Slot;Message=FText::GetEmpty();HumanFishingAudio::Play(PlayerUI(),EHumanFishingSFX::Select);})
            .CanDrop([this,Slot](const FCatchDrag& D){return Inventory() && D.GetCatch().IsSet() && Slot<Inventory()->GetExhibitCapacity() && (D.SourceSlot!=INDEX_NONE || !Entry(Slot));})
            .Drop([this,Slot](const TSharedPtr<FCatchDrag>& D){
                D->bSettled=true;if(!D->GetCatch().IsSet()){HumanFishingAudio::Play(PlayerUI(),EHumanFishingSFX::Denied);return FReply::Handled();}if(D->SourceSlot==Slot)return FReply::Handled();SelectedSlot=Slot;
                return Action([this,Slot,D](){return D->SourceSlot==INDEX_NONE?Inventory()->DepositExhibit(D->Id,Slot):Inventory()->MoveExhibit(D->SourceSlot,Slot);},TEXT("Display arrangement updated."));})
            [SNew(SBorder).BorderImage(HumanFishingUI::White()).Padding(5)
                .BorderBackgroundColor_Lambda([this,Slot](){return SelectedSlot==Slot?FLinearColor(.12f,.37f,.39f):HumanFishingUI::Panel();})
                [SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight()[Label(*FString::Printf(TEXT("%02d"),Slot+1),13,true)]
                    +SVerticalBox::Slot().FillHeight(1)[SNew(SBox).WidthOverride(122).HeightOverride(100)[Image]]
                    +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(HumanFishingUI::Font(12)).ColorAndOpacity(HumanFishingUI::Text()).Justification(ETextJustify::Center)
                        .Text_Lambda([this,Slot](){const auto* E=Entry(Slot);if(E && PlayerUI())if(const auto* P=PlayerUI()->GetCatalog()->Types.Find(E->Catch.Type))return P->DisplayName;
                            return FText::FromString(Inventory() && Slot<Inventory()->GetExhibitCapacity()?TEXT("Empty"):TEXT("—"));})]]];
    }
};
}

UHumanFishingPlayerUI* UHumanFishingGalleryMenu::GetPlayerUI() const
{auto* Pawn=GetOwningPlayerPawn();return Pawn?Pawn->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;}
TSharedRef<SWidget> UHumanFishingGalleryMenu::RebuildWidget(){Content=SNew(SGalleryMenu,this);return Content.ToSharedRef();}
void UHumanFishingGalleryMenu::NativeConstruct()
{
    Super::NativeConstruct();if(auto* UI=GetPlayerUI())UI->SetGalleryOpen(true);
    bOwnsPause=!UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this,true);
    if(auto* PC=GetOwningPlayer()){PC->FlushPressedKeys();PC->SetShowMouseCursor(true);FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Content);PC->SetInputMode(Mode);}
    FSlateApplication::Get().SetKeyboardFocus(Content,EFocusCause::SetDirectly);
}
void UHumanFishingGalleryMenu::RestoreGame()
{
    if(bOwnsPause){UGameplayStatics::SetGamePaused(this,false);bOwnsPause=false;}
    if(auto* UI=GetPlayerUI()){UI->SetGalleryOpen(false);if(auto* Save=UI->GetSaveSubsystem())Save->Flush();}
    if(auto* PC=GetOwningPlayer()){PC->FlushPressedKeys();PC->SetShowMouseCursor(false);PC->SetInputMode(FInputModeGameOnly());}
}
void UHumanFishingGalleryMenu::CloseGallery(){if(IsInViewport()){RestoreGame();FSlateApplication::Get().CancelDragDrop();RemoveFromParent();}}
void UHumanFishingGalleryMenu::NativeDestruct(){RestoreGame();Super::NativeDestruct();}
