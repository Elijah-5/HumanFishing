#include "HumanFishingHUD.h"
#include "HumanFishingTutorial.h"
#include "HumanFishingCatchDrag.h"
#include "HumanFishingGallery.h"
#include "HumanFishingBeachCrowd.h"
#include "EngineUtils.h"
#include "HumanFishingAudio.h"
#include "HumanFishingUIAction.h"
#include "HumanFishingUIStyle.h"
#include "HumanFishingUIArt.h"

#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "HumanFishingGuide.h"
#include "HumanFishingInventory.h"
#include "HumanFishingAbilities.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingSave.h"
#include "Input/DragAndDrop.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "HumanFishingHUD"

namespace
{
const FHumanFishingClickQTE* ActiveReelQTE(const UHumanFishingPlayerUI* UI)
{
    if(!UI || UI->IsBackpackOpen() || UI->IsShopOpen())return nullptr;
    for(TActorIterator<AHumanFishingBeachCrowd> It(UI->GetWorld());It;++It)
        if(const auto* Q=It->GetActiveClickQTE())return Q;
    return nullptr;
}
FName PortraitKey(FName Type,EHumanFishingCatchAppearance Appearance)
{return Appearance==EHumanFishingCatchAppearance::Ragged?FName(Type.ToString()+TEXT("_Ragged")):Type;}
FLinearColor ReelQTEColor(const UHumanFishingPlayerUI* UI)
{
    const auto* Q=ActiveReelQTE(UI);
    if(Q && Q->Phase==EHumanFishingQTEPhase::Feedback)return Q->bSucceeded?FLinearColor(.25f,.95f,.66f):FLinearColor(1.f,.52f,.30f);
    return Q && Q->Phase==EHumanFishingQTEPhase::Prepare?FLinearColor(1.f,.78f,.35f):FLinearColor(.35f,.95f,1.f);
}
}
namespace
{
constexpr float CellSize = 92.f;
const FLinearColor Ink = HumanFishingUI::Ink();
const FLinearColor Teal = HumanFishingUI::Teal();
const FLinearColor Gold = HumanFishingUI::Gold();

const FSlateBrush* WhiteBrush()
{
    return FCoreStyle::Get().GetBrush("WhiteBrush");
}

const FHumanFishingCatchType* Lookup(const UHumanFishingPlayerUI* UI, FName Type)
{
    const UHumanFishingCatalog* Catalog = UI ? UI->GetCatalog() : nullptr;
    return Catalog ? Catalog->Types.Find(Type) : nullptr;
}

int32 FreeBackpackCells(const UHumanFishingInventory* Inventory)
{
    return Inventory?Inventory->GetCapacity()-FMath::RoundToInt(Inventory->GetLoadFraction()*Inventory->GetCapacity()):0;
}

/** Read-only occupancy map; no portraits, input capture or extra textures. */
class SBackpackMiniMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBackpackMiniMap){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI){UI=InUI;}
    virtual FVector2D ComputeDesiredSize(float) const override
    {const auto* I=Inventory();return FVector2D(I?I->GetColumns():4,I?I->GetRows():4)*14.;}
    virtual void Tick(const FGeometry& G,double Time,float Delta) override
    {
        SLeafWidget::Tick(G,Time,Delta);
        const auto* I=Inventory();const FIntPoint Size=I?I->GetGridSize():FIntPoint(4,4);
        if(Size!=CachedGrid){CachedGrid=Size;Invalidate(EInvalidateWidgetReason::Layout);}
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const auto* I=Inventory();if(!I)return Layer;
        constexpr double Unit=14.;
        auto Box=[&](int32 Z,FVector2D At,FVector2D Size,FLinearColor Color)
        {FSlateDrawElement::MakeBox(Out,Layer+Z,G.ToPaintGeometry(Size,FSlateLayoutTransform(At)),WhiteBrush(),ESlateDrawEffect::None,Color*Style.GetColorAndOpacityTint());};
        for(int32 Row=0;Row<I->GetRows();++Row)for(int32 Col=0;Col<I->GetColumns();++Col)
            Box(0,FVector2D(Col,Row)*Unit+FVector2D(1),FVector2D(Unit-2),FLinearColor(.48f,.72f,.75f,.22f));
        for(const auto& Item:I->GetCatches())
        {
            const auto* Profile=Lookup(UI.Get(),Item.Type);
            auto Color=FMath::Lerp(UHumanFishingCatalog::GetRarityRules(Profile?Profile->Rarity:EHumanFishingRarity::White).BackpackColor,FLinearColor::White,.25f);
            Color.A=.62f;
            Box(1,FVector2D(Item.Cell.X,Item.Cell.Y)*Unit+FVector2D(1),FVector2D(Item.Size.X,Item.Size.Y)*Unit-FVector2D(2),Color);
        }
        return Layer+1;
    }
private:
    const UHumanFishingInventory* Inventory() const{return UI.IsValid()?UI->GetInventory():nullptr;}
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;
    FIntPoint CachedGrid=FIntPoint::ZeroValue;
};

class SJellyshockReticle : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SJellyshockReticle){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI){UI=InUI;}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto* PlayerUI=UI.Get();const auto* Abilities=PlayerUI?PlayerUI->GetAbilities():nullptr;
        if(!Abilities || !Abilities->ShowJellyshockReticle())return Layer;
        const auto Aim=Abilities->QueryJellyshockAim();const auto* Inventory=PlayerUI->GetInventory();
        const FLinearColor Ready=Inventory && Inventory->GetJellyshockCount()==0 && Inventory->GetVioletJellyshockCount()>0?FLinearColor(.8f,.4f,1):HumanFishingUI::Teal();
        const FLinearColor Color=!Inventory || (Inventory->GetJellyshockCount()==0 && Inventory->GetVioletJellyshockCount()==0)?HumanFishingUI::Muted():
            Aim.bBlocked?FLinearColor(1,.48f,.26f):Aim.bAssisted?Ready:HumanFishingUI::Cream();
        auto Line=[&](FVector2D From,FVector2D To)
        {FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),{From,To},ESlateDrawEffect::None,Color,true,1.5f);};
        const FVector2D Center=Geometry.GetLocalSize()*.5;
        for(const FVector2D Direction:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
            Line(Center+Direction*5,Center+Direction*12);
        if(Aim.bAssisted)
        {
            const auto* Pawn=Cast<APawn>(PlayerUI->GetOwner());
            const auto* PC=Pawn?Cast<APlayerController>(Pawn->GetController()):nullptr;
            FVector2D Pixel,Viewport;
            if(PC && PC->ProjectWorldLocationToScreen(Aim.Point,Pixel,true) && GEngine && GEngine->GameViewport)
            {
                GEngine->GameViewport->GetViewportSize(Viewport);
                if(Viewport.X>0 && Viewport.Y>0)
                {
                    const FVector2D Point=Pixel/Viewport*Geometry.GetLocalSize();
                    for(int32 X:{-1,1})for(int32 Y:{-1,1})
                    {const FVector2D Corner=Point+FVector2D(X*18,Y*18);
                     Line(Corner,Corner-FVector2D(X*7,0));Line(Corner,Corner-FVector2D(0,Y*7));}
                }
            }
        }
        return Layer+1;
    }
private:
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;
};

