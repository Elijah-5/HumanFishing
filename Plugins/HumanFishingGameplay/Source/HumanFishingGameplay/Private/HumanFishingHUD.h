#pragma once

#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class UHumanFishingPlayerUI;
class FDragDropEvent;
TSharedRef<SWidget> MakeHumanFishingLifeguardMarker(UHumanFishingPlayerUI* UI);
TSharedRef<SWidget> MakeHumanFishingNavigationCue(UHumanFishingPlayerUI* UI);
TSharedRef<SWidget> MakeHumanFishingSharkWarning(UHumanFishingPlayerUI* UI);
/** Shared hit geometry and transient side targets for shop sell / confirmed discard. */
FReply HandleHumanFishingOutsideDrop(UHumanFishingPlayerUI* UI,const FGeometry& Geometry,
    const FDragDropEvent& Event,TFunction<void(int32)> RequestDiscard);
int32 PaintHumanFishingDropTargets(UHumanFishingPlayerUI* UI,const FGeometry& Geometry,
    FSlateWindowElementList& Out,int32 Layer);
/** Shared live inventory, including purchased expansion, selection and drag behavior. */
TSharedRef<SWidget> MakeHumanFishingBackpack(UHumanFishingPlayerUI* UI,TFunction<void(int32)> OnSelected);
TSharedRef<SWidget> MakeHumanFishingAchievements(UHumanFishingPlayerUI* UI);
TSharedRef<SWidget> MakeHumanFishingAchievementBanner(UHumanFishingPlayerUI* UI);
TSharedRef<SWidget> MakeHumanFishingEnding(UHumanFishingPlayerUI* UI);

class SHumanFishingHUD : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHumanFishingHUD) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& Arguments, UHumanFishingPlayerUI* InPlayerUI);
    TSharedPtr<SWidget> GetPausePanel() const { return PausePanel; }
    TSharedPtr<SWidget> GetEndingPanel() const { return EndingPanel; }
    void ResetPausePage() { ResetPage.ExecuteIfBound(); }
    void ShowAudioPage() { AudioPage.ExecuteIfBound(); }

private:
    struct FBaitReadout
    {
        FSlateBrush Portrait;
        FText Text;
    };

    TArray<FBaitReadout> BaitReadouts;
    TSharedPtr<SWidget> PausePanel;
    TSharedPtr<SWidget> EndingPanel;
    FSimpleDelegate ResetPage;
    FSimpleDelegate AudioPage;
};
