#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFNetPurchases,"HumanFishing.Merge.NetPurchase",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFNetPurchases::RunTest(const FString&)
{
    auto* I=NewObject<UHumanFishingInventory>(NewObject<UGameInstance>());
    I->SetSeaweed(11);TestFalse(TEXT("Insufficient funds"),I->BuyNet());TestFalse(TEXT("Still unowned"),I->HasNet());
    I->SetSeaweed(100);TestTrue(TEXT("One permanent purchase"),I->BuyNet());TestEqual(TEXT("Exact price"),I->GetSeaweed(),88);
    TestFalse(TEXT("No repeated charge"),I->BuyNet());TestEqual(TEXT("Balance unchanged"),I->GetSeaweed(),88);
    I->EquipNet();TestEqual(TEXT("Purchased Net is selectable"),I->GetSelectedBait(),EHumanFishingBait::Net);
    TestTrue(TEXT("Reusable net reserves without consuming stock"),I->ReserveSelectedBait());I->CommitHookedBait();I->FinishBaitUse(false);
    TestTrue(TEXT("Net remains owned"),I->HasNet());I->ToggleBait();TestEqual(TEXT("Cycle returns to Dollar"),I->GetSelectedBait(),EHumanFishingBait::Dollar);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFMergeMigration,"HumanFishing.Merge.DualHistoryMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFMergeMigration::RunTest(const FString&)
{
    for(int32 Version:{5,6})
    {
        auto* S=NewObject<UHumanFishingSaveGame>();S->Version=Version;
        auto& P=S->Progress;P.bHasCastNet_DEPRECATED=Version==5;P.bHasNet=Version==6;
        P.bHasBackpackUpgrade=true;P.bHasBraidedLine=true;P.Seaweed=123;P.NextId=1;P.CaughtTypes.Add(TEXT("Worker"));
        FHumanFishingCatch C;C.Id=0;C.Type=TEXT("Worker");C.Cell=FIntPoint(4,1);C.Size=FIntPoint(1,2);P.Catches.Add(C);
        TestTrue(TEXT("Both legacy histories migrate"),UHumanFishingSaveSubsystem::MigrateSave(S));
        TestTrue(TEXT("Remote net purchase survives"),P.bHasNet);TestEqual(TEXT("Remote fifth column survives"),P.GetColumns(),5);
        TestEqual(TEXT("Legacy line retained"),P.GetLineTier(),1);TestEqual(TEXT("Placement retained"),P.Catches[0].Cell,C.Cell);
        TestTrue(TEXT("Migrated remote progress valid"),P.IsValid());TestEqual(TEXT("No unrelated compensation"),P.Seaweed,123);
        TestFalse(TEXT("Migration runs only once"),UHumanFishingSaveSubsystem::MigrateSave(S));
    }
    auto* I=NewObject<UHumanFishingInventory>(NewObject<UGameInstance>());I->SetSeaweed(10000);
    while(!I->IsBackpackMaxed())I->BuyBackpackUpgrade();while(!I->IsLineMaxed())I->BuyBraidedLine();
    I->BuyExhibitSlot();I->TryAddCatch(TEXT("TideOracle"),FIntPoint(3,3));const int32 Id=I->GetCatches()[0].Id;I->DepositExhibit(Id,0);
    I->BuyCoveKey();I->BuyMoonlitRuinsKey();
    auto* S=NewObject<UHumanFishingSaveGame>();S->Version=10;S->Progress=I->GetProgress();
    S->Progress.bTutorialEnabled=true;S->Progress.TutorialSeen.Add(TEXT("Cast"));S->Progress.OceanThreat.Clock=123.;
    const int32 Money=S->Progress.Seaweed;
    TestTrue(TEXT("Local v10 upgrades"),UHumanFishingSaveSubsystem::MigrateSave(S));
    TestEqual(TEXT("All line tiers preserved"),S->Progress.GetLineTier(),7);TestEqual(TEXT("36-cell backpack retained"),S->Progress.GetColumns()*S->Progress.GetRows(),36);
    TestEqual(TEXT("Stored person retains ID"),S->Progress.Exhibits[0].Catch.Id,Id);
    TestTrue(TEXT("Both keys retained"),S->Progress.bHasCoveKey && S->Progress.bHasMoonlitRuinsKey);
    TestTrue(TEXT("Tutorial choice retained"),S->Progress.bTutorialEnabled && S->Progress.TutorialSeen.Contains(TEXT("Cast")));
    TestEqual(TEXT("Shark clock retained"),S->Progress.OceanThreat.Clock,123.);TestEqual(TEXT("Funds retained"),S->Progress.Seaweed,Money);
    TestFalse(TEXT("No free Net for local saves"),S->Progress.bHasNet);
    TArray<uint8> Bytes;TestTrue(TEXT("Serialize merged save"),UGameplayStatics::SaveGameToMemory(S,Bytes));
    auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Deserialize v11"),Loaded))TestTrue(TEXT("Round trip validates"),Loaded->Progress.IsValid());
    return true;
}
#endif
