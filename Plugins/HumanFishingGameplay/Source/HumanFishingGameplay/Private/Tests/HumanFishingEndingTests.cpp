#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingSaveFields,"HumanFishing.Ending.SaveFields",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEndingSaveFields::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    I->AddPlayTime(90.f);I->AddPlayTime(-5.f);
    TestEqual(TEXT("Only positive time"),I->GetPlaySeconds(),90.);
    auto* Catalog=NewObject<UHumanFishingCatalog>();FHumanFishingCatchType Type;Type.Size=FIntPoint(1,1);Catalog->Types.Add(TEXT("Farmer"),Type);
    I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1));I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1));
    const int32 One=I->RedeemCatch(Catalog,I->GetCatches()[0].Id);const int32 Rest=I->RedeemCatches(Catalog);
    TestTrue(TEXT("Sales paid"),One>0 && Rest>0);TestEqual(TEXT("Sales accumulate"),I->GetSeaweedEarned(),One+Rest);
    I->SetSeaweed(0);TestEqual(TEXT("Spending keeps lifetime sales"),I->GetSeaweedEarned(),One+Rest);
    TestFalse(TEXT("Ending not seen yet"),I->HasSeenEnding());
    I->MarkEndingSeen();TestTrue(TEXT("Ending seen"),I->HasSeenEnding());TestTrue(TEXT("Progress valid"),I->GetProgress().IsValid());

    auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=UHumanFishingSaveSubsystem::CurrentSaveVersion;Save->Progress=I->GetProgress();
    TArray<uint8> Bytes;TestTrue(TEXT("Serialized"),UGameplayStatics::SaveGameToMemory(Save,Bytes));
    const auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Deserialized"),Loaded))return false;
    TestTrue(TEXT("Ending kept"),Loaded->Progress.bEndingSeen);
    TestEqual(TEXT("Time kept"),Loaded->Progress.PlaySeconds,90.);TestEqual(TEXT("Sales kept"),Loaded->Progress.SeaweedEarned,One+Rest);

    FHumanFishingProgress Bad=I->GetProgress();Bad.PlaySeconds=-1.;TestFalse(TEXT("Negative time invalid"),Bad.IsValid());
    Bad=I->GetProgress();Bad.SeaweedEarned=-1;TestFalse(TEXT("Negative sales invalid"),Bad.IsValid());
    TestTrue(TEXT("Older progress defaults are valid"),FHumanFishingProgress().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndingGalleryComplete,"HumanFishing.Ending.GalleryComplete",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEndingGalleryComplete::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    for(int32 N=0;N<UHumanFishingInventory::MaxExhibitCapacity;++N){I->SetSeaweed(I->GetExhibitUpgradeCost());I->BuyExhibitSlot();}
    TestEqual(TEXT("All berths bought"),I->GetExhibitCapacity(),UHumanFishingInventory::MaxExhibitCapacity);
    TestFalse(TEXT("Empty berths do not end the game"),I->IsGalleryComplete());
    for(int32 Slot=0;Slot<UHumanFishingInventory::MaxExhibitCapacity;++Slot)
    {
        TestTrue(TEXT("Catch"),I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1)));
        TestTrue(TEXT("Display"),I->DepositExhibit(I->GetCatches().Last().Id,Slot));
        TestTrue(TEXT("Complete only when the last berth fills"),I->IsGalleryComplete()==(Slot==UHumanFishingInventory::MaxExhibitCapacity-1));
    }
    TestTrue(TEXT("Retrieve one"),I->WithdrawExhibit(3));TestFalse(TEXT("No longer complete"),I->IsGalleryComplete());
    return true;
}
#endif
