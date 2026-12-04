#include "Misc/AutomationTest.h"
#include "HumanFishingQTE.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingAudio.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFClickWindows,"HumanFishing.Update.ClickWindows",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFClickWindows::RunTest(const FString&)
{
    FHumanFishingClickQTE Q;Q.Begin(6,3.);
    TestFalse(TEXT("Prepare clicks do not count"),Q.Click());Q.Advance(.6);
    TestEqual(TEXT("Window opens"),Q.Phase,EHumanFishingQTEPhase::Active);
    for(int32 N=0;N<5;++N){Q.Advance(.1);TestTrue(TEXT("A press counts once"),Q.Click());}
    TestEqual(TEXT("Five is insufficient"),Q.Phase,EHumanFishingQTEPhase::Active);
    TestTrue(TEXT("Sixth click completes"),Q.Click());
    TestFalse(TEXT("Extra clicks are ignored"),Q.Click());
    TestEqual(TEXT("Successful result"),Q.TakeResult(),EHumanFishingQTEResult::Success);
    TestEqual(TEXT("Result is settled once"),Q.TakeResult(),EHumanFishingQTEResult::None);
    Q.Begin(4,2.);Q.Advance(4.);
    TestEqual(TEXT("A long frame cannot drop a timeout"),Q.TakeResult(),EHumanFishingQTEResult::Failure);
    TestEqual(TEXT("Timeout settles once"),Q.TakeResult(),EHumanFishingQTEResult::None);
    Q.Begin(4,2.);Q.Advance(.6);Q.Advance(0.);
    TestEqual(TEXT("Pause preserves time"),Q.Left,2.);
    Q.Advance(2.);TestFalse(TEXT("Deadline rejects late input"),Q.Click());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFOceanCadence,"HumanFishing.Update.OceanCadence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFOceanCadence::RunTest(const FString&)
{
    FHumanFishingOceanThreatState S;S.Clock=100.;S.Start();
    TestEqual(TEXT("First dive schedules grace"),S.NextArrival,145.);
    S.Start();TestEqual(TEXT("Reentry does not restart timer"),S.NextArrival,145.);
    S.Clock=145.;TestTrue(TEXT("First patrol is due"),S.CanArrive());
    FHumanFishingOceanShark A;A.Id=FGuid::NewGuid();A.StunnedUntil=S.Clock+180.;S.Sharks.Add(A);
    FHumanFishingOceanShark B;B.Id=FGuid::NewGuid();S.Sharks.Add(B);
    TestFalse(TEXT("Stunned sharks occupy a population slot"),S.CanArrive());
    TestTrue(TEXT("Lethal hit removes that individual"),S.Defeat(A.Id));
    TestEqual(TEXT("Lethal hit suppresses all arrivals for six minutes"),S.NextArrival,505.);
    S.Clock=200.;TestFalse(TEXT("Duplicate defeat is ignored"),S.Defeat(A.Id));
    TestEqual(TEXT("Duplicate does not extend deadline"),S.NextArrival,505.);
    S.Clock=504.;TestFalse(TEXT("No early replenishment"),S.CanArrive());
    S.Clock=505.;TestTrue(TEXT("Replenishment becomes eligible"),S.CanArrive());
    TestTrue(TEXT("Persistent state validates"),S.IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFUpdateMigration,"HumanFishing.Update.SaveV8",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFUpdateMigration::RunTest(const FString&)
{
    for(int32 Version=1;Version<8;++Version)
    {
        auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=Version;Save->Progress.Seaweed=500;
        Save->Progress.bHasMoonlitRuinsKey=Version>=6;Save->Progress.BackpackTier=Version>=5?3:0;
        TestTrue(TEXT("Legacy slot upgrades"),UHumanFishingSaveSubsystem::MigrateSave(Save));
        TestEqual(TEXT("New version"),Save->Version,UHumanFishingSaveSubsystem::CurrentSaveVersion);
        TestEqual(TEXT("Existing balance retained"),Save->Progress.Seaweed,500);
        TestFalse(TEXT("Legacy ecology begins uninitialized"),Save->Progress.OceanThreat.bStarted);
        TestFalse(TEXT("Migration is not replayed"),UHumanFishingSaveSubsystem::MigrateSave(Save));
    }
    auto* Save=NewObject<UHumanFishingSaveGame>();Save->Version=8;
    auto& S=Save->Progress.OceanThreat;S.Start();S.Clock=80.;S.NextArrival=400.;
    FHumanFishingOceanShark Shark;Shark.Id=FGuid::NewGuid();Shark.StunnedUntil=240.;Shark.Transform.SetLocation(FVector(-1800,1800,-1300));S.Sharks.Add(Shark);
    TArray<uint8> Bytes;TestTrue(TEXT("Serialize ecology"),UGameplayStatics::SaveGameToMemory(Save,Bytes));
    auto* Loaded=Cast<UHumanFishingSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(TestNotNull(TEXT("Deserialize ecology"),Loaded))
    {TestEqual(TEXT("Clock survives travel/reload"),Loaded->Progress.OceanThreat.Clock,80.);
     TestEqual(TEXT("Stun deadline survives"),Loaded->Progress.OceanThreat.Sharks[0].StunnedUntil,240.);
     TestTrue(TEXT("Individual identity survives"),Loaded->Progress.OceanThreat.Sharks[0].Id==Shark.Id);}
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHFUpdateEconomy,"HumanFishing.Update.EconomyAndAudio",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHFUpdateEconomy::RunTest(const FString&)
{
    auto* C=LoadObject<UHumanFishingCatalog>(nullptr,TEXT("/Game/HumanFishing/UI/Backpack/DA_HumanFishingCatalog"));
    if(!TestNotNull(TEXT("Catalog loads"),C))return false;
    const int32 Minimum[]={2,3,5,8,15,36},Maximum[]={2,4,7,10,20,48};
    for(const auto& Pair:C->Types)
    {
        const auto& P=Pair.Value;const int32 R=static_cast<int32>(P.Rarity);
        TestTrue(TEXT("Per-cell price stays in rarity band or Doctor encounter reward"),Pair.Key==TEXT("Elijah")?P.SeaweedPerCellOverride==100:P.SeaweedPerCellOverride>=Minimum[R] && P.SeaweedPerCellOverride<=Maximum[R]);
        FHumanFishingCatch Item;Item.Type=Pair.Key;Item.Size=P.Size;
        const int32 Expected=P.Size.X*P.Size.Y*P.SeaweedPerCellOverride;
        TestEqual(TEXT("Displayed and redeemed value uses cell price"),C->GetCatchSeaweedValue(Item),Expected);
        TestEqual(TEXT("Repeated price queries are stable"),C->GetCatchSeaweedValue(Item),Expected);
        TestTrue(TEXT("Visits are longer"),P.StaySecondsOverride.X>=45. && P.StaySecondsOverride.Y>=P.StaySecondsOverride.X);
    }
    auto* Audio=LoadObject<UHumanFishingAudioCatalog>(nullptr,TEXT("/Game/HumanFishing/Audio/DA_AudioCatalog"));
    if(TestNotNull(TEXT("Audio catalog"),Audio))for(const auto E:{EHumanFishingSFX::QTEStart,EHumanFishingSFX::QTEClick,EHumanFishingSFX::QTESuccess,EHumanFishingSFX::QTEFail,EHumanFishingSFX::SharkArrival})
        TestTrue(TEXT("New semantic cue is mapped"),Audio->Sounds.Contains(E) && Audio->Sounds[E].Variants.Num()>0);
    return true;
}
#endif
