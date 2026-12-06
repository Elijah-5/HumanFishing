#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "HumanFishingClam.h"
#include "HumanFishingOceanThreat.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
using EPhase = EHumanFishingClamPhase;
using EGrab = EHumanFishingClamGrab;

/** A clam with a fixed 2 s closed spell and the default timing: open window 0.9 s, grace 0.1 s, perfect 0.3 s. */
FHumanFishingClamCycle FixedClam()
{
    FHumanFishingClamCycle Cycle;
    Cycle.Timing.MinClosed = Cycle.Timing.MaxClosed = 2.f;
    Cycle.ClosedDuration = 2.f;
    return Cycle;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingClamTimingTest,
    "HumanFishing.Clam.Timing", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingClamTimingTest::RunTest(const FString& Parameters)
{
    FRandomStream Random(7);
    FHumanFishingClamCycle Clam = FixedClam();

    TestEqual(TEXT("Starts closed"), Clam.Phase, EPhase::Closed);
    TestEqual(TEXT("Grabbing a closed clam is early"), Clam.Judge(), EGrab::Early);
    Clam.Advance(1.f, Random);
    TestFalse(TEXT("No warning early in the closed spell"), Clam.IsTrembling());
    Clam.Advance(.5f, Random);
    TestTrue(TEXT("Trembles in the last 0.8 s before opening"), Clam.IsTrembling());
    TestEqual(TEXT("Lid stays shut while trembling"), Clam.GetLidOpen(), 0.f);

    Clam.Advance(.6f, Random);
    TestEqual(TEXT("Opens after the closed spell"), Clam.Phase, EPhase::Opening);
    TestEqual(TEXT("Grabbing as it starts opening is early"), Clam.Judge(), EGrab::Early);
    Clam.Advance(.075f, Random);
    TestEqual(TEXT("Lid is half open halfway through opening"), Clam.GetLidOpen(), .5f, .01f);
    Clam.Advance(.1f, Random);
    TestEqual(TEXT("The end of opening is within the grace period"), Clam.Judge(), EGrab::Good);

    Clam.Advance(.1f, Random);
    TestEqual(TEXT("Fully open"), Clam.Phase, EPhase::Open);
    TestEqual(TEXT("Lid fully open"), Clam.GetLidOpen(), 1.f);
    TestEqual(TEXT("Early in the window is good"), Clam.Judge(), EGrab::Good);
    Clam.Advance(.4f, Random);
    TestEqual(TEXT("The middle of the window is perfect"), Clam.Judge(), EGrab::Perfect);
    Clam.Advance(.3f, Random);
    TestEqual(TEXT("Late in the window is good again"), Clam.Judge(), EGrab::Good);

    Clam.Advance(.2f, Random);
    TestEqual(TEXT("Starts closing"), Clam.Phase, EPhase::Closing);
    TestEqual(TEXT("Just after closing starts is within the grace period"), Clam.Judge(), EGrab::Good);
    Clam.Advance(.1f, Random);
    TestEqual(TEXT("Grabbing while it closes is late"), Clam.Judge(), EGrab::Late);
    Clam.Advance(.2f, Random);
    TestEqual(TEXT("Closes again"), Clam.Phase, EPhase::Closed);
    TestTrue(TEXT("The next closed spell uses the timing range"), FMath::IsNearlyEqual(Clam.ClosedDuration, 2.f));

    // A perfect grab empties the clam, and it can't be grabbed twice.
    FHumanFishingClamCycle Perfect = FixedClam();
    Perfect.Advance(2.35f + .45f, Random);
    TestEqual(TEXT("Grab in the middle of the window"), Perfect.Grab(), EGrab::Perfect);
    TestEqual(TEXT("A collected clam is emptied"), Perfect.Phase, EPhase::Emptied);
    TestEqual(TEXT("An emptied clam can't be grabbed again"), Perfect.Grab(), EGrab::Unavailable);
    TestEqual(TEXT("An emptied clam stays open briefly"), Perfect.GetLidOpen(), 1.f);
    Perfect.Advance(2.f, Random);
    TestEqual(TEXT("Then it closes"), Perfect.GetLidOpen(), 0.f);
    TestEqual(TEXT("And stays emptied"), Perfect.Phase, EPhase::Emptied);

    // A mistimed grab locks the clam shut for a while.
    FHumanFishingClamCycle Early = FixedClam();
    Early.Advance(.5f, Random);
    TestEqual(TEXT("Grabbing early misses"), Early.Grab(), EGrab::Early);
    TestEqual(TEXT("A miss locks the clam"), Early.Phase, EPhase::Locked);
    TestEqual(TEXT("A locked clam can't be grabbed"), Early.Grab(), EGrab::Unavailable);
    Early.Advance(2.9f, Random);
    TestEqual(TEXT("Still locked before 3 s"), Early.Phase, EPhase::Locked);
    Early.Advance(.2f, Random);
    TestEqual(TEXT("Relaxes after 3 s"), Early.Phase, EPhase::Closed);

    FHumanFishingClamCycle Late = FixedClam();
    Late.Advance(2.f + .35f + .9f + .2f, Random);
    TestEqual(TEXT("Grabbing as it shuts misses"), Late.Grab(), EGrab::Late);

    // One long frame crosses several phases without losing time.
    FHumanFishingClamCycle Skip = FixedClam();
    Skip.Advance(2.f + .35f + .5f, Random);
    TestEqual(TEXT("A long frame lands in the right phase"), Skip.Phase, EPhase::Open);
    TestEqual(TEXT("And keeps the leftover time"), Skip.PhaseTime, .5f, .001f);
    Skip.Advance(0.f, Random);
    Skip.Advance(-1.f, Random);
    TestEqual(TEXT("Zero or negative time changes nothing"), Skip.PhaseTime, .5f, .001f);

    // Random closed spells stay within the range.
    FHumanFishingClamCycle Varied;
    for (int32 Round = 0; Round < 50; ++Round)
    {
        Varied.Advance(Varied.ClosedDuration + Varied.Timing.Opening + Varied.Timing.Open + Varied.Timing.Closing + .001f, Random);
        if (Varied.ClosedDuration < Varied.Timing.MinClosed - .001f || Varied.ClosedDuration > Varied.Timing.MaxClosed + .001f)
        {
            AddError(FString::Printf(TEXT("Closed spell of %.2f s is outside 2.5-5 s"), Varied.ClosedDuration));
            break;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingClamRewardTest,
    "HumanFishing.Clam.Reward", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingClamRewardTest::RunTest(const FString& Parameters)
{
    FRandomStream Random(11);
    int32 Lowest = MAX_int32, Highest = MIN_int32;
    for (int32 Roll = 0; Roll < 400; ++Roll)
    {
        const int32 Amount = FHumanFishingClamCycle::RollSeaweed(EGrab::Good, 3, 8, 2.f, Random);
        Lowest = FMath::Min(Lowest, Amount);
        Highest = FMath::Max(Highest, Amount);
        const int32 Perfect = FHumanFishingClamCycle::RollSeaweed(EGrab::Perfect, 3, 8, 2.f, Random);
        if (Perfect < 6 || Perfect > 16 || Perfect % 2 != 0)
        {
            AddError(FString::Printf(TEXT("Perfect grab gave %d seaweed"), Perfect));
            break;
        }
    }
    TestEqual(TEXT("Good grabs give at least 3"), Lowest, 3);
    TestEqual(TEXT("Good grabs give at most 8"), Highest, 8);
    TestEqual(TEXT("Early grabs give nothing"), FHumanFishingClamCycle::RollSeaweed(EGrab::Early, 3, 8, 2.f, Random), 0);
    TestEqual(TEXT("Late grabs give nothing"), FHumanFishingClamCycle::RollSeaweed(EGrab::Late, 3, 8, 2.f, Random), 0);
    TestEqual(TEXT("Unavailable grabs give nothing"), FHumanFishingClamCycle::RollSeaweed(EGrab::Unavailable, 3, 8, 2.f, Random), 0);
    TestEqual(TEXT("A fixed range gives that amount"), FHumanFishingClamCycle::RollSeaweed(EGrab::Good, 5, 5, 2.f, Random), 5);
    const int32 Swapped = FHumanFishingClamCycle::RollSeaweed(EGrab::Good, 8, 3, 2.f, Random);
    TestTrue(TEXT("Swapped limits still give 3 to 8"), Swapped >= 3 && Swapped <= 8);
    TestTrue(TEXT("Negative limits never take seaweed"), FHumanFishingClamCycle::RollSeaweed(EGrab::Good, -5, -1, 2.f, Random) >= 0);
    TestEqual(TEXT("A multiplier below 1 doesn't shrink perfect grabs"), FHumanFishingClamCycle::RollSeaweed(EGrab::Perfect, 4, 4, .5f, Random), 4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingClamPlacementTest,
    "HumanFishing.Clam.Placement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingClamPlacementTest::RunTest(const FString& Parameters)
{
    const FString Previous = GWorld ? GWorld->GetOutermost()->GetName() : FString();
    if (!AutomationOpenMap(TEXT("/Game/HumanFishing/Maps/L_DeepOcean")))
    {
        AddError(TEXT("Could not open L_DeepOcean"));
        return false;
    }
    UWorld* World = GWorld;
    if (!TestTrue(TEXT("The deep ocean is loaded"), World && World->GetMapName().Contains(TEXT("L_DeepOcean"))))
    {
        return false;
    }

    // Fill the ocean the way the spawner does, several times over with different seeds.
    const FBox Bounds = GetDefault<UHumanFishingOceanThreatSubsystem>()->GetSwimBounds();
    const FVector Shop(380.f, 0.f, -1000.f);
    for (int32 Seed = 1; Seed <= 10; ++Seed)
    {
        FRandomStream Random(Seed);
        TArray<FVector> Placed;
        for (int32 Clam = 0; Clam < UHumanFishingClamSubsystem::MaxClams; ++Clam)
        {
            FVector Location, Normal;
            if (!UHumanFishingClamSubsystem::FindClamSpot(World, Bounds, Placed, 1200.f, Random, Location, Normal))
            {
                AddError(FString::Printf(TEXT("Seed %d: no spot for clam %d"), Seed, Clam + 1));
                break;
            }
            for (const FVector& Other : Placed)
            {
                TestTrue(TEXT("Clams are spread out"), FVector::Dist2D(Location, Other) >= 1200.f);
            }
            TestTrue(TEXT("Inside the ocean area"), Location.X >= Bounds.Min.X && Location.X <= Bounds.Max.X
                && Location.Y >= Bounds.Min.Y && Location.Y <= Bounds.Max.Y);
            TestTrue(TEXT("Away from the seaweed stall"), FVector::Dist2D(Location, Shop) >= 1000.f);
            TestTrue(TEXT("On level ground"), Normal.Z >= .85f);
            TestTrue(TEXT("Deep enough to be the seafloor and reachable"), Location.Z <= Bounds.Max.Z - 200.f
                && Location.Z >= Bounds.Min.Z - 300.f);
            FHitResult Below;
            World->LineTraceSingleByObjectType(Below, FVector(Location.X, Location.Y, Bounds.Max.Z),
                FVector(Location.X, Location.Y, Bounds.Min.Z - 600.f), FCollisionObjectQueryParams(ECC_WorldStatic),
                FCollisionQueryParams(SCENE_QUERY_STAT(ClamSpot), false));
            const FString Ground = Below.GetActor() ? Below.GetActor()->GetActorNameOrLabel() : FString(TEXT("nothing"));
            TestTrue(TEXT("Rests on the seafloor, not a prop"), Ground.Contains(TEXT("Seafloor")));
            AddInfo(FString::Printf(TEXT("Seed %d clam %d at %s on %s"), Seed, Clam + 1, *Location.ToCompactString(), *Ground));
            Placed.Add(Location);
        }
    }

    if (Previous.StartsWith(TEXT("/Game/")))
    {
        AutomationOpenMap(Previous);
    }
    return true;
}

#endif
