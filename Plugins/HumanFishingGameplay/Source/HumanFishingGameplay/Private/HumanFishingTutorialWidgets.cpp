#include "HumanFishingTutorial.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingInventory.h"
#include "HumanFishingOceanThreat.h"
#include "HumanFishingUIStyle.h"
#include "HumanFishingAudio.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
class STutorialMovie:public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(STutorialMovie){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingTutorial* T){Tutorial=T;}
    virtual void Tick(const FGeometry&,double,float) override{if(Tutorial.IsValid() && Tutorial->GetAtlas())Invalidate(EInvalidateWidgetReason::Paint);}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(480,270);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool) const override
    {
        auto* T=Tutorial.Get();auto* Texture=T?T->GetAtlas():nullptr;if(!Texture)return L;
        // Real UI time keeps the teaching loop moving while gameplay is paused.
        const int32 Frame=int32(T->MovieTime()*8.)%24;
        FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.SetImageSize(FVector2D(480,270));
        const FVector2f UV0((Frame%6*512.f+16.f)/3072.f,(Frame/6*272.f+1.f)/1088.f);
        Brush.SetUVRegion(FBox2f(UV0,UV0+FVector2f(480.f/3072.f,270.f/1088.f)));
        FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(),&Brush,ESlateDrawEffect::None);return L+1;
    }
private:TWeakObjectPtr<UHumanFishingTutorial> Tutorial;
};
class STutorialSurface:public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STutorialSurface){} SLATE_END_ARGS()
    virtual bool SupportsKeyboardFocus() const override{return true;}
    virtual FReply OnKeyDown(const FGeometry& G,const FKeyEvent& E) override
    {if(E.GetKey()==EKeys::Escape && Tutorial.IsValid()){Tutorial->Dismiss();return FReply::Handled();}return SCompoundWidget::OnKeyDown(G,E);}
    void Construct(const FArguments&,UHumanFishingTutorial* T)
    {
        Tutorial=T;SetVisibility(EVisibility::SelfHitTestInvisible);
        ChildSlot[SNew(SOverlay)
            +SOverlay::Slot()
            [SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(FLinearColor(0,.015f,.025f,.85f)).Padding(24)
                .Visibility_Lambda([this](){return IsModal()?EVisibility::Visible:EVisibility::Collapsed;})
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                    [SNew(SBox).WidthOverride(650)[Card(false)]]]]
            +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(10)
            [SNew(SBox).WidthOverride(228).Visibility_Lambda([this](){return Active() && !IsModal() && !(Active()->Id==TEXT("Gallery") && FSlateApplication::Get().IsDragDropping())?EVisibility::Visible:EVisibility::Collapsed;})[Card(true)]]];
    }
private:
    TWeakObjectPtr<UHumanFishingTutorial> Tutorial;
    const FHumanFishingTip* Active() const{return Tutorial.IsValid()?Tutorial->Active():nullptr;}
    bool IsModal() const{return Tutorial.IsValid() && Tutorial->IsModalOpen();}
    TSharedRef<SWidget> Card(bool Compact)
    {
        return SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(HumanFishingUI::Panel()).Padding(Compact?14:24)
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(HumanFishingUI::Font(Compact?16:25,true)).ColorAndOpacity(HumanFishingUI::Gold()).AutoWrapText(true)
                    .Text_Lambda([this](){return FText::FromString(Active()?Active()->Title:TEXT(""));})]
                +SVerticalBox::Slot().AutoHeight().Padding(0,12)
                [SNew(SBox).Visibility_Lambda([this](){return Tutorial.IsValid() && Tutorial->GetAtlas()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
                    .HeightOverride(Compact?112:270)
                    [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(STutorialMovie,Tutorial.Get())]]]
                +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,16)
                [SNew(STextBlock).Font(HumanFishingUI::Font(Compact?14:18)).ColorAndOpacity(HumanFishingUI::Cream()).AutoWrapText(true)
                    .Text_Lambda([this](){return FText::FromString(Active()?Active()->Body:TEXT(""));})]
                +SVerticalBox::Slot().AutoHeight()
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(1)[SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(10)
                        .OnClicked_Lambda([this](){if(Tutorial.IsValid()){HumanFishingAudio::Play(Tutorial->GetUI(),EHumanFishingSFX::Close);Tutorial->Dismiss();}return FReply::Handled();})
                        [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(IsModal()?TEXT("Continue"):TEXT("Got it"));})
                            .Font(HumanFishingUI::Font(Compact?14:18,true)).ColorAndOpacity(HumanFishingUI::Cream())]]
                    +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)
                    [SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(10)
                        .Visibility(Compact?EVisibility::Collapsed:EVisibility::Visible)
                        .OnClicked_Lambda([this](){if(Tutorial.IsValid()){HumanFishingAudio::Play(Tutorial->GetUI(),EHumanFishingSFX::UICancel);Tutorial->SetEnabled(false);}return FReply::Handled();})
                        [SNew(STextBlock).Text(FText::FromString(TEXT("Disable tips"))).Font(HumanFishingUI::Font(14)).ColorAndOpacity(HumanFishingUI::Muted())]]]];
    }
};
class STutorialSettings:public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STutorialSettings){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* UI)
    {
        const TWeakObjectPtr<UHumanFishingTutorial> T(UHumanFishingTutorial::Get(UI));
        auto Rows=SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,0,0,16)[SNew(STextBlock).Text(FText::FromString(TEXT("LEARN AT YOUR OWN PACE"))).Font(HumanFishingUI::Font(23,true)).ColorAndOpacity(HumanFishingUI::Gold())];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,12)[SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).ContentPadding(12)
            .Text_Lambda([T](){return FText::FromString(T.IsValid() && T->IsEnabled()?TEXT("Contextual tips: On"):TEXT("Contextual tips: Off"));})
            .OnClicked_Lambda([T](){if(T.IsValid()){HumanFishingAudio::Play(T->GetUI(),EHumanFishingSFX::Select);T->SetEnabled(!T->IsEnabled());}return FReply::Handled();})];
        Rows->AddSlot().AutoHeight().Padding(0,0,0,18)[SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).ContentPadding(12)
            .Text_Lambda([this](){return FText::FromString(Confirm?TEXT("Confirm restart tutorials"):TEXT("Restart tutorials for this save"));})
            .OnClicked_Lambda([this,T](){if(T.IsValid())HumanFishingAudio::Play(T->GetUI(),Confirm?EHumanFishingSFX::UIConfirm:EHumanFishingSFX::UIDanger);if(Confirm && T.IsValid()){T->SetEnabled(true,true);Confirm=false;}else Confirm=true;return FReply::Handled();})];
        for(const auto& Tip:UHumanFishingTutorial::Tips())
        {
            const FName Id=Tip.Id;
            Rows->AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SButton).ButtonStyle(&HumanFishingUI::CompactButton()).ContentPadding(10)
                .Text(FText::FromString(Tip.Title)).OnClicked_Lambda([T,Id](){if(T.IsValid())T->Preview(Id);return FReply::Handled();})];
        }
        ChildSlot[SNew(SBox).WidthOverride(750).HeightOverride(512)
            [SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(HumanFishingUI::Panel()).Padding(24)
                [SNew(SScrollBox)+SScrollBox::Slot()[Rows]]]];
    }
