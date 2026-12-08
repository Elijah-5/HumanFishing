#include "HumanFishingHUD.h"
#include "HumanFishingAchievements.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingUIAction.h"
#include "HumanFishingUIStyle.h"

#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "HumanFishingAchievementWidgets"

namespace
{
class SAchievementsPage : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAchievementsPage){} SLATE_END_ARGS()
    void Construct(const FArguments&,UHumanFishingPlayerUI* InUI)
    {
        UI=InUI;
        auto Rows=SNew(SVerticalBox);
        Rows->AddSlot().AutoHeight().Padding(0,0,0,14)
        [SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(LOCTEXT("Title","ACHIEVEMENTS")).Font(HumanFishingUI::Font(22,true)).ColorAndOpacity(HumanFishingUI::Text())]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [SNew(STextBlock).Font(HumanFishingUI::Font(18,true)).ColorAndOpacity(HumanFishingUI::Gold())
                .Text_Lambda([this](){const auto* I=Inventory();return FText::Format(LOCTEXT("Progress","{0} / {1}"),I?HumanFishingAchievements::CountUnlocked(*I):0,static_cast<int32>(EHumanFishingAchievement::Count));})]];
        for(int32 Index=0;Index<static_cast<int32>(EHumanFishingAchievement::Count);++Index)
        {
            const auto& A=HumanFishingAchievements::Get(static_cast<EHumanFishingAchievement>(Index));const FName Id=A.Id;
            auto Unlocked=[this,Id](){const auto* I=Inventory();return I && I->HasAchievement(Id);};
            Rows->AddSlot().AutoHeight().Padding(0,0,0,8)
            [SNew(SBorder).BorderImage(HumanFishingUI::White()).Padding(FMargin(12,7))
                .BorderBackgroundColor_Lambda([Unlocked](){return Unlocked()?FLinearColor(.10f,.24f,.22f,.95f):HumanFishingUI::Panel();})
                [SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
                    [SNew(SBox).WidthOverride(26)[SNew(STextBlock).Font(HumanFishingUI::Font(20,true)).Justification(ETextJustify::Center)
                        .ColorAndOpacity_Lambda([Unlocked](){return Unlocked()?HumanFishingUI::Gold():HumanFishingUI::Muted();})
                        .Text_Lambda([Unlocked](){return FText::FromString(Unlocked()?TEXT("★"):TEXT("☆"));})]]
                    +SHorizontalBox::Slot().FillWidth(1)
                    [SNew(SVerticalBox)
                        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(A.Name).Font(HumanFishingUI::Font(17,true))
                            .ColorAndOpacity_Lambda([Unlocked](){return Unlocked()?HumanFishingUI::Text():HumanFishingUI::Muted();})]
                        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(A.Description).Font(HumanFishingUI::Font(13))
                            .ColorAndOpacity(HumanFishingUI::Cream()).AutoWrapText(true)]]]];
        }
        Rows->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,4,0,0)
        [SNew(SButton).ButtonStyle(&HumanFishingUI::Button()).Text(LOCTEXT("Replay","Replay ending")).ContentPadding(FMargin(14,5))
            .Visibility_Lambda([this](){const auto* I=Inventory();return I && I->HasSeenEnding()?EVisibility::Visible:EVisibility::Collapsed;})
            .OnClicked_Lambda([this](){return HumanFishingUI::Action(UI.Get(),EHumanFishingSFX::UIConfirm,[this](){if(UI.IsValid())UI->ShowEnding();return FReply::Handled();});})];
        ChildSlot[SNew(SBox).WidthOverride(640).HeightOverride(434)
            [SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(HumanFishingUI::Ink()).Padding(24)[Rows]]];
    }
private:
    const UHumanFishingInventory* Inventory() const{return UI.IsValid()?UI->GetInventory():nullptr;}
    TWeakObjectPtr<UHumanFishingPlayerUI> UI;
};
}

TSharedRef<SWidget> MakeHumanFishingAchievements(UHumanFishingPlayerUI* UI)
{return SNew(SAchievementsPage,UI);}

TSharedRef<SWidget> MakeHumanFishingAchievementBanner(UHumanFishingPlayerUI* UI)
{
    const TWeakObjectPtr<UHumanFishingPlayerUI> Weak(UI);
    auto Current=[Weak](){return Weak.IsValid()?HumanFishingAchievements::Find(Weak->GetAchievementBanner()):nullptr;};
    return SNew(SBorder).BorderImage(HumanFishingUI::White()).BorderBackgroundColor(FLinearColor(.06f,.05f,.02f,.96f)).Padding(FMargin(22,10))
        .Visibility_Lambda([Current](){return Current()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [SNew(STextBlock).Text(LOCTEXT("Unlocked","★  ACHIEVEMENT UNLOCKED  ★")).Font(HumanFishingUI::Font(13,true)).ColorAndOpacity(HumanFishingUI::Gold())]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,4,0,0)
            [SNew(STextBlock).Font(HumanFishingUI::Font(21,true)).ColorAndOpacity(HumanFishingUI::Text())
                .Text_Lambda([Current](){const auto* A=Current();return A?A->Name:FText::GetEmpty();})]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,2,0,0)
            [SNew(STextBlock).Font(HumanFishingUI::Font(14)).ColorAndOpacity(HumanFishingUI::Cream())
                .Text_Lambda([Current](){const auto* A=Current();return A?A->Description:FText::GetEmpty();})]];
}

#undef LOCTEXT_NAMESPACE
