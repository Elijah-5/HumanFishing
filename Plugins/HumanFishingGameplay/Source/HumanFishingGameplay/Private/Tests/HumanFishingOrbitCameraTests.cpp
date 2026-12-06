#if WITH_DEV_AUTOMATION_TESTS

#include "HumanFishingOrbitCamera.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingOrbitCameraInput,
    "HumanFishing.Camera.OrbitInput", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingOrbitCameraInput::RunTest(const FString& Parameters)
{
    using Orbit = FHumanFishingOrbitMath;
    const FRotator Start(-10.f, 30.f, 0.f);

    const FRotator Turned = Orbit::ApplyInput(Start, FVector2D(4.f, 0.f), 2.5f, -70.f, 60.f);
    TestEqual(TEXT("Mouse right turns right"), Turned.Yaw, 40., .01);
    TestEqual(TEXT("Horizontal mouse keeps pitch"), Turned.Pitch, -10., .01);

    const FRotator Raised = Orbit::ApplyInput(Start, FVector2D(0.f, 2.f), 2.5f, -70.f, 60.f);
    TestEqual(TEXT("Mouse up looks up"), Raised.Pitch, -5., .01);
    TestEqual(TEXT("Vertical mouse keeps yaw"), Raised.Yaw, 30., .01);

    TestEqual(TEXT("Pitch stops at the top limit"), Orbit::ApplyInput(Start, FVector2D(0.f, 100.f), 2.5f, -70.f, 60.f).Pitch, 60., .01);
    TestEqual(TEXT("Pitch stops at the bottom limit"), Orbit::ApplyInput(Start, FVector2D(0.f, -100.f), 2.5f, -70.f, 60.f).Pitch, -70., .01);
    TestEqual(TEXT("Swapped limits still clamp"), Orbit::ApplyInput(Start, FVector2D(0.f, 100.f), 2.5f, 60.f, -70.f).Pitch, 60., .01);

    TestEqual(TEXT("Yaw wraps past 180"), Orbit::ApplyInput(FRotator(0.f, 170.f, 0.f), FVector2D(8.f, 0.f), 2.5f, -70.f, 60.f).Yaw, -170., .01);
    FRotator Spun = Start;
    for (int32 Step = 0; Step < 144; ++Step)
    {
        Spun = Orbit::ApplyInput(Spun, FVector2D(1.f, 0.f), 2.5f, -70.f, 60.f);
    }
    TestEqual(TEXT("A full circle returns to the start"), Spun.Yaw, 30., .05);
    TestEqual(TEXT("Roll stays level"), Orbit::ApplyInput(FRotator(0.f, 0.f, 25.f), FVector2D(1.f, 1.f), 2.5f, -70.f, 60.f).Roll, 0.0, .01);
    TestEqual(TEXT("A wound-up pitch is normalized first"), Orbit::ApplyInput(FRotator(350.f, 0.f, 0.f), FVector2D::ZeroVector, 2.5f, -70.f, 60.f).Pitch, -10., .01);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingOrbitCameraReturn,
    "HumanFishing.Camera.OrbitReturn", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingOrbitCameraReturn::RunTest(const FString& Parameters)
{
    using Orbit = FHumanFishingOrbitMath;

    // Behind the fish is yaw -170; the camera is at 170. The short way crosses 180, not 0.
    const FRotator Step = Orbit::StepToward(FRotator(0.f, 170.f, 0.f), FRotator(0.f, -170.f, 0.f), 1.f / 60.f, 8.f);
    TestTrue(TEXT("Returns the short way round"), Step.Yaw > 170.f || Step.Yaw < -170.f);

    FRotator View(40.f, 90.f, 0.f);
    const FRotator Heading(-5.f, -60.f, 0.f);
    TestFalse(TEXT("A swung camera is not settled"), Orbit::IsSettled(View, Heading));
    float Elapsed = 0.f;
    while (!Orbit::IsSettled(View, Heading) && Elapsed < 5.f)
    {
        View = Orbit::StepToward(View, Heading, 1.f / 60.f, 8.f);
        Elapsed += 1.f / 60.f;
    }
    TestTrue(TEXT("The camera settles behind the fish"), Orbit::IsSettled(View, Heading));
    TestTrue(TEXT("Settling takes under a second at the default speed"), Elapsed < 1.f);
    TestTrue(TEXT("Angles that differ by 360 are settled"), Orbit::IsSettled(FRotator(0.f, 180.f, 0.f), FRotator(0.f, -180.f, 0.f)));
    return true;
}

#endif