class SReelRhythm : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SReelRhythm){}SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI){UI=InUI;}
    virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(520,38);}
    virtual void Tick(const FGeometry& G,double T,float D)override{SLeafWidget::Tick(G,T,D);Invalidate(EInvalidateWidgetReason::Paint);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool)const override
    {
        const auto* Q=ActiveReelQTE(UI.Get());if(!Q || Q->Kind!=EHumanFishingQTEKind::Rhythm)return Layer;
        const double W=G.GetLocalSize().X;
        auto Box=[&](double X,double Y,double Width,double Height,FLinearColor Color)
        {FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2D(Width,Height),FSlateLayoutTransform(FVector2D(X,Y))),WhiteBrush(),ESlateDrawEffect::None,Color);};
        Box(0,18,W,3,FLinearColor(.25f,.35f,.4f));
        for(int32 N=0;N<4;++N)
        {
            const double X=W*(.8*(N+1)-.2)/Q->Window,Width=W*.4/Q->Window;
            const FLinearColor Color=Q->Beats[N]>0?FLinearColor(.2f,.95f,.65f):Q->Beats[N]<0?FLinearColor(1,.3f,.2f):FLinearColor(1,.78f,.25f);
            Box(X,7,Width,25,FLinearColor(Color.R,Color.G,Color.B,.26f));Box(X+Width*.5-2,8,4,23,Color);
        }
        const double At=Q->Phase==EHumanFishingQTEPhase::Active?W*(1.-Q->Fraction()):Q->Phase==EHumanFishingQTEPhase::Feedback?W:0.;
        Box(FMath::Clamp(At,0.,W-3.),1,3,36,FLinearColor(.75f,.98f,1.f));return Layer+1;
    }
private:TWeakObjectPtr<UHumanFishingPlayerUI> UI;
};

class SBackpackGrid : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBackpackGrid) {}
        SLATE_EVENT(FSimpleDelegate, OnSelectionChanged)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args, UHumanFishingPlayerUI* UI)
    {
        PlayerUI = UI;
        OnSelectionChanged = Args._OnSelectionChanged;
        if (const UHumanFishingCatalog* Catalog = UI->GetCatalog())
        {
            for (const auto& Pair : Catalog->Types)
            {
                if (const UTexture2D* Texture = Pair.Value.Portrait.Get())
                {
                    FSlateBrush& Brush = Portraits.Add(Pair.Key);
                    Brush.SetResourceObject(Pair.Value.Portrait.Get());
                    Brush.SetImageSize(FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
                }
                if(const auto* Texture=Pair.Value.PhaseTwoPortrait.Get())
                {auto& Brush=Portraits.Add(PortraitKey(Pair.Key,EHumanFishingCatchAppearance::Ragged));Brush.SetResourceObject(Pair.Value.PhaseTwoPortrait.Get());Brush.SetImageSize(FVector2D(Texture->GetSizeX(),Texture->GetSizeY()));}
            }
        }
    }

    void ClearPreview()
    {
        PreviewId = INDEX_NONE;
        ExternalPreview.Reset();
        PressedId = INDEX_NONE;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    void SetOnSelectionChanged(FSimpleDelegate Delegate){OnSelectionChanged=MoveTemp(Delegate);}

    const FHumanFishingCatch* SelectedCatch() const
    {
        const UHumanFishingInventory* Data = Inventory();
        return Data ? Data->FindCatch(SelectedId) : nullptr;
    }

    void Select(int32 Id)
    {
        if (SelectedId != Id)
        {
            SelectedId = Id;
            Invalidate(EInvalidateWidgetReason::Paint);
            OnSelectionChanged.ExecuteIfBound();
        }
    }

    virtual FVector2D ComputeDesiredSize(float) const override
    {
        return FVector2D(CellSize * ColumnCount(), CellSize * RowCount());
    }

    virtual void Tick(const FGeometry& Geometry, double Time, float DeltaTime) override
    {
        SLeafWidget::Tick(Geometry, Time, DeltaTime);
        if (CachedSize != FIntPoint(ColumnCount(),RowCount()))
        {
            CachedSize = FIntPoint(ColumnCount(),RowCount());
            Invalidate(EInvalidateWidgetReason::Layout);
        }
    }

    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2D Cell = Unit(Geometry);
        auto Draw = [&](int32 Z, FVector2D At, FVector2D Size, const FSlateBrush* Brush, FLinearColor Color)
        {
            FSlateDrawElement::MakeBox(Out, Layer + Z,
                Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), Brush, ESlateDrawEffect::None, Color);
        };

        for (int32 Row = 0; Row < RowCount(); ++Row)
        {
            for (int32 Col = 0; Col < ColumnCount(); ++Col)
            {
                const FVector2D Position(Cell.X * Col, Cell.Y * Row);
                Draw(0,Position+FVector2D(2),Cell-FVector2D(4),WhiteBrush(),FLinearColor(.040f,.096f,.119f,1));
            }
        }

        const UHumanFishingInventory* Data = Inventory();
        if (!Data)
        {
            return Layer;
        }

        for (const FHumanFishingCatch& Item : Data->GetCatches())
        {
            const FVector2D Origin(Cell.X * Item.Cell.X, Cell.Y * Item.Cell.Y);
            const FVector2D Size(Cell.X * Item.Size.X, Cell.Y * Item.Size.Y);
            const float Opacity = Item.Id == PreviewId ? .35f : 1.f;
            const FHumanFishingCatchType* Profile = Lookup(PlayerUI.Get(), Item.Type);
            FLinearColor Color = UHumanFishingCatalog::GetRarityRules(
                Profile ? Profile->Rarity : EHumanFishingRarity::White).BackpackColor;
            Color.A = Opacity;
            Draw(1, Origin + FVector2D(3), Size - FVector2D(6), WhiteBrush(), Color);
            const FSlateBrush* SelectedPortrait=Portraits.Find(PortraitKey(Item.Type,Item.Appearance));
            if (const FSlateBrush* Portrait = SelectedPortrait?SelectedPortrait:Portraits.Find(Item.Type))
            {
                const FVector2D Pixels(Portrait->GetImageSize());
                const FVector2D Interior = Size - FVector2D(8);
                const double Scale = FMath::Min(Interior.X / Pixels.X, Interior.Y / Pixels.Y);
                const FVector2D ImageSize = Pixels * Scale;
                Draw(2, Origin + (Size - ImageSize) * .5, ImageSize, Portrait, FLinearColor(1, 1, 1, Opacity));
            }
            if (Item.Id == SelectedId && Item.Id != PreviewId)
            {
                const FVector2D TopLeft = Origin + FVector2D(4);
                const FVector2D BottomRight = Origin + Size - FVector2D(4);
                const TArray<FVector2D> Outline = {TopLeft, {BottomRight.X, TopLeft.Y},
                    BottomRight, {TopLeft.X, BottomRight.Y}, TopLeft};
                FSlateDrawElement::MakeLines(Out, Layer + 3, Geometry.ToPaintGeometry(), Outline,
                    ESlateDrawEffect::None, Teal, true, 2.f);
            }
        }

        if (const FHumanFishingCatch* Item = ExternalPreview.IsSet()?&ExternalPreview.GetValue():Data->FindCatch(PreviewId))
        {
            const bool bFits = Data->CanPlace(PreviewCell, Item->Size, ExternalPreview.IsSet()?INDEX_NONE:Item->Id);
            const FLinearColor Color = bFits ? FLinearColor(.25f, .88f, .60f, .42f) : FLinearColor(.98f, .22f, .16f, .42f);
            for (int32 Row = 0; Row < Item->Size.Y; ++Row)
            {
                for (int32 Col = 0; Col < Item->Size.X; ++Col)
                {
                    const FIntPoint At = PreviewCell + FIntPoint(Col, Row);
                    if (At.X >= 0 && At.X < ColumnCount() && At.Y >= 0 && At.Y < RowCount())
                    {
                        Draw(4, FVector2D(Cell.X * At.X, Cell.Y * At.Y) + FVector2D(2),
                            Cell - FVector2D(4), WhiteBrush(), Color);
                    }
                }
            }
        }
        return Layer + 4;
    }

    virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
        {
            return FReply::Unhandled();
        }

        PressedId = INDEX_NONE;
        if (const UHumanFishingInventory* Data = Inventory())
        {
            const FVector2D Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
            const FVector2D Cell = Unit(Geometry);
            const FIntPoint Hit = AtCell(Cursor, Cell);
            for (const FHumanFishingCatch& Item : Data->GetCatches())
            {
                const FIntPoint Relative = Hit - Item.Cell;
                if (Relative.X >= 0 && Relative.X < Item.Size.X && Relative.Y >= 0 && Relative.Y < Item.Size.Y)
                {
                    PressedId = Item.Id;
                    HumanFishingAudio::Play(PlayerUI.Get(),EHumanFishingSFX::Select);
                    Select(Item.Id);
                    PickupOffset = Cursor - FVector2D(Cell.X * Item.Cell.X, Cell.Y * Item.Cell.Y);
                    return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
                }
            }
        }
        Select(INDEX_NONE);
        return FReply::Handled();
    }

    virtual FReply OnDragDetected(const FGeometry&, const FPointerEvent&) override
    {
        if (PressedId == INDEX_NONE)
        {
            return FReply::Unhandled();
        }
        OnSelectionChanged.ExecuteIfBound();
        TSharedRef<FCatchDrag> Drag = FCatchDrag::New(PressedId, PickupOffset,GetCachedGeometry(),PlayerUI.Get());
        return FReply::Handled().BeginDragDrop(Drag);
    }

    virtual FReply OnDragOver(const FGeometry& Geometry, const FDragDropEvent& Event) override
    {
        const TSharedPtr<FCatchDrag> Drag = Event.GetOperationAs<FCatchDrag>();
        if (!Drag)
        {
            return FReply::Unhandled();
        }
        if(Drag->PlayerUI!=PlayerUI || Drag->bSettled)return FReply::Unhandled();
        ExternalPreview=Drag->SourceSlot!=INDEX_NONE?Drag->GetCatch():TOptional<FHumanFishingCatch>();
        PreviewId = Drag->Id;
        PreviewCell = DropCell(Geometry, Event, *Drag);
        Invalidate(EInvalidateWidgetReason::Paint);
        return FReply::Handled();
    }

    virtual void OnDragLeave(const FDragDropEvent&) override
    {
        ClearPreview();
    }

    virtual FReply OnDrop(const FGeometry& Geometry, const FDragDropEvent& Event) override
    {
        const TSharedPtr<FCatchDrag> Drag = Event.GetOperationAs<FCatchDrag>();
        UHumanFishingInventory* Data = Inventory();
        if (!Drag || Drag->bSettled || !Data || Drag->PlayerUI.Get()!=PlayerUI.Get())
        {
            return FReply::Unhandled();
        }

        Drag->bSettled=true;
        const bool Done=Drag->GetCatch().IsSet() && (Drag->SourceSlot==INDEX_NONE?Data->TryMoveCatch(Drag->Id,DropCell(Geometry,Event,*Drag)):
            Data->WithdrawExhibitToCell(Drag->SourceSlot,DropCell(Geometry,Event,*Drag)));
        HumanFishingAudio::Play(PlayerUI.Get(),Done?EHumanFishingSFX::Select:EHumanFishingSFX::Denied);
        if(Done && Drag->bGallery)if(auto* G=AHumanFishingGallery::FindNearby(Cast<APawn>(PlayerUI->GetOwner())))G->RefreshDisplays();
        ClearPreview();
        return FReply::Handled();
    }

