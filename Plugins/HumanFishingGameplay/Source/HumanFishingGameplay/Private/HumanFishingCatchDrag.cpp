#include "HumanFishingCatchDrag.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingUIStyle.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<FCatchDrag> FCatchDrag::New(int32 InId,FVector2D InOffset,const FGeometry& Geometry,UHumanFishingPlayerUI* UI,int32 FromSlot)
{
    auto D=MakeShared<FCatchDrag>();D->Id=InId;D->SourceSlot=FromSlot;D->Offset=InOffset;D->GridGeometry=Geometry;D->PlayerUI=UI;
    D->bShop=UI->IsShopOpen();D->bGallery=UI->IsGalleryOpen();D->Margin=D->bShop?0.f:58.f;
    if(auto Catch=D->GetCatch();Catch.IsSet())if(const auto* P=UI->GetCatalog()->Types.Find(Catch->Type))
    {D->Name=P->DisplayName;if(auto* Portrait=UI->GetCatalog()->GetCatchPortrait(Catch.GetValue())){D->Portrait.SetResourceObject(Portrait);D->Portrait.SetImageSize(FVector2D(Portrait->GetSizeX(),Portrait->GetSizeY()));}}
    D->Construct();return D;
}
TOptional<FHumanFishingCatch> FCatchDrag::GetCatch() const
{
    const auto* I=PlayerUI.IsValid()?PlayerUI->GetInventory():nullptr;if(!I)return {};
    if(SourceSlot==INDEX_NONE){if(const auto* C=I->FindCatch(Id))return *C;}
    else for(const auto& E:I->GetExhibits())if(E.Slot==SourceSlot && E.Catch.Id==Id)return E.Catch;
    return {};
}
TSharedPtr<SWidget> FCatchDrag::GetDefaultDecorator() const
{
    return SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(HumanFishingUI::Panel()).Padding(8)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(80).HeightOverride(90)
                [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(&Portrait)]]]
            +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Name).Font(HumanFishingUI::Font(13,true)).ColorAndOpacity(HumanFishingUI::Cream())]];
}
