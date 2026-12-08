#pragma once

#include "CoreMinimal.h"

class UHumanFishingGalleryMenu;

namespace HumanFishingEnding
{
/** Closes the conservatory on the next frame once its last berth is filled; the player UI then plays the ending. */
HUMANFISHINGGAMEPLAY_API void CheckGallery(UHumanFishingGalleryMenu* Menu);
}