private:
    UHumanFishingInventory* Inventory() const
    {
        return PlayerUI.IsValid() ? PlayerUI->GetInventory() : nullptr;
    }

    int32 ColumnCount() const
    {
        const auto* Data = Inventory();
        return Data ? Data->GetColumns() : UHumanFishingInventory::Columns;
    }

    FVector2D Unit(const FGeometry& Geometry) const
    {
        const FVector2D Size = Geometry.GetLocalSize();
        return FVector2D(Size.X / ColumnCount(), Size.Y / RowCount());
    }
    int32 RowCount() const {const auto* Data=Inventory();return Data?Data->GetRows():UHumanFishingInventory::Rows;}

    static FIntPoint AtCell(FVector2D Cursor, FVector2D Cell)
    {
        return FIntPoint(FMath::FloorToInt(Cursor.X / Cell.X), FMath::FloorToInt(Cursor.Y / Cell.Y));
    }

    FIntPoint DropCell(const FGeometry& Geometry, const FDragDropEvent& Event, const FCatchDrag& Drag) const
    {
        const auto Cell=Unit(Geometry);FVector2D Offset=Drag.Offset;
        if(Drag.SourceSlot!=INDEX_NONE)if(auto Catch=Drag.GetCatch();Catch.IsSet())Offset=FVector2D(Catch->Size.X*Cell.X,Catch->Size.Y*Cell.Y)*.5;
        return AtCell(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())-Offset,Cell);
    }

    TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;
    FIntPoint CachedSize=FIntPoint::ZeroValue;
    TMap<FName, FSlateBrush> Portraits;
    FSimpleDelegate OnSelectionChanged;
    int32 SelectedId = INDEX_NONE;
    int32 PressedId = INDEX_NONE;
    int32 PreviewId = INDEX_NONE;
    FIntPoint PreviewCell;
    TOptional<FHumanFishingCatch> ExternalPreview;
    FVector2D PickupOffset;
};

/** Render the existing frame in UV sections: fixed corners/buckles, extendable rails. */
class SBackpackFrame : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SBackpackFrame){} SLATE_END_ARGS()
    void Construct(const FArguments&,const FSlateBrush* InFrame){Texture=*InFrame;Texture.DrawAs=ESlateBrushDrawType::Image;}
    virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2D Size=G.GetLocalSize();constexpr float Corner=77.f,Buckle=67.375f;
        auto Piece=[&](FVector2D At,FVector2D Extent,FVector2f UV0,FVector2f UV1)
        {
            FSlateBrush Brush=Texture;Brush.SetUVRegion(FBox2f(UV0,UV1));
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(Extent,FSlateLayoutTransform(At)),&Brush,
                ESlateDrawEffect::None,Style.GetColorAndOpacityTint());
        };
        Piece({0,0},{Corner,Corner},{0,0},{.16f,.16f});
        Piece({Size.X-Corner,0},{Corner,Corner},{.84f,0},{1,.16f});
        Piece({0,Size.Y-Corner},{Corner,Corner},{0,.84f},{.16f,1});
        Piece(Size-FVector2D(Corner),{Corner,Corner},{.84f,.84f},{1,1});
        Piece({Corner,0},{Size.X-2*Corner,Corner},{.16f,0},{.84f,.16f});
        Piece({Corner,Size.Y-Corner},{Size.X-2*Corner,Corner},{.16f,.84f},{.84f,1});
        const float Middle=(Size.Y-Buckle)*.5f;
        for(int32 Side=0;Side<2;++Side)
        {
            const float X=Side?Size.X-Corner:0, U=Side?.84f:0;
            Piece({X,Corner},{Corner,Middle-Corner},{U,.16f},{U+.16f,.43f});
            Piece({X,Middle},{Corner,Buckle},{U,.43f},{U+.16f,.57f});
            Piece({X,Middle+Buckle},{Corner,Size.Y-Corner-Middle-Buckle},{U,.57f},{U+.16f,.84f});
        }
        return Layer+1;
    }
private:FSlateBrush Texture;
};

class SBackpackPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SBackpackPanel) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, UHumanFishingPlayerUI* UI)
    {
        PlayerUI = UI;
        if (const UHumanFishingCatalog* Catalog = UI->GetCatalog())
        {
            Frame.SetResourceObject(Catalog->BackpackFrame.Get());
        }
        SAssignNew(Grid, SBackpackGrid, UI).OnSelectionChanged(this, &SBackpackPanel::CancelDiscard);

        ChildSlot
        [
            SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(.005f, .015f, .024f, .84f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
                    [
                        SNew(STextBlock).Text_Lambda([this](){const auto* I=PlayerUI.IsValid()?PlayerUI->GetInventory():nullptr;
                            return FText::Format(LOCTEXT("BackpackCapacity","BACKPACK   {0}"),I?I->GetCapacity():16);})
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold", 24)).ColorAndOpacity(Teal)
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(Grid->ComputeDesiredSize(1).X+116);})
                        .HeightOverride_Lambda([this](){return FOptionalSize(Grid->ComputeDesiredSize(1).Y+116);})
                        [
                            SNew(SOverlay)
                            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                            [
                                SNew(SBorder).Padding(0).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
                                [ Grid.ToSharedRef() ]
                            ]
                            + SOverlay::Slot()
                            [ SNew(SBackpackFrame,&Frame).Visibility(EVisibility::HitTestInvisible) ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)
                    [
                        SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(Grid->ComputeDesiredSize(1).X+116);}).HeightOverride(110)
                        [
                            SNew(SBorder).Padding(FMargin(12, 8)).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
                            [
                                SNew(SVerticalBox)
                                + SVerticalBox::Slot().AutoHeight()
                                [
                                    SNew(STextBlock).Text(this, &SBackpackPanel::CatchDetails)
                                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
                                    .ColorAndOpacity(FLinearColor(.92f, .97f, .98f))
                                ]
                                +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
                                [SNew(SBox).Visibility_Lambda([this](){return Grid->SelectedCatch()?EVisibility::Visible:EVisibility::Collapsed;})
                                 [HumanFishingUI::Currency(TAttribute<FText>::CreateLambda([this]()
                                  {const auto* Item=Grid->SelectedCatch();const auto* UI=PlayerUI.Get();const auto* Catalog=UI?UI->GetCatalog():nullptr;
                                   return Item && Catalog?FText::AsNumber(Catalog->GetCatchSeaweedValue(*Item)):FText::GetEmpty();}),16)]]
                                + SVerticalBox::Slot().AutoHeight().Padding(0, 7, 0, 0)
                                [
                                    SNew(SHorizontalBox)
                                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
                                    [
                                        SNew(SButton).ButtonStyle(&HumanFishingUI::Button())
                                        .ContentPadding(FMargin(12, 5))
                                        .Text_Lambda([this]() {
                                            return IsConfirmingDiscard() ? LOCTEXT("ConfirmDiscard", "Confirm discard") : LOCTEXT("Discard", "Discard...");
                                        })
                                        .Visibility_Lambda([this]() { return Grid->SelectedCatch() ? EVisibility::Visible : EVisibility::Hidden; })
                                        .OnClicked(this, &SBackpackPanel::DiscardSelected)
                                    ]
                                    + SHorizontalBox::Slot().AutoWidth()
                                    [
                                        SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).Text(LOCTEXT("KeepCatch", "Keep"))
                                        .ContentPadding(FMargin(12, 5))
                                        .Visibility_Lambda([this]() { return IsConfirmingDiscard() ? EVisibility::Visible : EVisibility::Collapsed; })
                                        .OnClicked_Lambda([this]() { return HumanFishingUI::Action(PlayerUI.Get(),EHumanFishingSFX::UICancel,[this](){CancelDiscard();return FReply::Handled();}); })
                                    ]
                                ]
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 10, 0, 0)
                    [
                        SNew(STextBlock).Text(LOCTEXT("BackpackKeys", "Click for value     •     Drag to rearrange     •     Tab / Esc to close"))
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
                        .ColorAndOpacity(FLinearColor(.72f, .84f, .87f))
                    ]
                ]
            ]
        ];
    }

    void ResetSelection()
    {
        FSlateApplication::Get().CancelDragDrop();
        Grid->ClearPreview();
        Grid->Select(INDEX_NONE);
        CancelDiscard();
    }

    FReply HandleOutsideDrop(const FGeometry& Geometry,const FDragDropEvent& Event)
    {
        return HandleHumanFishingOutsideDrop(PlayerUI.Get(),Geometry,Event,[this](int32 Id)
        {Grid->Select(Id);Grid->ClearPreview();DiscardId=Id;HumanFishingAudio::Play(PlayerUI.Get(),EHumanFishingSFX::UIDanger);});
    }
    virtual FReply OnDrop(const FGeometry& Geometry,const FDragDropEvent& Event) override
    {return HandleOutsideDrop(Geometry,Event);}
    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const override
    {return PaintHumanFishingDropTargets(PlayerUI.Get(),Geometry,Out,SCompoundWidget::OnPaint(Args,Geometry,Cull,Out,Layer,Style,Enabled)+1);}

private:
    FText CatchDetails() const
    {
        const FHumanFishingCatch* Item = Grid->SelectedCatch();
        if (!Item)
        {
            return LOCTEXT("SelectCatch", "Select a catch to see its value");
        }
        const FHumanFishingCatchType* Profile = Lookup(PlayerUI.Get(), Item->Type);
        const EHumanFishingRarity Rarity = Profile ? Profile->Rarity : EHumanFishingRarity::White;
        return FText::Format(LOCTEXT("CatchDetailsV3", "{0}  |  {1}  |  {2}×{3}"),
            Profile ? Profile->DisplayName : FText::FromName(Item->Type),
            StaticEnum<EHumanFishingRarity>()->GetDisplayNameTextByValue(static_cast<int64>(Rarity)),
            Item->Size.X, Item->Size.Y);
    }

    bool IsConfirmingDiscard() const
    {
        const FHumanFishingCatch* Item = Grid->SelectedCatch();
        return Item && Item->Id == DiscardId;
    }

    void CancelDiscard()
    {
        DiscardId = INDEX_NONE;
    }

    FReply DiscardSelected()
    {
        const FHumanFishingCatch* Item = Grid->SelectedCatch();
        UHumanFishingInventory* Inventory = PlayerUI.IsValid() ? PlayerUI->GetInventory() : nullptr;
        if (Item && Inventory)
        {
            if (IsConfirmingDiscard())
            {
                return HumanFishingUI::ResultAction(PlayerUI.Get(),EHumanFishingSFX::UIDanger,[this,Inventory]()
                {const bool bDiscarded=Inventory->TryDiscardCatch(DiscardId);Grid->Select(INDEX_NONE);Grid->ClearPreview();return bDiscarded;});
            }
            else
            {
                return HumanFishingUI::Action(PlayerUI.Get(),EHumanFishingSFX::UIDanger,[this,Item](){DiscardId=Item->Id;return FReply::Handled();});
            }
        }
        return FReply::Handled();
    }

    TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;
    TSharedPtr<SBackpackGrid> Grid;
    FSlateBrush Frame;
    int32 DiscardId = INDEX_NONE;
};

class SAudioSettings : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAudioSettings){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* UI)
    {
        const TWeakObjectPtr<UHumanFishingPlayerUI> Weak(UI);
        auto Rows=SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,0,0,28)
            [SNew(STextBlock).Text(LOCTEXT("AudioHeading","AUDIO")).Font(HumanFishingUI::Font(24,true)).ColorAndOpacity(HumanFishingUI::Gold())];
        for(auto Bus:{EHumanFishingAudioBus::Master,EHumanFishingAudioBus::Effects,EHumanFishingAudioBus::Ambience})
        {
            auto Read=[Weak,Bus](){const auto* A=UHumanFishingAudioSubsystem::Get(Weak.Get());return A?A->GetVolume(Bus):0.f;};
            const FText Name=Bus==EHumanFishingAudioBus::Master?LOCTEXT("MasterVolume","Master"):
                Bus==EHumanFishingAudioBus::Effects?LOCTEXT("EffectsVolume","Effects"):LOCTEXT("AmbienceVolume","Ambience");
            Rows->AddSlot().AutoHeight().Padding(0,0,0,24)
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(Name).Font(HumanFishingUI::Font(21,true)).ColorAndOpacity(HumanFishingUI::Cream())]
                    +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([Read](){return FText::AsPercent(Read());})
                        .Font(HumanFishingUI::Font(19)).ColorAndOpacity(HumanFishingUI::Teal())]]
                +SVerticalBox::Slot().AutoHeight()
                [SNew(SSlider).Value_Lambda(Read).StepSize(.01f).SliderBarColor(HumanFishingUI::Teal()).SliderHandleColor(HumanFishingUI::Cream())
                    .OnValueChanged_Lambda([Weak,Bus](float Value){if(auto* A=UHumanFishingAudioSubsystem::Get(Weak.Get()))A->SetVolume(Bus,Value);})
                    .OnMouseCaptureEnd_Lambda([Weak](){if(auto* A=UHumanFishingAudioSubsystem::Get(Weak.Get())){A->SaveVolumes();A->Play(EHumanFishingSFX::Select);}})]];
        }
        Rows->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("AudioSaveNote","Changes apply immediately and are saved on this device."))
            .Font(HumanFishingUI::Font(15)).ColorAndOpacity(HumanFishingUI::Muted()).AutoWrapText(true)];
        ChildSlot[SNew(SBox).WidthOverride(640).HeightOverride(434)
            [SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink).Padding(30)[Rows]]];
    }
};

class SFishingPausePanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SFishingPausePanel) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, UHumanFishingPlayerUI* UI)
    {
        PlayerUI = UI;
        Backpack = SNew(SBackpackPanel, UI);
        ChildSlot
        [
            SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(.005f, .015f, .024f, .88f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(14)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
                        [ Tab(LOCTEXT("BackpackTab", "Backpack"), 0) ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ Tab(LOCTEXT("GuideTab", "Field Guide"), 1) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                        [ Tab(LOCTEXT("AudioTab", "Audio"), 2) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                        [ Tab(LOCTEXT("HelpTab", "Help"), 3) ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
                        [ Tab(LOCTEXT("AchievementsTab", "Achievements"), 4) ]
                        + SHorizontalBox::Slot().FillWidth(1)
                        [ SNew(SSpacer) ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).Text(LOCTEXT("ClosePause", "Close")).ContentPadding(FMargin(14, 5))
                            .OnClicked(this, &SFishingPausePanel::Close)
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SAssignNew(Pages, SWidgetSwitcher)
                        + SWidgetSwitcher::Slot()[Backpack.ToSharedRef()]
                        + SWidgetSwitcher::Slot()[MakeHumanFishingGuide(UI)]
                        + SWidgetSwitcher::Slot()[SNew(SAudioSettings,UI)]
                        + SWidgetSwitcher::Slot()[MakeHumanFishingTutorialSettings(UI)]
                        + SWidgetSwitcher::Slot()[MakeHumanFishingAchievements(UI)]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).ContentPadding(FMargin(14, 5))
                            .Text_Lambda([this]()
                            {
                                const auto* Save = SaveSubsystem();
                                return Save && Save->IsDeveloperMode() ? LOCTEXT("DiscardTest", "Discard Test & Return")
                                    : LOCTEXT("SaveReturn", "Save & Return");
                            })
                            .OnClicked(this, &SFishingPausePanel::ReturnToMenu)
                        ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(8, 0, 8, 0)
                        [
                            SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).Text(LOCTEXT("RetrySave", "Retry Save"))
                            .Visibility(this, &SFishingPausePanel::SaveErrorVisibility)
                            .OnClicked_Lambda([this]()
                            {
                                return HumanFishingUI::ResultAction(PlayerUI.Get(),EHumanFishingSFX::UIConfirm,[this]()
                                {auto* Save=SaveSubsystem();return Save && Save->Flush();});
                            })
                        ]
                        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                        [
                            SNew(STextBlock).Text(LOCTEXT("SaveError", "Save failed. The previous save is available."))
                            .ColorAndOpacity(FLinearColor(1.f, .58f, .35f))
                            .Visibility(this, &SFishingPausePanel::SaveErrorVisibility)
                        ]
                    ]
                ]
            ]
        ];
    }

    void Reset()
    {
        Backpack->ResetSelection();
        Pages->SetActiveWidgetIndex(0);
    }
    void ShowAudio(){Backpack->ResetSelection();Pages->SetActiveWidgetIndex(2);}

    // Side bands extend beyond the centered backpack's own allocation. Route
    // their drops from the full pause surface, using the same grid geometry.
    virtual FReply OnDrop(const FGeometry& Geometry,const FDragDropEvent& Event) override
    {return Pages->GetActiveWidgetIndex()==0?Backpack->HandleOutsideDrop(Geometry,Event):FReply::Unhandled();}

    virtual bool SupportsKeyboardFocus() const override { return true; }

    virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override
    {
        if (Event.GetKey() == EKeys::Tab || Event.GetKey() == EKeys::Escape)
        {
            return Event.IsRepeat() ? FReply::Handled() : Close();
        }
        return FReply::Unhandled();
    }

private:
    UHumanFishingSaveSubsystem* SaveSubsystem() const
    {
        return PlayerUI.IsValid() ? PlayerUI->GetSaveSubsystem() : nullptr;
    }

    EVisibility SaveErrorVisibility() const
    {
        const auto* Save = SaveSubsystem();
        return Save && Save->HasSaveError() ? EVisibility::Visible : EVisibility::Collapsed;
    }

    TSharedRef<SWidget> Tab(FText Text, int32 Index)
    {
        return SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).Text(Text).ContentPadding(FMargin(16, 6))
            .ButtonColorAndOpacity_Lambda([this, Index]()
            {
                return Pages && Pages->GetActiveWidgetIndex() == Index ? Teal : FLinearColor(.56f, .65f, .66f);
            })
            .OnClicked_Lambda([this, Index]()
            {
                return HumanFishingUI::Action(PlayerUI.Get(),EHumanFishingSFX::Select,[this,Index]()
                {Backpack->ResetSelection();Pages->SetActiveWidgetIndex(Index);return FReply::Handled();});
            });
    }

    FReply Close()
    {
        Reset();
        if (PlayerUI.IsValid())
        {
            PlayerUI->SetBackpackOpen(false);
        }
        return FReply::Handled();
    }

    FReply ReturnToMenu()
    {
        return HumanFishingUI::ResultAction(PlayerUI.Get(),EHumanFishingSFX::UIConfirm,[this]()
        {auto* Save=SaveSubsystem();return Save && Save->ReturnToMenu(PlayerUI->GetWorld());});
    }

    TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;
    TSharedPtr<SBackpackPanel> Backpack;
    TSharedPtr<SWidgetSwitcher> Pages;
};

class SHealthReadout : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHealthReadout) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, UHumanFishingPlayerUI* UI)
    {
        const TWeakObjectPtr<UHumanFishingPlayerUI> Weak(UI);
        auto Health = [Weak]()
        {
            const UHumanFishingInventory* Data = Weak.IsValid() ? Weak->GetInventory() : nullptr;
            return Data ? Data->GetHealth() : UHumanFishingInventory::MaxHealth;
        };

        BarStyle.SetBackgroundImage(*WhiteBrush()).SetFillImage(*WhiteBrush());
        BarStyle.BackgroundImage.TintColor = FLinearColor(.12f, .22f, .25f);
        ChildSlot
        [
            SNew(SBox).WidthOverride(208)
            [
                SNew(SBorder).Padding(FMargin(10, 7)).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
                    [
                        SNew(STextBlock)
                        .Text_Lambda([Health]() { return FText::Format(LOCTEXT("HealthValue", "HP   {0} / 100"), FMath::CeilToInt(Health())); })
                        .Font(HumanFishingUI::Font(18,true)).ColorAndOpacity(HumanFishingUI::Text())
                    ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).HeightOverride(6)
                        [
                            SNew(SProgressBar).Style(&BarStyle)
                            .Percent_Lambda([Health]() { return TOptional<float>(Health() / UHumanFishingInventory::MaxHealth); })
                            .FillColorAndOpacity_Lambda([Health]() { return Health() > 25.f ? Teal : FLinearColor(.96f, .26f, .17f); })
                        ]
                    ]
                ]
            ]
        ];
    }
private:
    FProgressBarStyle BarStyle;
};

