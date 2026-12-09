#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingLifeguard.h"

namespace
{
using ELifeguardState = EHumanFishingLifeguardState;
using ELifeguardEvent = EHumanFishingLifeguardEvent;

FHumanFishingLifeguardSenses GuardSenses(bool bFishSeen, bool bReelSeen = false, float Delta = 1.f)
{
    FHumanFishingLifeguardSenses S;
    S.bFishSeen = bFishSeen;
    S.bReelSeen = bReelSeen;
    S.DeltaSeconds = Delta;
    return S;
}

ELifeguardEvent RunGuard(FHumanFishingLifeguardBrain& Brain, const FHumanFishingLifeguardSenses& S, int32 Ticks)
{
    ELifeguardEvent Last = ELifeguardEvent::None;
    for (int32 Tick = 0; Tick < Ticks; ++Tick)
    {
        const ELifeguardEvent Event = Brain.Advance(S);
        if (Event != ELifeguardEvent::None) Last = Event;
    }
    return Last;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLifeguardAlert, "HumanFishing.Lifeguard.Alert",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLifeguardAlert::RunTest(const FString&)
{
    FHumanFishingLifeguardBrain Brain;
    TestTrue(TEXT("Nothing in sight"), RunGuard(Brain, GuardSenses(false), 3) == ELifeguardEvent::None && Brain.State == ELifeguardState::Patrol);
    TestTrue(TEXT("Seeing the fish raises the alarm"), Brain.Advance(GuardSenses(true)) == ELifeguardEvent::Spotted);
    TestTrue(TEXT("Alert"), Brain.State == ELifeguardState::Alert);
    TestTrue(TEXT("Keeps searching for a while after losing sight"),
        RunGuard(Brain, GuardSenses(false), 4) == ELifeguardEvent::None && Brain.State == ELifeguardState::Alert);
    TestTrue(TEXT("Seeing the fish again restarts the search"), Brain.Advance(GuardSenses(true)) == ELifeguardEvent::None);
    TestEqual(TEXT("Full search time"), Brain.SearchLeft, FHumanFishingLifeguardBrain::SearchSeconds);
    TestTrue(TEXT("Still searching after four seconds"), RunGuard(Brain, GuardSenses(false), 4) == ELifeguardEvent::None);
    TestTrue(TEXT("Gives up after five seconds out of sight"), Brain.Advance(GuardSenses(false)) == ELifeguardEvent::Lost);
    TestTrue(TEXT("Back on patrol"), Brain.State == ELifeguardState::Patrol);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLifeguardRescue, "HumanFishing.Lifeguard.Rescue",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLifeguardRescue::RunTest(const FString&)
{
    FHumanFishingLifeguardBrain Patrolling;
    TestTrue(TEXT("A reeled visitor passing by on patrol is freed at once"),
        Patrolling.Advance(GuardSenses(false, true)) == ELifeguardEvent::Rescued);
    TestTrue(TEXT("Cooldown"), Patrolling.State == ELifeguardState::Cooldown);

    FHumanFishingLifeguardBrain Alerted;
    Alerted.Advance(GuardSenses(true));
    TestTrue(TEXT("A reeled visitor in sight is freed during an alert too"),
        Alerted.Advance(GuardSenses(true, true)) == ELifeguardEvent::Rescued);
    TestTrue(TEXT("Cooldown ignores the fish and the next reel"),
        RunGuard(Alerted, GuardSenses(true, true), 4) == ELifeguardEvent::None && Alerted.State == ELifeguardState::Cooldown);
    RunGuard(Alerted, GuardSenses(false), 1);
    TestTrue(TEXT("Patrol resumes after the cooldown"), Alerted.State == ELifeguardState::Patrol);
    TestTrue(TEXT("And can rescue again"), Alerted.Advance(GuardSenses(false, true)) == ELifeguardEvent::Rescued);

    FHumanFishingLifeguardBrain Unseen;
    TestTrue(TEXT("A reel out of sight is safe however long it lasts"),
        RunGuard(Unseen, GuardSenses(false, false), 30) == ELifeguardEvent::None && Unseen.State == ELifeguardState::Patrol);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLifeguardRegions, "HumanFishing.Lifeguard.Regions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLifeguardRegions::RunTest(const FString&)
{
    TestTrue(TEXT("Scenic Cove"), AHumanFishingLifeguard::PatrolsRegion(TEXT("ScenicCove")));
    TestTrue(TEXT("Moonlit Ruins"), AHumanFishingLifeguard::PatrolsRegion(TEXT("MoonlitRuins")));
    TestFalse(TEXT("The original shore stays simple"), AHumanFishingLifeguard::PatrolsRegion(TEXT("Shore")));
    TestEqual(TEXT("Scenic Cove sight"), AHumanFishingLifeguard::SightRadiusFor(TEXT("ScenicCove")), 280.f);
    TestEqual(TEXT("Moonlit Ruins sight"), AHumanFishingLifeguard::SightRadiusFor(TEXT("MoonlitRuins")), 300.f);
    TestEqual(TEXT("Summoned elsewhere uses the default"), AHumanFishingLifeguard::SightRadiusFor(TEXT("Shore")), 250.f);
    return true;
}
#endif
