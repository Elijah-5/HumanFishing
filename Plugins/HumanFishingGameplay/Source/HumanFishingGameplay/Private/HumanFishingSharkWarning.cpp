#include "HumanFishingHUD.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingShark.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElementPayloads.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace
{
/** Screen-edge pointers to chasing sharks that are off screen, a proximity vignette, and a short flash when bitten. */
class SSharkWarning : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SSharkWarning){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI){UI=InUI;}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1);}
    virtual void Tick(const FGeometry& G,double Time,float Delta) override{SLeafWidget::Tick(G,Time,Delta);Invalidate(EInvalidateWidgetReason::Paint);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* PlayerUI=UI.Get();
        if(!PlayerUI || !PlayerUI->IsDeepOcean() || PlayerUI->IsBackpackOpen() || PlayerUI->IsShopOpen() || PlayerUI->IsGalleryOpen())return Layer;
        const auto* Fish=Cast<APawn>(PlayerUI->GetOwner());
        const auto* PC=Fish?Cast<APlayerController>(Fish->GetController()):nullptr;
        if(!PC || !PC->PlayerCameraManager)return Layer;
        const FVector2D Size=G.GetLocalSize();FVector2D Viewport(0);
        if(GEngine && GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(Viewport);
        const FVector CameraLocation=PC->PlayerCameraManager->GetCameraLocation();const FRotator CameraRotation=PC->PlayerCameraManager->GetCameraRotation();
        constexpr double Margin=56.,WarnRange=1800.;
        double Nearest=TNumericLimits<double>::Max();
        for(TActorIterator<AHumanFishingShark> It(PlayerUI->GetWorld());It;++It)
        {
            if(It->GetState()!=EHumanFishingSharkState::Chase)continue;
            const FVector At=It->GetActorLocation();Nearest=FMath::Min(Nearest,FVector::Dist(At,Fish->GetActorLocation()));
            FVector2D Pixel;
            if(Viewport.X>0 && Viewport.Y>0 && PC->ProjectWorldLocationToScreen(At,Pixel,true))
            {
                const FVector2D Point=Pixel/Viewport*Size;
                if(Point.X>Margin && Point.X<Size.X-Margin && Point.Y>Margin && Point.Y<Size.Y-Margin)continue;
            }
            const FVector Local=CameraRotation.UnrotateVector(At-CameraLocation);
            FVector2D Direction(Local.Y,-Local.Z);
            if(Direction.IsNearlyZero())Direction=FVector2D(0,1);
            Direction.Normalize();
            const FVector2D Half=Size*.5-FVector2D(Margin);
            const double Reach=FMath::Min(Half.X/FMath::Max(FMath::Abs(Direction.X),1e-3),Half.Y/FMath::Max(FMath::Abs(Direction.Y),1e-3));
            const FVector2D Tip=Size*.5+Direction*Reach,Side(-Direction.Y,Direction.X);
            const FVector2D Back=Tip-Direction*26.;
            const FLinearColor Arrow(1.f,.28f,.18f,.95f);
            FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),{Back+Side*15.,Tip,Back-Side*15.,Back+Side*15.},ESlateDrawEffect::None,Arrow,true,4.f);
        }
        const double Pulse=.8+.2*FMath::Sin(FPlatformTime::Seconds()*6.);
        const float Chase=Nearest<TNumericLimits<double>::Max()?static_cast<float>((.25+.45*(1.-FMath::Clamp(Nearest/WarnRange,0.,1.)))*Pulse):0.f;
        const float Strength=FMath::Clamp(FMath::Max(Chase,PlayerUI->GetHurtFlash()*.8f),0.f,.85f);
        if(Strength<=.01f)return Layer+1;
        const FLinearColor Edge(.85f,.04f,.02f,Strength),Clear(.85f,.04f,.02f,0.f);
        const double Band=FMath::Min(Size.X,Size.Y)*.18;
        auto Gradient=[&](FVector2D At,FVector2D Extent,EOrientation Orientation,bool bEdgeFirst)
        {
            FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(Extent,FSlateLayoutTransform(At)),
                {FSlateGradientStop(FVector2D(0.),bEdgeFirst?Edge:Clear),FSlateGradientStop(FVector2D(Band),bEdgeFirst?Clear:Edge)},Orientation);
        };
        Gradient(FVector2D(0.),FVector2D(Band,Size.Y),Orient_Vertical,true);
        Gradient(FVector2D(Size.X-Band,0.),FVector2D(Band,Size.Y),Orient_Vertical,false);
        Gradient(FVector2D(0.),FVector2D(Size.X,Band),Orient_Horizontal,true);
        Gradient(FVector2D(0.,Size.Y-Band),FVector2D(Size.X,Band),Orient_Horizontal,false);
        return Layer+1;
    }
private:
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;
};
}

TSharedRef<SWidget> MakeHumanFishingSharkWarning(UHumanFishingPlayerUI* UI)
{return SNew(SSharkWarning,UI).Visibility(EVisibility::HitTestInvisible);}