class SCaptureToast : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCaptureToast) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, UHumanFishingPlayerUI* UI)
    {
        PlayerUI = UI;
        if (const UHumanFishingCatalog* Catalog = UI->GetCatalog())
        {
            for (const auto& Pair : Catalog->Types)
            {
                if (const UTexture2D* Texture = Pair.Value.Portrait.Get())
                {
                    FSlateBrush& Brush = Portraits.Add(Pair.Key);
                    Brush.SetResourceObject(Pair.Value.Portrait.Get());
                    Brush.SetImageSize(FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
                }
                if(const auto* Texture=Pair.Value.PhaseTwoPortrait.Get())
                {auto& Brush=Portraits.Add(PortraitKey(Pair.Key,EHumanFishingCatchAppearance::Ragged));Brush.SetResourceObject(Pair.Value.PhaseTwoPortrait.Get());Brush.SetImageSize(FVector2D(Texture->GetSizeX(),Texture->GetSizeY()));}
            }
        }

        ChildSlot
        [
            SNew(SBorder).Padding(FMargin(12, 7)).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(LOCTEXT("Captured", "CAPTURED"))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 11)).ColorAndOpacity(Gold)
                ]
                + SVerticalBox::Slot().AutoHeight()[ CatchRow(0) ]
                + SVerticalBox::Slot().AutoHeight()[ CatchRow(1) ]
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(STextBlock).Text(LOCTEXT("HaulOutOfRoom", "Backpack out of room | 1 visitor released"))
                    .Visibility_Lambda([this]() { return PlayerUI.IsValid() && PlayerUI->IsHaulOutOfRoom()
                        ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                ]
            ]
        ];
    }

private:
    TSharedRef<SWidget> CatchRow(int32 Index)
    {
        return SNew(SHorizontalBox).Visibility_Lambda([this, Index]()
        { return ActiveType(Index).IsNone() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 11, 0)
        [
            SNew(SBox).WidthOverride(64).HeightOverride(64)
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [ SNew(SImage).Image_Lambda([this, Index]() { const auto* P=Portraits.Find(PortraitKey(ActiveType(Index),PlayerUI.IsValid()?PlayerUI->GetToastAppearance(Index):EHumanFishingCatchAppearance::Original));return P?P:Portraits.Find(ActiveType(Index)); }) ]
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [
                SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
                .ColorAndOpacity(FLinearColor(.92f, .97f, .98f))
                .Text_Lambda([this, Index]()
                {
                    const FHumanFishingCatchType* Type = Lookup(PlayerUI.Get(), ActiveType(Index));
                    return Type ? Type->DisplayName : FText::GetEmpty();
                })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)
            [
                SNew(STextBlock).Text(LOCTEXT("NewGuide", "New Field Guide Entry"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(Teal)
                .Visibility_Lambda([this, Index]()
                {
                    return PlayerUI.IsValid() && PlayerUI->IsNewGuideToast(Index) ? EVisibility::Visible
                        : EVisibility::Collapsed;
                })
            ]
        ];
    }

    FName ActiveType(int32 Index) const { return PlayerUI.IsValid() ? PlayerUI->GetToastType(Index) : NAME_None; }
    TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;
    TMap<FName, FSlateBrush> Portraits;
};
}

FReply HandleHumanFishingOutsideDrop(UHumanFishingPlayerUI* UI,const FGeometry& Geometry,
    const FDragDropEvent& Event,TFunction<void(int32)> RequestDiscard)
{
    const auto Drag=Event.GetOperationAs<FCatchDrag>();
    if(!Drag || Drag->bGallery || Drag->bSettled || !UI || Drag->PlayerUI.Get()!=UI || Drag->bShop!=UI->IsShopOpen())return FReply::Unhandled();
    const FVector2D P=Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()),S=Geometry.GetLocalSize();
    if(P.X<0 || P.Y<0 || P.X>=S.X || P.Y>=S.Y || !Drag->IsSide(Event.GetScreenSpacePosition()))return FReply::Unhandled();
    Drag->bSettled=true;
    auto* I=UI->GetInventory();
    if(!I || !I->FindCatch(Drag->Id))return FReply::Handled();
    if(Drag->bShop)
        return HumanFishingUI::ResultAction(UI,EHumanFishingSFX::Sell,[&](){return I->RedeemCatch(UI->GetCatalog(),Drag->Id)>0;});
    RequestDiscard(Drag->Id);return FReply::Handled();
}

int32 PaintHumanFishingDropTargets(UHumanFishingPlayerUI* UI,const FGeometry& Geometry,FSlateWindowElementList& Out,int32 Layer)
{
    const auto Base=FSlateApplication::Get().GetDragDroppingContent();
    if(!Base.IsValid() || !Base->IsOfType<FCatchDrag>())return Layer;
    const auto Drag=StaticCastSharedPtr<FCatchDrag>(Base);
    if(Drag->bGallery || Drag->PlayerUI.Get()!=UI || Drag->bSettled || !UI || UI->IsShopOpen()!=Drag->bShop)return Layer;
    const FVector2D S=Drag->GridGeometry.GetLocalSize();
    const auto* I=UI->GetInventory();const auto* C=I?I->FindCatch(Drag->Id):nullptr;
    if(!C)return Layer;
    const FVector2D Cursor=Drag->GridGeometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
    for(int32 Side:{-1,1})
    {
        const FSlateRect Target=Drag->SideRect(Side);
        const double X=Target.Left;
        const FVector2D A=Geometry.AbsoluteToLocal(Drag->GridGeometry.LocalToAbsolute(FVector2D(X,0)));
        const FVector2D B=Geometry.AbsoluteToLocal(Drag->GridGeometry.LocalToAbsolute(FVector2D(X+72,S.Y)));
        const bool Hover=Target.ContainsPoint(Cursor);
        FLinearColor Color=Drag->bShop?FLinearColor(.12f,.62f,.42f):FLinearColor(.7f,.25f,.22f);Color.A=Hover?.9f:.48f;
        FSlateDrawElement::MakeBox(Out,Layer,Geometry.ToPaintGeometry(B-A,FSlateLayoutTransform(A)),WhiteBrush(),ESlateDrawEffect::None,Color);
        const FString Label=Drag->bShop?FString::Printf(TEXT("Sell\n%d"),UI->GetCatalog()->GetCatchSeaweedValue(*C)):TEXT("Discard");
        FSlateDrawElement::MakeText(Out,Layer+1,Geometry.ToPaintGeometry(B-A,FSlateLayoutTransform(A+FVector2D(5,12))),
            Label,HumanFishingUI::Font(14,true),ESlateDrawEffect::None,HumanFishingUI::Cream());
        if(Drag->bShop)
            FSlateDrawElement::MakeBox(Out,Layer+1,Geometry.ToPaintGeometry(FVector2D(18),FSlateLayoutTransform(A+FVector2D(45,34))),HumanFishingUI::Art(EHumanFishingUIArt::Seaweed));
    }
    return Layer+2;
}

void UHumanFishingBlueprintLibrary::DrawStatusRing(AHUD* HUD, FVector Screen, double Fill, FLinearColor Tint)
{
    if (!HUD) return;
    constexpr int32 Segments = 48;
    constexpr double Radius = 18.;
    const FLinearColor Empty(.025f, .035f, .05f);
    FVector2D Previous(Screen.X, Screen.Y - Radius);
    for (int32 Index = 1; Index <= Segments; ++Index)
    {
        const double Fraction = static_cast<double>(Index) / Segments;
        const double Angle = 2. * PI * Fraction;
        const FVector2D Next(Screen.X + Radius * FMath::Sin(Angle), Screen.Y - Radius * FMath::Cos(Angle));
        HUD->DrawLine(Previous.X, Previous.Y, Next.X, Next.Y, Fraction <= Fill ? Tint : Empty, 6.f);
        Previous = Next;
    }
}

