#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HumanFishingAchievements.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAchievementTable,"HumanFishing.Achievements.Table",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAchievementTable::RunTest(const FString&)
{
    TSet<FName> Ids;
    for(int32 Index=0;Index<static_cast<int32>(EHumanFishingAchievement::Count);++Index)
    {
        const auto& A=HumanFishingAchievements::Get(static_cast<EHumanFishingAchievement>(Index));
        TestFalse(TEXT("Id set"),A.Id.IsNone());TestFalse(TEXT("Id unique"),Ids.Contains(A.Id));Ids.Add(A.Id);
        TestFalse(TEXT("Named"),A.Name.IsEmpty());TestFalse(TEXT("Described"),A.Description.IsEmpty());
        TestTrue(TEXT("Find by saved id"),HumanFishingAchievements::Find(A.Id)==&A);
    }
    TestEqual(TEXT("Six achievements"),Ids.Num(),6);
    TestNull(TEXT("Unknown id"),HumanFishingAchievements::Find(TEXT("Missing")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAchievementProgress,"HumanFishing.Achievements.Progress",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAchievementProgress::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    auto* Catalog=NewObject<UHumanFishingCatalog>();FHumanFishingCatchType Type;Type.Size=FIntPoint(1,1);
    Catalog->Types.Add(TEXT("Farmer"),Type);Catalog->Types.Add(TEXT("Elijah"),Type);
    auto Has=[&](EHumanFishingAchievement A){return HumanFishingAchievements::EarnedFromProgress(*I,Catalog).Contains(A);};
    TestFalse(TEXT("Empty catalog never completes"),HumanFishingAchievements::IsGuideComplete(*I,*NewObject<UHumanFishingCatalog>()));
    TestTrue(TEXT("Farmer"),I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1)));
    TestFalse(TEXT("Guide incomplete"),Has(EHumanFishingAchievement::FieldGuide));TestFalse(TEXT("No Doctor yet"),Has(EHumanFishingAchievement::Doctor));
    TestTrue(TEXT("Doctor"),I->TryAddCatch(TEXT("Elijah"),FIntPoint(1,1)));
    TestTrue(TEXT("Guide complete"),Has(EHumanFishingAchievement::FieldGuide));TestTrue(TEXT("Doctor caught"),Has(EHumanFishingAchievement::Doctor));
    TestFalse(TEXT("Two captures are not overfishing"),Has(EHumanFishingAchievement::Overfishing));
    for(int32 N=0;N<HumanFishingAchievements::OverfishingCaptures;++N){I->TryAddCatch(TEXT("Farmer"),FIntPoint(1,1));I->TryDiscardCatch(I->GetCatches().Last().Id);}
    TestTrue(TEXT("Lifetime captures count after discards"),Has(EHumanFishingAchievement::Overfishing));
    TestFalse(TEXT("Feats are not inferred from progress"),Has(EHumanFishingAchievement::NetHaul));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAchievementSave,"HumanFishing.Achievements.Save",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAchievementSave::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    TestTrue(TEXT("First unlock"),I->UnlockAchievement(TEXT("NetHaul")));TestFalse(TEXT("Second unlock ignored"),I->UnlockAchievement(TEXT("NetHaul")));
    TestFalse(TEXT("None rejected"),I->UnlockAchievement(NAME_None));TestTrue(TEXT("Unknown ids are not counted"),I->UnlockAchievement(TEXT("Retired")));
    TestEqual(TEXT("Counted"),HumanFishingAchievements::CountUnlocked(*I),1);TestTrue(TEXT("Progress valid"),I->GetProgress().IsValid());

    auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=UHumanFishingSaveSubsystem::CurrentSaveVersion;Save->Progress=I->GetProgress();
    TArray<uint8> Bytes;TestTrue(TEXT("Serialized"),UGameplayStatics::SaveGameToMemory(Save,Bytes));
    const auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Deserialized"),Loaded))return false;
    TestTrue(TEXT("Achievement kept"),Loaded->Progress.Achievements.Contains(TEXT("NetHaul")));

    FHumanFishingProgress Bad=I->GetProgress();Bad.Achievements.Add(NAME_None);TestFalse(TEXT("Empty achievement invalid"),Bad.IsValid());
    TestTrue(TEXT("Older progress defaults are valid"),FHumanFishingProgress().IsValid());
    return true;
}
#endif
