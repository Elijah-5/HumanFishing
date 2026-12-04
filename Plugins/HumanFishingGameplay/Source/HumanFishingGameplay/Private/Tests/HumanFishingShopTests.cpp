#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingShopRedemption,
    "HumanFishing.Shop.Redemption", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingShopRedemption::RunTest(const FString& Parameters)
{
    auto* Game = NewObject<UGameInstance>();
    auto* Inventory = NewObject<UHumanFishingInventory>(Game);
    auto* Catalog = NewObject<UHumanFishingCatalog>();
    Catalog->Types.Add(TEXT("Tourist")).Rarity = EHumanFishingRarity::White;
    Catalog->Types.Add(TEXT("Photographer")).Rarity = EHumanFishingRarity::Gold;

    TestEqual(TEXT("Empty redemption"), Inventory->RedeemCatches(Catalog), 0);
    TestTrue(TEXT("Store first catch"), Inventory->TryAddCatch(TEXT("Tourist"), FIntPoint(1, 2)));
    TestTrue(TEXT("Store rare catch"), Inventory->TryAddCatch(TEXT("Photographer"), FIntPoint(3, 2)));
    TestEqual(TEXT("Quote uses rarity cell prices"), Inventory->GetRedemptionValue(Catalog), 94);
    TestEqual(TEXT("Quote does not change backpack"), Inventory->GetCatches().Num(), 2);
    TestEqual(TEXT("Sell all catches"), Inventory->RedeemCatches(Catalog), 94);
    TestEqual(TEXT("Balance"), Inventory->GetSeaweed(), 94);
    TestEqual(TEXT("Backpack emptied"), Inventory->GetCatches().Num(), 0);
    TestEqual(TEXT("Lifetime captures preserved"), Inventory->GetLifetimeCatchCount(), 2);
    TestTrue(TEXT("Field Guide preserved"), Inventory->HasCaughtType(TEXT("Photographer")));
    TestEqual(TEXT("Repeated redemption pays nothing"), Inventory->RedeemCatches(Catalog), 0);
    TestEqual(TEXT("Balance unchanged"), Inventory->GetSeaweed(), 94);

    Inventory->TryAddCatch(TEXT("Tourist"), FIntPoint(1, 2));
    Inventory->TryAddCatch(TEXT("Unknown"), FIntPoint(1, 1));
    TestEqual(TEXT("Unknown profile rejects entire bulk sale"), Inventory->RedeemCatches(Catalog), 0);
    TestEqual(TEXT("Failed bulk sale keeps all catches"), Inventory->GetCatches().Num(), 2);
    TestEqual(TEXT("Missing catalog rejected"), Inventory->RedeemCatches(nullptr), 0);
    TestTrue(TEXT("Progress remains valid"), Inventory->GetProgress().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingFirstShopTrip,
    "HumanFishing.Shop.FirstTrip", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingFirstShopTrip::RunTest(const FString& Parameters)
{
    auto* Game = NewObject<UGameInstance>();
    auto* Catalog = NewObject<UHumanFishingCatalog>();
    Catalog->Types.Add(TEXT("Tourist")).Rarity = EHumanFishingRarity::White;
    for (auto BuyUpgrade : {&UHumanFishingInventory::BuyMudskipper, &UHumanFishingInventory::BuyBraidedLine})
    {
        auto* Inventory = NewObject<UHumanFishingInventory>(Game);
        for (int32 Catch = 0; Catch < 3; ++Catch)
        {
            TestTrue(TEXT("Store a common catch"), Inventory->TryAddCatch(TEXT("Tourist"), FIntPoint(1, 2)));
        }
        TestEqual(TEXT("Three common catches redeem for 12 seaweed"), Inventory->RedeemCatches(Catalog), 12);
        TestTrue(TEXT("First sale funds the chosen upgrade"), (Inventory->*BuyUpgrade)());
        TestEqual(TEXT("First upgrade costs the full sale"), Inventory->GetSeaweed(), 0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingMudskipperPurchase,
    "HumanFishing.Shop.Mudskipper", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHumanFishingMudskipperPurchase::RunTest(const FString& Parameters)
{
    auto* Game = NewObject<UGameInstance>();
    auto* Inventory = NewObject<UHumanFishingInventory>(Game);
    TestFalse(TEXT("New progress has no Mudskipper"), Inventory->HasMudskipper());
    Inventory->SetSeaweed(UHumanFishingInventory::MudskipperCost - 1);
    TestFalse(TEXT("Insufficient funds cannot buy upgrade"), Inventory->BuyMudskipper());
    TestEqual(TEXT("Failed purchase keeps balance"), Inventory->GetSeaweed(), 11);
    TestFalse(TEXT("Failed purchase keeps upgrade locked"), Inventory->HasMudskipper());
    Inventory->SetSeaweed(UHumanFishingInventory::MudskipperCost);
    TestTrue(TEXT("Exact funds buy upgrade"), Inventory->BuyMudskipper());
    TestEqual(TEXT("Purchase deducts price"), Inventory->GetSeaweed(), 0);
    TestTrue(TEXT("Upgrade owned"), Inventory->HasMudskipper());
    Inventory->SetSeaweed(200);
    TestFalse(TEXT("Upgrade cannot be bought twice"), Inventory->BuyMudskipper());
    TestEqual(TEXT("Repeat purchase keeps balance"), Inventory->GetSeaweed(), 200);
    TestTrue(TEXT("Progress remains valid"), Inventory->GetProgress().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingSingleSale,
    "HumanFishing.Shop.SingleSale",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHumanFishingSingleSale::RunTest(const FString& Parameters)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    auto* Catalog=NewObject<UHumanFishingCatalog>();Catalog->Types.Add(TEXT("Tourist")).Rarity=EHumanFishingRarity::White;
    I->TryAddCatch(TEXT("Tourist"),FIntPoint(1,2));I->TryAddCatch(TEXT("Tourist"),FIntPoint(1,2));
    const int32 Id=I->GetCatches()[0].Id;
    TestEqual(TEXT("One selected catch pays its exact value"),I->RedeemCatch(Catalog,Id),4);
    TestEqual(TEXT("Other catch remains"),I->GetCatches().Num(),1);
    TestEqual(TEXT("No duplicate payout"),I->RedeemCatch(Catalog,Id),0);
    TestEqual(TEXT("No unknown catch payout"),I->RedeemCatch(Catalog,MAX_int32),0);
    TestEqual(TEXT("Lifetime count preserved"),I->GetLifetimeCatchCount(),2);
    TestTrue(TEXT("Guide discovery preserved"),I->HasCaughtType(TEXT("Tourist")));
    const int32 Remaining=I->GetCatches()[0].Id;I->SetSeaweed(MAX_int32);
    TestEqual(TEXT("Overflow rejects sale"),I->RedeemCatch(Catalog,Remaining),0);
    TestEqual(TEXT("Overflow keeps catch"),I->GetCatches().Num(),1);
    TestEqual(TEXT("Missing catalog keeps catch"),I->RedeemCatch(nullptr,Remaining),0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingBackpackUpgrade,
    "HumanFishing.Shop.BackpackUpgrade", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHumanFishingBackpackUpgrade::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    TestEqual(TEXT("Initial capacity"),I->GetCapacity(),16);
    TestTrue(TEXT("Fill initial grid"),I->TryAddCatch(TEXT("Tourist"),FIntPoint(4,4)));
    const FIntPoint Strips[]={{1,4},{5,1},{1,5},{6,1}};
    const FIntPoint Cells[]={{4,0},{0,4},{5,0},{0,5}};
    const int32 Costs[]={50,80,120,180}, Capacities[]={20,25,30,36};
    for(int32 Tier=1;Tier<=4;++Tier)
    {
        TestEqual(TEXT("Next price"),I->GetBackpackUpgradeCost(),Costs[Tier-1]);
        I->SetSeaweed(Costs[Tier-1]-1);
        TestFalse(TEXT("Unaffordable upgrade rejected"),I->BuyBackpackUpgrade());
        TestEqual(TEXT("Rejected purchase keeps balance"),I->GetSeaweed(),Costs[Tier-1]-1);
        I->SetSeaweed(Costs[Tier-1]);TestTrue(TEXT("Buy next tier"),I->BuyBackpackUpgrade());
        TestEqual(TEXT("Exact price charged"),I->GetSeaweed(),0);
        TestEqual(TEXT("Capacity follows tier"),I->GetCapacity(),Capacities[Tier-1]);
        TestEqual(TEXT("Tier stored"),I->GetBackpackTier(),Tier);
        TestEqual(TEXT("Existing catch stays in place"),I->GetCatches()[0].Cell,FIntPoint::ZeroValue);
        TestTrue(TEXT("New strip can be occupied"),I->TryAddCatch(TEXT("Tourist"),Strips[Tier-1]));
        TestEqual(TEXT("New catch uses new row/column"),I->GetCatches().Last().Cell,Cells[Tier-1]);
        TestEqual(TEXT("Load fraction uses full current grid"),I->GetLoadFraction(),1.f);
        TestFalse(TEXT("Full grid rejects another catch"),I->TryAddCatch(TEXT("Tourist"),FIntPoint(1,1)));
        TestFalse(TEXT("Right edge is exclusive"),I->CanPlace(FIntPoint(I->GetColumns(),0),FIntPoint(1,1)));
        TestFalse(TEXT("Bottom edge is exclusive"),I->CanPlace(FIntPoint(0,I->GetRows()),FIntPoint(1,1)));
        TestTrue(TEXT("Tier progress remains valid"),I->GetProgress().IsValid());
    }
    I->SetSeaweed(1000);TestTrue(TEXT("Max tier query"),I->IsBackpackMaxed());
    TestFalse(TEXT("Max upgrade rejected"),I->BuyBackpackUpgrade());TestEqual(TEXT("Max purchase preserves funds"),I->GetSeaweed(),1000);
    auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=UHumanFishingSaveSubsystem::CurrentSaveVersion;Save->Progress=I->GetProgress();
    TArray<uint8> Bytes;TestTrue(TEXT("Serialize tier and placements"),UGameplayStatics::SaveGameToMemory(Save,Bytes));
    auto* Restored=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Deserialize tier"),Restored))
    {
        TestEqual(TEXT("36 cells persist"),Restored->Progress.GetColumns()*Restored->Progress.GetRows(),36);
        TestTrue(TEXT("All positions remain valid"),Restored->Progress.IsValid());
        Restored->Progress.BackpackTier=5;TestFalse(TEXT("Invalid tiers rejected"),Restored->Progress.IsValid());
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingBackpackMigration,"HumanFishing.Shop.BackpackMigration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingBackpackMigration::RunTest(const FString&)
{
    for(int32 Version=1;Version<=4;++Version)for(bool bOwned:{false,true})
    {
        auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=Version;Save->Level=UHumanFishingSaveSubsystem::CoveLevel;
        auto& P=Save->Progress;P.bHasBackpackUpgrade=bOwned;P.Seaweed=123;P.Health=72;P.NextId=1;
        P.bHasHundredDollarBill=Version==1;P.CaughtTypes.Add(TEXT("Tourist"));
        FHumanFishingCatch Item;Item.Id=0;Item.Type=TEXT("Tourist");Item.Cell=bOwned?FIntPoint(4,0):FIntPoint(0,0);Item.Size=FIntPoint(1,2);P.Catches.Add(Item);
        TestTrue(TEXT("Old progress validates before migration"),P.IsValid());
        TestTrue(TEXT("Old save migrates"),UHumanFishingSaveSubsystem::MigrateSave(Save));
        TestEqual(TEXT("Current save version stored"),Save->Version,UHumanFishingSaveSubsystem::CurrentSaveVersion);TestEqual(TEXT("Owned expansion retained"),P.GetBackpackTier(),bOwned?1:0);
        TestEqual(TEXT("HP preserved"),P.Health,72.f);TestEqual(TEXT("Placement preserved"),P.Catches[0].Cell,Item.Cell);
        TestEqual(TEXT("Legacy compensation preserved"),P.Seaweed,Version==1?153:123);
        TestTrue(TEXT("Migrated save validates"),P.IsValid());
        TestFalse(TEXT("Migration only once"),UHumanFishingSaveSubsystem::MigrateSave(Save));
        TestEqual(TEXT("No repeated compensation"),P.Seaweed,Version==1?153:123);
    }
    return true;
}

#endif