TSharedRef<SWidget> MakeHumanFishingBackpack(UHumanFishingPlayerUI* UI,TFunction<void(int32)> OnSelected)
{
    auto Grid=SNew(SBackpackGrid,UI);
    const TWeakPtr<SBackpackGrid> Weak=Grid;
    // Use a tiny wrapper delegate rather than duplicating inventory layout or hit testing.
    Grid->SetOnSelectionChanged(FSimpleDelegate::CreateLambda([Weak,OnSelected]()
    {if(auto G=Weak.Pin()){const auto* C=G->SelectedCatch();OnSelected(C?C->Id:INDEX_NONE);}}));
    return Grid;
}

void SHumanFishingHUD::Construct(const FArguments&, UHumanFishingPlayerUI* InPlayerUI)
{
    const TWeakObjectPtr<UHumanFishingPlayerUI> Weak(InPlayerUI);
    const UHumanFishingCatalog* Catalog = InPlayerUI->GetCatalog();
    if (!Catalog)
    {
        Catalog = GetDefault<UHumanFishingCatalog>();
    }
    BaitReadouts.SetNum(static_cast<int32>(EHumanFishingBait::Count));
    for (int32 Index = 0; Index < BaitReadouts.Num(); ++Index)
    {
        const auto Definition = Catalog->GetBaitDefinition(static_cast<EHumanFishingBait>(Index));
        auto& Readout = BaitReadouts[Index];
        Readout.Portrait.SetResourceObject(Definition.Portrait);
        if (Definition.Portrait)
            Readout.Portrait.SetImageSize(FVector2D(Definition.Portrait->GetSizeX(), Definition.Portrait->GetSizeY()));
        Readout.Text = Definition.Name;
    }
    const auto GetBaitReadout = [this, Weak]() -> const FBaitReadout&
    {
        const auto* Data = Weak.IsValid() ? Weak->GetInventory() : nullptr;
        const auto Bait = Data ? Data->GetSelectedBait() : EHumanFishingBait::Dollar;
        return BaitReadouts[static_cast<int32>(Bait)];
    };
    const TSharedRef<SCaptureToast> Toast = SNew(SCaptureToast, InPlayerUI);
    const TSharedRef<SFishingPausePanel> Panel = SNew(SFishingPausePanel, InPlayerUI);
    PausePanel = Panel;
    ResetPage = FSimpleDelegate::CreateSP(Panel, &SFishingPausePanel::Reset);
    AudioPage = FSimpleDelegate::CreateSP(Panel, &SFishingPausePanel::ShowAudio);
    Panel->SetVisibility(TAttribute<EVisibility>::CreateLambda([Weak]()
    {
        return Weak.IsValid() && Weak->IsBackpackOpen() ? EVisibility::Visible : EVisibility::Collapsed;
    }));
    Toast->SetVisibility(TAttribute<EVisibility>::CreateLambda([Weak]()
    {
        return Weak.IsValid() && !Weak->GetToastType().IsNone() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
    }));
    const TSharedRef<SWidget> Ending = MakeHumanFishingEnding(InPlayerUI);
    EndingPanel = Ending;
    Ending->SetVisibility(TAttribute<EVisibility>::CreateLambda([Weak]()
    {
        return Weak.IsValid() && Weak->IsEndingOpen() ? EVisibility::Visible : EVisibility::Collapsed;
    }));

    SetVisibility(EVisibility::SelfHitTestInvisible);
    ChildSlot
    [
        SNew(SOverlay)
        +SOverlay::Slot()[MakeHumanFishingSharkWarning(InPlayerUI)]
        +SOverlay::Slot()[MakeHumanFishingNavigationCue(InPlayerUI)]
        +SOverlay::Slot()[SNew(SJellyshockReticle,InPlayerUI).Visibility(EVisibility::HitTestInvisible)]
        +SOverlay::Slot()[MakeHumanFishingLifeguardMarker(InPlayerUI)]
        +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(24,0,0,24)
        [SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(.016f,.033f,.048f,.32f)).Padding(8)
            .Visibility_Lambda([Weak](){const auto* U=Weak.Get();return U && !U->IsBackpackOpen() && !U->IsShopOpen() && !U->IsGalleryOpen() && !U->IsTutorialOpen()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
            [SNew(SBox).WidthOverride(100)
                [SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
                    [SNew(STextBlock).Font(HumanFishingUI::Font(12,true)).ColorAndOpacity(FLinearColor(.92f,.97f,.98f,.88f))
                        .Text_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FText::Format(LOCTEXT("MiniPackCapacity","PACK {0}/{1}"),I?I->GetCapacity()-FreeBackpackCells(I):0,I?I->GetCapacity():16);})]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
                    [SNew(SBackpackMiniMap,InPlayerUI)]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                    [SNew(SHorizontalBox)
                        +SHorizontalBox::Slot().FillWidth(1)
                        [SNew(STextBlock).Font(HumanFishingUI::Font(11,true))
                            .ColorAndOpacity_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FreeBackpackCells(I)==0?FLinearColor(1.f,.55f,.3f,.95f):FLinearColor(.70f,.87f,.85f,.85f);})
                            .Text_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;const int32 Free=FreeBackpackCells(I);return Free==0?LOCTEXT("MiniPackFull","FULL"):FText::Format(LOCTEXT("MiniPackFree","{0} free"),Free);})]
                        +SHorizontalBox::Slot().AutoWidth()
                        [SNew(STextBlock).Font(HumanFishingUI::Font(10)).Text(LOCTEXT("MiniPackTab","Tab")).ColorAndOpacity(FLinearColor(.70f,.82f,.83f,.65f))]]]]]
        +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24,24,0,0)
        [SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink).Padding(FMargin(12,8))
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                [SNew(STextBlock).Font(HumanFishingUI::Font(21,true)).ColorAndOpacity(HumanFishingUI::Text())
                    .Text_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FText::Format(LOCTEXT("CaptureCountV3","Captures: {0}"),I?I->GetCatches().Num():0);})]
                +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
                [HumanFishingUI::Currency(TAttribute<FText>::CreateLambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FText::AsNumber(I?I->GetSeaweed():0);}),21)] ] ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 136, 0, 0)
        [ SNew(SHealthReadout, InPlayerUI).Visibility(EVisibility::HitTestInvisible) ]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24, 184, 0, 0)
        [
            SNew(SBorder).Padding(FMargin(6, 3, 11, 3)).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
            .Visibility_Lambda([Weak]()
            {
                return Weak.IsValid() && !Weak->IsDeepOcean() && !Weak->IsBackpackOpen()
                    ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
            })
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)
                [
                    SNew(SBox).WidthOverride(42).HeightOverride(42)
                    [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [SNew(SImage).Image_Lambda([GetBaitReadout]() { return &GetBaitReadout().Portrait; })
                    .ColorAndOpacity_Lambda([Weak]() { const auto* I = Weak.IsValid() ? Weak->GetInventory() : nullptr;
                        return I && I->GetBaitCount(I->GetSelectedBait()) == 0 ? HumanFishingUI::Muted() : FLinearColor::White; })]]
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Font(HumanFishingUI::Font(18))
                    .ColorAndOpacity_Lambda([Weak]()
                    {
                        const auto* I = Weak.IsValid() ? Weak->GetInventory() : nullptr;
                        return I && I->GetBaitCount(I->GetSelectedBait()) == 0 ? HumanFishingUI::Muted() : HumanFishingUI::Text();
                    })
                    .Text_Lambda([GetBaitReadout, Weak]()
                    {
                        const auto* I = Weak.IsValid() ? Weak->GetInventory() : nullptr;
                        if (I && I->GetSelectedBait() == EHumanFishingBait::Net)
                            return LOCTEXT("NetSelected", "Net | Switch(B)");
                        const int32 Count = I ? I->GetBaitCount(I->GetSelectedBait()) : INDEX_NONE;
                        return FText::Format(LOCTEXT("BaitCountV3", "{0} ({1}) | Switch(B)"), GetBaitReadout().Text,
                            Count == INDEX_NONE ? FText::FromString(TEXT("∞")) : FText::AsNumber(Count));
                    })
                ]
            ]
        ]
        +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24,240,0,0)
        [SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink).Padding(FMargin(9,6))
            .Visibility_Lambda([Weak](){const auto* U=Weak.Get();const auto* A=U?U->GetAbilities():nullptr;
                return A && A->IsUnderwater() && !U->IsBackpackOpen() && !U->IsShopOpen()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,7,0)
                    [SNew(SBox).IsEnabled_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return I && I->GetJellyshockCount()>0;})
                        [HumanFishingUI::Icon(EHumanFishingUIArt::Jellyshock,32)]]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(STextBlock).Font(HumanFishingUI::Font(18,true))
                        .ColorAndOpacity_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return I && I->GetJellyshockCount()>0?HumanFishingUI::Text():HumanFishingUI::Muted();})
                        .Text_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FText::Format(LOCTEXT("ShockStock","{0}  [F]"),I?I->GetJellyshockCount():0);})]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(15,0,6,0)
                    [SNew(SBox).IsEnabled_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return I && I->GetVioletJellyshockCount()>0;})
                        [HumanFishingUI::Icon(EHumanFishingUIArt::VioletJellyshock,32)]]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [SNew(STextBlock).Font(HumanFishingUI::Font(18,true))
                        .ColorAndOpacity_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return I && I->GetVioletJellyshockCount()>0?FLinearColor(.85f,.55f,1):HumanFishingUI::Muted();})
                        .Text_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return FText::Format(LOCTEXT("VioletStock","{0}  [G]"),I?I->GetVioletJellyshockCount():0);})]
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(15,0,0,0)
                    [SNew(SBox).Visibility_Lambda([Weak](){const auto* I=Weak.IsValid()?Weak->GetInventory():nullptr;return I && I->HasTidalFins()?EVisibility::Visible:EVisibility::Collapsed;})
                        [SNew(SHorizontalBox)
                            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,5,0)[HumanFishingUI::Icon(EHumanFishingUIArt::TidalFins,30)]
                            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("ShiftHint","[Shift]")).Font(HumanFishingUI::Font(16)).ColorAndOpacity(Teal)]]]]
                +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)
                [SNew(SBox).WidthOverride(180)
                    .Visibility_Lambda([Weak](){const auto* A=Weak.IsValid()?Weak->GetAbilities():nullptr;return A && A->ShowSprintMeter()?EVisibility::Visible:EVisibility::Collapsed;})
                    [SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()
                        [SNew(SBox).HeightOverride(7)[SNew(SProgressBar).FillColorAndOpacity(Teal)
                            .Percent_Lambda([Weak](){const auto* A=Weak.IsValid()?Weak->GetAbilities():nullptr;return TOptional<float>(A?A->GetSprintFraction():0.f);})]]]]]]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20,0,20,155)
        [SNew(SBox).WidthOverride(570)
            .Visibility_Lambda([Weak](){return ActiveReelQTE(Weak.Get())?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
            [SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(.015f,.04f,.065f,.97f)).Padding(22)
                [SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                    [SNew(STextBlock).Font(HumanFishingUI::Font(28,true)).Justification(ETextJustify::Center)
                        .ColorAndOpacity_Lambda([Weak](){return ReelQTEColor(Weak.Get());})
                        .Text_Lambda([Weak](){const auto* Q=ActiveReelQTE(Weak.Get());return Q?Q->Label():FText::GetEmpty();})]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,10,0,12)
                    [SNew(STextBlock).Font(HumanFishingUI::Font(18)).ColorAndOpacity(HumanFishingUI::Cream())
                        .Text_Lambda([Weak](){const auto* Q=ActiveReelQTE(Weak.Get());return Q?Q->Instruction():FText::GetEmpty();})]
                    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
                    [SNew(SReelRhythm,Weak.Get()).Visibility_Lambda([Weak](){const auto* Q=ActiveReelQTE(Weak.Get());return Q && Q->Kind==EHumanFishingQTEKind::Rhythm?EVisibility::HitTestInvisible:EVisibility::Collapsed;})]
                    +SVerticalBox::Slot().AutoHeight()
                    [SNew(SBox).HeightOverride(12)[SNew(SProgressBar)
                        .FillColorAndOpacity_Lambda([Weak](){return ReelQTEColor(Weak.Get());})
                        .Percent_Lambda([Weak](){const auto* Q=ActiveReelQTE(Weak.Get());return TOptional<float>(!Q?0.f:Q->Phase==EHumanFishingQTEPhase::Prepare?1.f:Q->Phase==EHumanFishingQTEPhase::Feedback?(Q->bSucceeded?1.f:0.f):Q->Fraction());})]]]]]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24, 0, 24, 96)
        [
            SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink).Padding(FMargin(20, 12))
            .Visibility_Lambda([Weak]() { return Weak.IsValid() && !Weak->GetTravelPrompt().IsEmpty()
                ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()
                [SNew(STextBlock).Font(HumanFishingUI::Font(20,true)).ColorAndOpacity(Teal)
                    .Justification(ETextJustify::Center).Text_Lambda([Weak](){return Weak.IsValid()?Weak->GetTravelPrompt():FText::GetEmpty();})]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,5,0,0)
                [SNew(SBox).Visibility_Lambda([Weak](){return Weak.IsValid() && Weak->GetTravelUnlockCost()>0?EVisibility::Visible:EVisibility::Collapsed;})
                    [SNew(SHorizontalBox)
                        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
                        [SNew(SOverlay)
                            +SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Weak](){return Weak.IsValid() && Weak->GetTravelUnlockCost()==UHumanFishingInventory::MoonlitRuinsKeyCost?EVisibility::Collapsed:EVisibility::Visible;})[HumanFishingUI::Icon(EHumanFishingUIArt::CoveKey,32)]]
                            +SOverlay::Slot()[SNew(SBox).Visibility_Lambda([Weak](){return Weak.IsValid() && Weak->GetTravelUnlockCost()==UHumanFishingInventory::MoonlitRuinsKeyCost?EVisibility::Visible:EVisibility::Collapsed;})[HumanFishingUI::Icon(EHumanFishingUIArt::MoonKey,32)]]]
                        +SHorizontalBox::Slot().AutoWidth()[HumanFishingUI::Currency(TAttribute<FText>::CreateLambda([Weak](){return FText::AsNumber(Weak.IsValid()?Weak->GetTravelUnlockCost():0);}),20)]]]
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 20, 20, 0)
        [ Toast ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 20, 0, 0)
        [
            SNew(STextBlock).Text(LOCTEXT("AutosaveWarning", "Autosave failed. Open Tab to retry."))
            .ColorAndOpacity(FLinearColor(1.f, .60f, .37f))
            .Visibility_Lambda([Weak]()
            {
                const auto* Save = Weak.IsValid() ? Weak->GetSaveSubsystem() : nullptr;
                return Save && Save->HasSaveError() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
            })
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 56, 0, 0)
        [
            SNew(SBorder).Padding(FMargin(14, 6)).BorderImage(WhiteBrush()).BorderBackgroundColor(Ink)
            .Visibility_Lambda([Weak]()
            {
                return Weak.IsValid() && !Weak->GetAlert().IsEmpty() && !Weak->IsBackpackOpen()
                    ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
            })
            [
                SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
                .ColorAndOpacity(FLinearColor(.96f, .26f, .17f))
                .Text_Lambda([Weak]() { return Weak.IsValid() ? Weak->GetAlert() : FText::GetEmpty(); })
            ]
        ]
        + SOverlay::Slot()
        [ Panel ]
        + SOverlay::Slot()
        [ Ending ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 104, 0, 0)
        [ MakeHumanFishingAchievementBanner(InPlayerUI) ]
    ];
}

#undef LOCTEXT_NAMESPACE
