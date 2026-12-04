#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFTutorialProgress,"HumanFishing.Onboarding.Progress",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFTutorialProgress::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    TestTrue(TEXT("Fresh games enable contextual tips"),I->GetProgress().bTutorialEnabled);
    I->SetSeaweed(777);I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1));const auto Original=I->GetCatches()[0];
    I->MarkTutorialTip(TEXT("Cast"));I->MarkTutorialTip(TEXT("Cast"));I->MarkTutorialStep(TEXT("Captured"));
    TestEqual(TEXT("A tip is recorded only once"),I->GetProgress().TutorialSeen.Num(),1);
    I->SetTutorialEnabled(false);TestTrue(TEXT("Disabling retains completed tips"),I->GetProgress().TutorialSeen.Contains(TEXT("Cast")));
    I->SetTutorialEnabled(true,true);TestTrue(TEXT("Restart clears tutorial state only"),I->GetProgress().TutorialSeen.IsEmpty() && I->GetProgress().TutorialSteps.IsEmpty());
    TestEqual(TEXT("Restart retains money"),I->GetSeaweed(),777);TestEqual(TEXT("Restart retains catch identity"),I->GetCatches()[0].Id,Original.Id);
    for(int32 V=1;V<10;++V)
    {auto* S=NewObject<UHumanFishingSaveGame>();S->Version=V;S->Progress.Seaweed=777;
     TestTrue(TEXT("Old save migrates"),UHumanFishingSaveSubsystem::MigrateSave(S));TestFalse(TEXT("Existing players are not interrupted"),S->Progress.bTutorialEnabled);
     S->Progress.bTutorialEnabled=true;S->Progress.TutorialSeen.Add(TEXT("Cast"));TestFalse(TEXT("Migration is not replayed"),UHumanFishingSaveSubsystem::MigrateSave(S));TestTrue(TEXT("Later opt-in survives"),S->Progress.bTutorialEnabled);}
    auto* S=NewObject<UHumanFishingSaveGame>();S->Progress=I->GetProgress();S->Progress.TutorialSeen.Add(TEXT("QTE"));S->Progress.TutorialSteps.Add(TEXT("Sold"));TArray<uint8> Bytes;
    TestTrue(TEXT("Tutorial state serializes"),UGameplayStatics::SaveGameToMemory(S,Bytes));auto* L=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    TestTrue(TEXT("Completed tips and objectives survive reload"),L && L->Progress.TutorialSeen.Contains(TEXT("QTE")) && L->Progress.TutorialSteps.Contains(TEXT("Sold")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFGalleryDrag,"HumanFishing.Onboarding.DragTransactions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFGalleryDrag::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);I->SetSeaweed(1000);I->BuyExhibitSlot();I->BuyExhibitSlot();
    I->TryAddCatch(TEXT("Farmer"),FIntPoint(2,2));const int32 A=I->GetCatches()[0].Id;I->DepositExhibit(A,0);
    I->TryAddCatch(TEXT("Worker"),FIntPoint(2,2));const int32 B=I->GetCatches()[0].Id;I->DepositExhibit(B,1);
    TestTrue(TEXT("Occupied berths swap"),I->MoveExhibit(0,1));
    TestEqual(TEXT("Swap preserves first identity"),I->GetExhibits()[0].Catch.Id,A);TestEqual(TEXT("Swap changes first slot"),I->GetExhibits()[0].Slot,1);
    TestFalse(TEXT("Out-of-grid retrieval is atomic"),I->WithdrawExhibitToCell(1,FIntPoint(3,3)));TestEqual(TEXT("Failed retrieval keeps both people"),I->GetExhibits().Num(),2);
    TestTrue(TEXT("Retrieval honors the requested cells"),I->WithdrawExhibitToCell(1,FIntPoint(2,2)));TestEqual(TEXT("Exact cell retained"),I->GetCatches()[0].Cell,FIntPoint(2,2));
    TestFalse(TEXT("Duplicate drop cannot retrieve twice"),I->WithdrawExhibitToCell(1,FIntPoint(0,0)));
    TestFalse(TEXT("Occupied backpack region cannot evict a catch"),I->WithdrawExhibitToCell(0,FIntPoint(2,2)));
    TestEqual(TEXT("Transfers do not increase captures"),I->GetLifetimeCatchCount(),2);TestTrue(TEXT("Cross-container identity is valid"),I->GetProgress().IsValid());
    return true;
}
#endif
