#include "HumanFishingEnding.h"
#include "HumanFishingAchievements.h"
#include "HumanFishingGallery.h"
#include "HumanFishingHUD.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingUIStyle.h"

#include "Containers/Ticker.h"
#include "InputCoreTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "HumanFishingEnding"

void HumanFishingEnding::CheckGallery(UHumanFishingGalleryMenu* Menu)
{
    const auto* UI=Menu?Menu->GetPlayerUI():nullptr;const auto* Inventory=UI?UI->GetInventory():nullptr;
    if(!Inventory || Inventory->HasSeenEnding() || !Inventory->IsGalleryComplete())return;
    // The menu pauses the world, so world timers would never fire; closing inside its own click/drop is also unsafe.
    const TWeakObjectPtr<UHumanFishingGalleryMenu> Weak(Menu);
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak](float)
    {if(Weak.IsValid())Weak->CloseGallery();return false;}));
}

namespace
{
using FWeakUI = TWeakObjectPtr<UHumanFishingPlayerUI>;

const UHumanFishingInventory* InventoryOf(const FWeakUI& UI)
{return UI.IsValid()?UI->GetInventory():nullptr;}

class SEndingPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SEndingPanel){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI)
    {
        UI=InUI;
        auto Stats=SNew(SVerticalBox);
        auto Row=[&Stats](FText Label,TAttribute<FText> Value)
        {
            Stats->AddSlot().AutoHeight().Padding(0,3)
            [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(Label).Font(HumanFishingUI::Font(18)).ColorAndOpacity(HumanFishingUI::Muted())]
                +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(Value).Font(HumanFishingUI::Font(18,true)).ColorAndOpacity(HumanFishingUI::Text())]];
        };
        const FWeakUI Weak=UI;
        Row(LOCTEXT("StatTime","Time at sea"),TAttribute<FText>::CreateLambda([Weak]()
        {const auto* I=InventoryOf(Weak);const int64 Minutes=I?static_cast<int64>(I->GetPlaySeconds()/60.):0;return FText::Format(LOCTEXT("PlayTime","{0}h {1}m"),Minutes/60,Minutes%60);}));
        Row(LOCTEXT("StatCaught","Humans caught"),TAttribute<FText>::CreateLambda([Weak]()
        {const auto* I=InventoryOf(Weak);return FText::AsNumber(I?I->GetLifetimeCatchCount():0);}));
        Row(LOCTEXT("StatGuide","Field Guide"),TAttribute<FText>::CreateLambda([Weak]()
        {
            const auto* I=InventoryOf(Weak);const auto* Catalog=Weak.IsValid()?Weak->GetCatalog():nullptr;
            int32 Found=0;if(I && Catalog)for(const auto& Pair:Catalog->Types)Found+=I->HasCaughtType(Pair.Key)?1:0;
            return FText::Format(LOCTEXT("GuideProgress","{0} / {1}"),Found,Catalog?Catalog->Types.Num():0);
        }));
        Row(LOCTEXT("StatSeaweed","Seaweed from sales"),TAttribute<FText>::CreateLambda([Weak]()
        {const auto* I=InventoryOf(Weak);return FText::AsNumber(I?I->GetSeaweedEarned():0);}));
        Row(LOCTEXT("StatAchievements","Achievements"),TAttribute<FText>::CreateLambda([Weak]()
        {const auto* I=InventoryOf(Weak);return FText::Format(LOCTEXT("AchievementProgress","{0} / {1}"),I?HumanFishingAchievements::CountUnlocked(*I):0,static_cast<int32>(EHumanFishingAchievement::Count));}));
        ChildSlot
        [SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(FLinearColor(.003f,.01f,.018f,.94f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [SNew(SBox).WidthOverride(760)
                    [SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [SNew(STextBlock).Text(LOCTEXT("Kicker","THE PEARL CONSERVATORY IS FULL")).Font(HumanFishingUI::Font(16,true)).ColorAndOpacity(HumanFishingUI::Teal())]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8,0,18)
                        [SNew(STextBlock).Text(LOCTEXT("Headline","The Tide Has Turned")).Font(HumanFishingUI::Font(40,true)).ColorAndOpacity(HumanFishingUI::Gold())]
                        +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,24)
                        [SNew(STextBlock).Font(HumanFishingUI::Font(17)).ColorAndOpacity(HumanFishingUI::Cream()).AutoWrapText(true).Justification(ETextJustify::Center)
                            .Text(LOCTEXT("Story","Twelve humans now rest behind pearl glass, and the whole reef swims by to stare at them, the way they once stared at us.\nUp on the shore, the beach is a little quieter than it used to be.\nPerhaps that is what overfishing always looks like, from the other side of the net."))]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [SNew(SBox).WidthOverride(420)
                            [SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(HumanFishingUI::Panel()).Padding(FMargin(20,12))[Stats]]]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,24,0,4)
                        [SNew(STextBlock).Text(LOCTEXT("CreditsTitle","A game by Team 8")).Font(HumanFishingUI::Font(15,true)).ColorAndOpacity(HumanFishingUI::Text())]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [SNew(STextBlock).Text(LOCTEXT("CreditsNames","Jingyang Lin  ·  Rafay Junaid  ·  Haiyue Liu  ·  Taylor Ninesling")).Font(HumanFishingUI::Font(14)).ColorAndOpacity(HumanFishingUI::Muted())]
                        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,26,0,0)
                        [SNew(SButton).ButtonStyle(&HumanFishingUI::PrimaryButton()).ContentPadding(FMargin(28,10))
                            .OnClicked(this,&SEndingPanel::Continue)
                            [SNew(STextBlock).Text(LOCTEXT("Continue","Keep Fishing")).Font(HumanFishingUI::Font(20,true)).ColorAndOpacity(HumanFishingUI::Ink())]]
                    ]]]];
    }
    virtual bool SupportsKeyboardFocus() const override{return true;}
    virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        if(Event.GetKey()==EKeys::Escape || Event.GetKey()==EKeys::Enter)return Event.IsRepeat()?FReply::Handled():Continue();
        return FReply::Unhandled();
    }
private:
    FReply Continue(){if(UI.IsValid())UI->CloseEnding();return FReply::Handled();}
    FWeakUI UI;
};
}

TSharedRef<SWidget> MakeHumanFishingEnding(UHumanFishingPlayerUI* UI)
{return SNew(SEndingPanel,UI);}

#undef LOCTEXT_NAMESPACE
