#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingLineProgression,"HumanFishing.Line.Progression",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingLineProgression::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    const int32 Capacities[]={60,75,90,110,135,165,185,210},Prices[]={12,30,60,100,160,240,360};
    TestEqual(TEXT("Initial line"),I->GetLineCapacity(),60);
    for(int32 Tier=0;Tier<7;++Tier)
    {
        TestEqual(TEXT("Next price"),I->GetLineUpgradeCost(),Prices[Tier]);
        I->SetSeaweed(Prices[Tier]-1);TestFalse(TEXT("Reject insufficient funds"),I->BuyBraidedLine());
        TestEqual(TEXT("Failure preserves funds"),I->GetSeaweed(),Prices[Tier]-1);
        TestEqual(TEXT("Failure preserves tier"),I->GetLineTier(),Tier);
        I->SetSeaweed(Prices[Tier]);TestTrue(TEXT("Buy precisely one level"),I->BuyBraidedLine());
        TestEqual(TEXT("Price charged once"),I->GetSeaweed(),0);
        TestEqual(TEXT("Next tier"),I->GetLineTier(),Tier+1);
        TestEqual(TEXT("Next durability"),I->GetLineCapacity(),Capacities[Tier+1]);
        TestTrue(TEXT("Gameplay multiplier"),FMath::IsNearlyEqual(60.*I->GetLineCapacityMultiplier(),static_cast<double>(Capacities[Tier+1])));
        TestTrue(TEXT("Progress valid"),I->GetProgress().IsValid());
    }
    I->SetSeaweed(1000);TestTrue(TEXT("Max tier"),I->IsLineMaxed());TestEqual(TEXT("Max quote"),I->GetLineUpgradeCost(),0);
    TestFalse(TEXT("Reject purchase at maximum"),I->BuyBraidedLine());TestEqual(TEXT("Maximum keeps funds"),I->GetSeaweed(),1000);
    auto* S=NewObject<UHumanFishingSaveGame>();S->Version=UHumanFishingSaveSubsystem::CurrentSaveVersion;S->Progress=I->GetProgress();TArray<uint8> Bytes;
    TestTrue(TEXT("Serialize upgraded line"),UGameplayStatics::SaveGameToMemory(S,Bytes));
    auto* Restored=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Load upgraded line"),Restored))
    {
        TestEqual(TEXT("Tier retained"),Restored->Progress.GetLineTier(),7);
        Restored->Progress.LineTier=8;TestFalse(TEXT("Reject invalid tier"),Restored->Progress.IsValid());
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingLineMigration,"HumanFishing.Line.Migration",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingLineMigration::RunTest(const FString&)
{
    for(int32 Version=1;Version<=6;++Version)for(bool bOwned:{false,true})
    {
        auto* S=NewObject<UHumanFishingSaveGame>();S->Version=Version;S->Level=UHumanFishingSaveSubsystem::CoveLevel;
        auto& P=S->Progress;P.Seaweed=5000;P.Health=72;P.bHasBraidedLine=bOwned;
        P.bHasHundredDollarBill=Version==1;P.bHasCoveKey=true;P.bHasMoonlitRuinsKey=Version==6;
        P.BackpackTier=Version>=5?4:0;P.NextId=1;P.CaughtTypes.Add(TEXT("Farmer"));
        FHumanFishingCatch C;C.Id=0;C.Type=TEXT("Farmer");C.Cell={0,0};C.Size={2,2};P.Catches.Add(C);
        TestTrue(TEXT("Migrate existing save"),UHumanFishingSaveSubsystem::MigrateSave(S));
        TestEqual(TEXT("v7"),S->Version,UHumanFishingSaveSubsystem::CurrentSaveVersion);TestEqual(TEXT("Legacy line preserved"),P.LineTier,bOwned?1:0);
        TestEqual(TEXT("Retain v6 moon key"),P.bHasMoonlitRuinsKey,Version==6);
        TestEqual(TEXT("Retain seaweed and old compensation"),P.Seaweed,Version==1?5030:5000);
        TestEqual(TEXT("Retain health"),P.Health,72.f);TestTrue(TEXT("Retain Cove access"),P.bHasCoveKey);
        TestEqual(TEXT("Retain placements"),P.Catches[0].Cell,C.Cell);
        if(Version>=5)TestEqual(TEXT("Retain maximum backpack"),P.BackpackTier,4);
        TestTrue(TEXT("Migrated progress valid"),P.IsValid());
        TestFalse(TEXT("Do not migrate twice"),UHumanFishingSaveSubsystem::MigrateSave(S));
        TestEqual(TEXT("Do not compensate twice"),P.Seaweed,Version==1?5030:5000);
    }
    return true;
}
#endif
