#include "HumanFishingHUD.h"
#include "HumanFishingLifeguard.h"
#include "HumanFishingPlayerUI.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
const FLinearColor Brass(.86f, .70f, .43f, .92f);
const FLinearColor Alarm(.96f, .20f, .14f, .96f);
const FLinearColor Navy(.06f, .15f, .20f, 1.f);

/** A whistle badge over each lifeguard captain, an alarm mark while he is alerted, and an edge pointer when off screen. */
class SLifeguardMarker : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLifeguardMarker){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI){UI=InUI;}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1);}
    virtual void Tick(const FGeometry& G,double Time,float Delta) override{SLeafWidget::Tick(G,Time,Delta);Invalidate(EInvalidateWidgetReason::Paint);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* PlayerUI=UI.Get();
        if(!PlayerUI || PlayerUI->IsDeepOcean() || PlayerUI->IsBackpackOpen() || PlayerUI->IsShopOpen())return Layer;
        const auto* Fish=Cast<APawn>(PlayerUI->GetOwner());
        const auto* PC=Fish?Cast<APlayerController>(Fish->GetController()):nullptr;
        if(!PC || !PC->PlayerCameraManager)return Layer;
        const FVector2D Size=G.GetLocalSize();FVector2D Viewport(0);
        if(GEngine && GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(Viewport);
        if(Viewport.X<=0 || Viewport.Y<=0)return Layer;
        const double Pulse=.75+.25*FMath::Sin(FPlatformTime::Seconds()*9.);
        constexpr double Margin=60.;
        for(TActorIterator<AHumanFishingLifeguard> It(PlayerUI->GetWorld());It;++It)
        {
            const ACharacter* Guard=It->GetGuard();
            if(!Guard)continue;
            const auto State=It->GetState();
            const bool bAlert=State==EHumanFishingLifeguardState::Alert;
            FLinearColor Tint=bAlert?Alarm:Brass;
            if(bAlert)Tint.A*=Pulse;
            const FString Caption=bAlert?TEXT("!"):FString();
            const FVector Head=Guard->GetActorLocation()+FVector(0,0,Guard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+45.);
            FVector2D Pixel;
            const bool bProjected=PC->ProjectWorldLocationToScreen(Head,Pixel,true);
            const FVector2D Point=Pixel/Viewport*Size;
            if(bProjected && Point.X>Margin && Point.X<Size.X-Margin && Point.Y>Margin && Point.Y<Size.Y-Margin)
            {
                Badge(Out,Layer,G,Point,Tint);
                if(!Caption.IsEmpty())Label(Out,Layer+2,G,Point-FVector2D(0,30),Caption,22,Tint);
                continue;
            }
            if(!bAlert)continue;
            const FVector Local=PC->PlayerCameraManager->GetCameraRotation().UnrotateVector(Head-PC->PlayerCameraManager->GetCameraLocation());
            FVector2D Direction(Local.Y,-Local.Z);
            if(Direction.IsNearlyZero())Direction=FVector2D(0,1);
            Direction.Normalize();
            const FVector2D Half=Size*.5-FVector2D(Margin);
            const double Reach=FMath::Min(Half.X/FMath::Max(FMath::Abs(Direction.X),1e-3),Half.Y/FMath::Max(FMath::Abs(Direction.Y),1e-3));
            const FVector2D Tip=Size*.5+Direction*Reach,Side(-Direction.Y,Direction.X),Back=Tip-Direction*24.;
            FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),{Back+Side*14.,Tip,Back-Side*14.,Back+Side*14.},ESlateDrawEffect::None,Tint,true,4.f);
            Badge(Out,Layer,G,Back-Direction*26.,Tint);
            Label(Out,Layer+2,G,Back-Direction*58.,Caption,20,Tint);
        }
        return Layer+3;
    }
private:
    static void Badge(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,FVector2D Center,const FLinearColor& Tint)
    {
        static const FSlateRoundedBoxBrush Round(FLinearColor::White,9.f);
        constexpr double Extent=30.;
        FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2D(Extent),FSlateLayoutTransform(Center-FVector2D(Extent*.5))),&Round,ESlateDrawEffect::None,Tint);
        // Pea whistle: a round chamber with a mouthpiece running up to the right.
        TArray<FVector2D> Chamber;
        const FVector2D Hub=Center+FVector2D(-3,3);
        for(int32 Step=0;Step<=14;++Step)
        {const double A=2.*PI*Step/14.;Chamber.Add(Hub+FVector2D(FMath::Cos(A),FMath::Sin(A))*6.5);}
        FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),Chamber,ESlateDrawEffect::None,Navy,true,2.5f);
        FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),{Hub+FVector2D(3,-5),Center+FVector2D(10,-9)},ESlateDrawEffect::None,Navy,true,4.f);
    }
    static void Label(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,FVector2D Center,const FString& Text,int32 Size,const FLinearColor& Tint)
    {
        if(Text.IsEmpty())return;
        FSlateFontInfo Font=FCoreStyle::GetDefaultFontStyle("Bold",Size);
        Font.OutlineSettings.OutlineSize=2;Font.OutlineSettings.OutlineColor=FLinearColor(0,0,0,.85f);
        const FVector2D Measured=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font);
        FLinearColor Color=Tint;Color.A=1.f;
        FSlateDrawElement::MakeText(Out,Layer,G.ToPaintGeometry(Measured,FSlateLayoutTransform(Center-Measured*.5)),Text,Font,ESlateDrawEffect::None,Color);
    }
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;
};
}

TSharedRef<SWidget> MakeHumanFishingLifeguardMarker(UHumanFishingPlayerUI* UI)
{return SNew(SLifeguardMarker,UI).Visibility(EVisibility::HitTestInvisible);}
