#include "Misc/AutomationTest.h"
#include "HumanFishingDoctorEncounter.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFDoctorRhythm,"HumanFishing.Doctor.Rhythm",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFDoctorRhythm::RunTest(const FString&)
{
    FHumanFishingClickQTE Q;Q.BeginRhythm();TestFalse(TEXT("Prepare ignores clicks"),Q.Click());Q.Advance(.6);
    for(int32 N=0;N<4;++N){Q.Advance(.8);TestTrue(TEXT("Beat center accepts press"),Q.Click());TestFalse(TEXT("Double tap never counts twice"),Q.Click());}
    TestEqual(TEXT("Four correct beats succeed"),Q.TakeResult(),EHumanFishingQTEResult::Success);
    TestEqual(TEXT("Result only once"),Q.TakeResult(),EHumanFishingQTEResult::None);
    Q.BeginRhythm();Q.Advance(.6);Q.Advance(1.05);Q.Advance(.55);Q.Click();Q.Advance(.8);Q.Click();Q.Advance(.8);Q.Click();
    TestEqual(TEXT("One missed beat is allowed"),Q.TakeResult(),EHumanFishingQTEResult::Success);
    Q.BeginRhythm();Q.Advance(.6);Q.Advance(.05);Q.Click();Q.Advance(.05);Q.Click();
    TestEqual(TEXT("Off-beat spam fails"),Q.TakeResult(),EHumanFishingQTEResult::Failure);
    TestEqual(TEXT("Doctor miss costs 45"),Q.FailureCost,45);
    TestTrue(TEXT("Feedback names 45 cost"),Q.Label().ToString().Contains(TEXT("45")));
    Q.BeginRhythm();Q.Advance(.6);Q.Advance(.6);TestTrue(TEXT("Early boundary is inclusive"),Q.Click());
    const double Before=Q.Left;Q.Advance(0.);TestEqual(TEXT("Pause stops rhythm clock"),Q.Left,Before);
    Q.BeginRhythm();Q.Advance(20.);TestEqual(TEXT("Hitch cannot lose failure result"),Q.TakeResult(),EHumanFishingQTEResult::Failure);
    Q.Begin(4,2.);TestEqual(TEXT("Other visitors retain 20 cost"),Q.FailureCost,20);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFDoctorGates,"HumanFishing.Doctor.CheckpointsAndBudget",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFDoctorGates::RunTest(const FString&)
{
    FHumanFishingDoctorEncounter D;FHumanFishingClickQTE Q;const double Marks[]={.2,.4,.55,.7,.85,.95};
    for(int32 N=0;N<6;++N)
    {
        D.bSecondPhase=N>=2;TestEqual(TEXT("Ordered progress checkpoint"),D.Gate(),Marks[N]);D.BeginChallenge(Q);
        TestEqual(TEXT("Every Doctor trial has one 45 penalty"),Q.FailureCost,45);
        TestEqual(TEXT("Rhythm only at 55 and 85 percent"),Q.Kind,(N==2 || N==4)?EHumanFishingQTEKind::Rhythm:EHumanFishingQTEKind::Burst);
        D.Resolve(EHumanFishingQTEResult::Failure);TestEqual(TEXT("Failure retries current checkpoint"),D.Checkpoint,N);
        D.Resolve(EHumanFishingQTEResult::None);TestEqual(TEXT("No duplicate resolution"),D.Checkpoint,N);
        D.Resolve(EHumanFishingQTEResult::Success);
    }
    TestTrue(TEXT("All six must pass"),D.Complete());D.Resolve(EHumanFishingQTEResult::Success);TestEqual(TEXT("Complete state stays bounded"),D.Checkpoint,6);
    // Each relocation accepts a complete route <=10.5m. Budget conservatively
    // counts the whole first route too, rather than assuming a straight halfway.
    TestTrue(TEXT("Max line can cover two routes and a net miss"),2100./120.*9.+45.<UHumanFishingInventory::LineCapacityForTier(7));
    TestTrue(TEXT("Max line can cover single hook and two misses"),2100./160.*9.+90.<UHumanFishingInventory::LineCapacityForTier(7));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFDoctorAppearance,"HumanFishing.Doctor.AppearanceAndMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFDoctorAppearance::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    TestTrue(TEXT("Store second outfit"),I->TryAddCatchWithAppearance(TEXT("Elijah"),{3,3},EHumanFishingCatchAppearance::Ragged));
    const auto Catch=I->GetCatches()[0];I->SetSeaweed(100);I->BuyExhibitSlot();
    TestTrue(TEXT("Exhibit transfer"),I->DepositExhibit(Catch.Id,0));
    TestEqual(TEXT("Exhibit preserves outfit"),I->GetExhibits()[0].Catch.Appearance,EHumanFishingCatchAppearance::Ragged);
    TestTrue(TEXT("Take back"),I->WithdrawExhibit(0));TestTrue(TEXT("ID unchanged"),I->GetCatches()[0].Id==Catch.Id);
    TestTrue(TEXT("Progress validates"),I->GetProgress().IsValid());
    TestFalse(TEXT("Other types reject Doctor outfit"),I->TryAddCatchWithAppearance(TEXT("Farmer"),{1,1},EHumanFishingCatchAppearance::Ragged));
    auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=12;Save->Progress=I->GetProgress();
    TArray<uint8> Bytes;TestTrue(TEXT("Save outfit"),UGameplayStatics::SaveGameToMemory(Save,Bytes));
    auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Load outfit"),Loaded))TestEqual(TEXT("Outfit survives load"),Loaded->Progress.Catches[0].Appearance,EHumanFishingCatchAppearance::Ragged);
    for(int32 Version=1;Version<=11;++Version)
    {
        auto* Old=NewObject<UHumanFishingSaveGame>();Old->Version=Version;Old->Progress=I->GetProgress();Old->Progress.LineTier=4;Old->Progress.BackpackTier=3;
        TestTrue(TEXT("Old slot migrates"),UHumanFishingSaveSubsystem::MigrateSave(Old));
        TestEqual(TEXT("Old catches use original outfit"),Old->Progress.Catches[0].Appearance,EHumanFishingCatchAppearance::Original);
        TestEqual(TEXT("Old capture ID preserved"),Old->Progress.Catches[0].Id,Catch.Id);
        TestTrue(TEXT("Legacy collection progress preserved"),Old->Progress.CaughtTypes.Contains(TEXT("Elijah")));
        TestFalse(TEXT("Migration runs once"),UHumanFishingSaveSubsystem::MigrateSave(Old));
    }
    return true;
}
#endif
