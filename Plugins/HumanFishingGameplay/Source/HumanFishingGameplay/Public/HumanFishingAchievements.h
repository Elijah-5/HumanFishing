#pragma once

#include "CoreMinimal.h"

class UHumanFishingCatalog;
class UHumanFishingInventory;

enum class EHumanFishingAchievement : uint8
{
    FieldGuide,
    Overfishing,
    NetHaul,
    PerfectClam,
    SharkSlayer,
    Doctor,
    Count
};

struct FHumanFishingAchievementInfo
{
    // Saved by name, so reordering the enum never reassigns an unlock.
    FName Id;
    FText Name;
    FText Description;
};

namespace HumanFishingAchievements
{
constexpr int32 OverfishingCaptures = 50;
HUMANFISHINGGAMEPLAY_API const FHumanFishingAchievementInfo& Get(EHumanFishingAchievement Achievement);
HUMANFISHINGGAMEPLAY_API const FHumanFishingAchievementInfo* Find(FName Id);
HUMANFISHINGGAMEPLAY_API int32 CountUnlocked(const UHumanFishingInventory& Inventory);
HUMANFISHINGGAMEPLAY_API bool IsGuideComplete(const UHumanFishingInventory& Inventory, const UHumanFishingCatalog& Catalog);
/** Achievements that follow from saved progress alone, as opposed to a one-off feat. */
HUMANFISHINGGAMEPLAY_API TArray<EHumanFishingAchievement> EarnedFromProgress(const UHumanFishingInventory& Inventory, const UHumanFishingCatalog* Catalog);
/** Unlocks once and queues the HUD banner for the local player. */
HUMANFISHINGGAMEPLAY_API bool Unlock(const UObject* Context, EHumanFishingAchievement Achievement);
HUMANFISHINGGAMEPLAY_API void Evaluate(const UObject* Context, bool bAnnounce = true);
}