private:bool Confirm=false;
};
class SNavigationCue:public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SNavigationCue){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* UI){PlayerUI=UI;}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool) const override
    {
        auto* UI=PlayerUI.Get();if(!UI || UI->IsBackpackOpen() || UI->IsShopOpen() || UI->IsGalleryOpen() || (UHumanFishingTutorial::Get(UI) && UHumanFishingTutorial::Get(UI)->IsModalOpen()))return L;
        FVector Target;FText Label;float Left=0;bool Shark=false;
        if(auto* Threat=UI->GetWorld()->GetGameInstance()->GetSubsystem<UHumanFishingOceanThreatSubsystem>())Shark=Threat->GetArrivalCue(Target,Left);
        if(Shark)Label=FText::FromString(TEXT("SHARK"));else {auto* T=UHumanFishingTutorial::Get(UI);if(!T || !T->GetObjective(Target,Label))return L;}
        auto* PC=UGameplayStatics::GetPlayerController(UI,0);if(!PC)return L;
        FVector View;FRotator Rotation;PC->GetPlayerViewPoint(View,Rotation);const auto Local=Rotation.UnrotateVector(Target-View);
        const auto Size=G.GetLocalSize();FVector2D Dir(Local.Y,-Local.Z);if(Dir.IsNearlyZero())Dir=FVector2D(0,Local.X<0?1:-1);Dir.Normalize();
        FVector2D Screen;UGameplayStatics::GetPlayerController(UI,0)->GetViewportSize(ViewportWidth,ViewportHeight);
        FVector2D At;
        if(Local.X>0 && PC->ProjectWorldLocationToScreen(Target,Screen,true) && ViewportWidth>0 && ViewportHeight>0)
        {At=Screen/FVector2D(ViewportWidth,ViewportHeight)*Size;At.Y-=32;}
        else At=Size*.5+Dir*FMath::Min(Size.X*.42,Size.Y*.36);
        At.X=FMath::Clamp(At.X,150.,Size.X-150.);At.Y=FMath::Clamp(At.Y,90.,Size.Y-130.);
        const FLinearColor Color=Shark?FLinearColor(1,.65f,.32f):HumanFishingUI::Teal();
        const FVector2D Side(-Dir.Y,Dir.X);TArray<FVector2D> Shape={At+Dir*12,At-Dir*9+Side*9,At-Dir*9-Side*9,At+Dir*12};
        FSlateDrawElement::MakeLines(Out,L+1,G.ToPaintGeometry(),Shape,ESlateDrawEffect::None,Color,true,2.f);
        const FString Text=FString::Printf(TEXT("%s  %.0fm"),*Label.ToString(),FVector::Dist(View,Target)/100.);
        FSlateDrawElement::MakeText(Out,L+2,G.ToPaintGeometry(FVector2D(280,30),FSlateLayoutTransform(At+FVector2D(-120,20))),Text,HumanFishingUI::Font(15,true),ESlateDrawEffect::None,Color);return L+2;
    }
private:TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;mutable int32 ViewportWidth=0,ViewportHeight=0;
};
}
TSharedRef<SWidget> MakeHumanFishingTutorialSurface(UHumanFishingTutorial* T){return SNew(STutorialSurface,T);}
TSharedRef<SWidget> MakeHumanFishingTutorialSettings(UHumanFishingPlayerUI* UI){return SNew(STutorialSettings,UI);}
TSharedRef<SWidget> MakeHumanFishingNavigationCue(UHumanFishingPlayerUI* UI){return SNew(SNavigationCue,UI).Visibility(EVisibility::HitTestInvisible);}
