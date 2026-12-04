#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGalleryTransactions,"HumanFishing.Gallery.Transactions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGalleryTransactions::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    const int32 Prices[]={20,25,40,65,100,145,200,265,340,425,520,625};int32 Total=0;
    for(int32 N=0;N<12;++N)
    {
        TestEqual(TEXT("Next berth quote"),I->GetExhibitUpgradeCost(),Prices[N]);
        I->SetSeaweed(Prices[N]-1);TestFalse(TEXT("Insufficient balance rejected"),I->BuyExhibitSlot());TestEqual(TEXT("No capacity gained"),I->GetExhibitCapacity(),N);
        I->SetSeaweed(Prices[N]);TestTrue(TEXT("One berth purchased"),I->BuyExhibitSlot());TestEqual(TEXT("Exact charge"),I->GetSeaweed(),0);Total+=Prices[N];
    }
    TestEqual(TEXT("Total upgrade curve"),Total,2770);I->SetSeaweed(100);TestFalse(TEXT("Maximum cannot charge again"),I->BuyExhibitSlot());TestEqual(TEXT("Funds retained"),I->GetSeaweed(),100);
    TestTrue(TEXT("Catch added"),I->TryAddCatch(TEXT("Farmer"),FIntPoint(4,4)));const int32 Original=I->GetCatches()[0].Id;
    TestTrue(TEXT("Deposit original catch"),I->DepositExhibit(Original,0));TestFalse(TEXT("Duplicate deposit rejected"),I->DepositExhibit(Original,1));
    TestEqual(TEXT("Storage preserves capture count"),I->GetLifetimeCatchCount(),1);TestTrue(TEXT("Backpack cells released"),I->GetCatches().IsEmpty());
    TestTrue(TEXT("Fill backpack"),I->TryAddCatch(TEXT("Worker"),FIntPoint(4,4)));const int32 Filler=I->GetCatches()[0].Id;
    TestFalse(TEXT("Full backpack cannot retrieve"),I->WithdrawExhibit(0));TestEqual(TEXT("Stored identity survives failed retrieval"),I->GetExhibits()[0].Catch.Id,Original);
    TestTrue(TEXT("Move into an empty berth"),I->MoveExhibit(0,4));TestFalse(TEXT("Invalid destination rejected"),I->MoveExhibit(4,12));
    TestTrue(TEXT("Remove filler only"),I->TryDiscardCatch(Filler));TestTrue(TEXT("Retrieve original"),I->WithdrawExhibit(4));
    TestEqual(TEXT("Identity retained"),I->GetCatches()[0].Id,Original);TestEqual(TEXT("Retrieval adds no captures"),I->GetLifetimeCatchCount(),2);
    TestTrue(TEXT("Store again"),I->DepositExhibit(Original,1));TestFalse(TEXT("Backpack discard cannot touch displays"),I->TryDiscardCatch(Original));
    auto* Catalog=NewObject<UHumanFishingCatalog>();FHumanFishingCatchType Type;Type.Size=FIntPoint(4,4);Catalog->Types.Add(TEXT("Farmer"),Type);
    TestEqual(TEXT("Sell-all excludes exhibits"),I->RedeemCatches(Catalog),0);FHumanFishingCatch Stolen;
    TestFalse(TEXT("Shark cannot steal a display"),I->StealMostValuableCatch(Catalog,Stolen));TestTrue(TEXT("Progress valid"),I->GetProgress().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGallerySave,"HumanFishing.Gallery.SaveV10",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FGallerySave::RunTest(const FString&)
{
    for(int32 V=1;V<=9;++V)
    {
        auto* S=NewObject<UHumanFishingSaveGame>();S->Version=V;S->Level=UHumanFishingSaveSubsystem::OceanLevel;
        S->Progress.Seaweed=400;S->Progress.bHasBraidedLine=true;S->Progress.LineTier=V>=7?5:0;
        S->Progress.bHasMoonlitRuinsKey=V>=6;
        TestTrue(TEXT("Legacy migration"),UHumanFishingSaveSubsystem::MigrateSave(S));TestEqual(TEXT("Current version"),S->Version,UHumanFishingSaveSubsystem::CurrentSaveVersion);
        TestEqual(TEXT("Line tier preserved"),S->Progress.GetLineTier(),V>=7?5:1);TestEqual(TEXT("No free displays"),S->Progress.ExhibitCapacity,0);
        TestEqual(TEXT("Money preserved"),S->Progress.Seaweed,400);TestTrue(TEXT("Migration is valid"),S->Progress.IsValid());
    }
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);I->SetSeaweed(1000);I->BuyExhibitSlot();
    I->TryAddCatch(TEXT("TideOracle"),FIntPoint(3,3));I->DepositExhibit(I->GetCatches()[0].Id,0);
    auto* S=NewObject<UHumanFishingSaveGame>();S->Version=UHumanFishingSaveSubsystem::CurrentSaveVersion;S->Progress=I->GetProgress();TArray<uint8> Bytes;
    TestTrue(TEXT("Serialize displays"),UGameplayStatics::SaveGameToMemory(S,Bytes));auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Reload displays"),Loaded))
    {
        TestTrue(TEXT("Reload valid"),Loaded->Progress.IsValid());TestEqual(TEXT("Stored ID retained"),Loaded->Progress.Exhibits[0].Catch.Id,0);
        Loaded->Progress.Catches.Add(Loaded->Progress.Exhibits[0].Catch);TestFalse(TEXT("Reject duplicated ID across containers"),Loaded->Progress.IsValid());
    }
    return true;
}
#endif
