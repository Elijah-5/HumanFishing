#pragma once
#include "Input/DragAndDrop.h"
#include "Layout/Geometry.h"
#include "HumanFishingInventory.h"
#include "Styling/SlateBrush.h"
class UHumanFishingPlayerUI;

/** One identity-preserving drag across the inventory and conservatory. */
class FCatchDrag:public FDragDropOperation
{
public:
    DRAG_DROP_OPERATOR_TYPE(FCatchDrag,FDragDropOperation)
    static TSharedRef<FCatchDrag> New(int32 Id,FVector2D Offset,const FGeometry& Geometry,UHumanFishingPlayerUI* UI,int32 FromSlot=INDEX_NONE);
    TOptional<FHumanFishingCatch> GetCatch() const;
    virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
    int32 Id=INDEX_NONE,SourceSlot=INDEX_NONE;
    FVector2D Offset;
    FGeometry GridGeometry;
    TWeakObjectPtr<UHumanFishingPlayerUI> PlayerUI;
    bool bShop=false,bGallery=false,bSettled=false;
    float Margin=0;
    FSlateRect SideRect(int32 Side) const
    {const auto S=GridGeometry.GetLocalSize();const float X=Side<0?-Margin-72:S.X+Margin;return FSlateRect(X,0,X+72,S.Y);}
    bool IsSide(FVector2D Screen) const
    {const auto P=GridGeometry.AbsoluteToLocal(Screen);return SideRect(-1).ContainsPoint(P)||SideRect(1).ContainsPoint(P);}
private:
    FSlateBrush Portrait;
    FText Name;
};
