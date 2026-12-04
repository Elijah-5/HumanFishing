#include "Misc/AutomationTest.h"
#include "HumanFishingInventory.h"
#include "HumanFishingSave.h"
#include "HumanFishingBeachCrowd.h"
#include "Engine/GameInstance.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingMoonEconomy,"HumanFishing.Moon.EconomyAndMigration",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingMoonEconomy::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();auto* I=NewObject<UHumanFishingInventory>(Game);
    I->SetSeaweed(179);TestFalse(TEXT("Cannot buy below 180"),I->BuyMoonlitRuinsKey());
    I->SetSeaweed(250);TestTrue(TEXT("Buy moon key"),I->BuyMoonlitRuinsKey());
    TestEqual(TEXT("Charge exactly 180"),I->GetSeaweed(),70);TestTrue(TEXT("Unlock stored"),I->HasMoonlitRuinsKey());
    TestFalse(TEXT("No repeat purchase"),I->BuyMoonlitRuinsKey());TestEqual(TEXT("No repeat charge"),I->GetSeaweed(),70);
    for(int32 Version=1;Version<=5;++Version)
    {
        auto* S=NewObject<UHumanFishingSaveGame>();S->Version=Version;S->Level=UHumanFishingSaveSubsystem::CoveLevel;
        auto& P=S->Progress;P.Seaweed=210;P.Health=71;P.bHasCoveKey=true;P.bHasBackpackUpgrade=true;
        P.BackpackTier=Version==5?4:0;P.NextId=1;P.CaughtTypes.Add(TEXT("Farmer"));
        FHumanFishingCatch Catch;Catch.Id=0;Catch.Type=TEXT("Farmer");Catch.Size={1,1};Catch.Cell=Version==5?FIntPoint(5,5):FIntPoint(4,3);P.Catches.Add(Catch);
        TestTrue(TEXT("Old save validates"),P.IsValid());TestTrue(TEXT("Old version migrates"),UHumanFishingSaveSubsystem::MigrateSave(S));
        TestEqual(TEXT("v5 tier preserved"),P.BackpackTier,Version==5?4:1);
        TestEqual(TEXT("Coordinates preserved"),P.Catches[0].Cell,Catch.Cell);TestEqual(TEXT("Balance preserved"),P.Seaweed,210);
        TestEqual(TEXT("Health preserved"),P.Health,71.f);TestTrue(TEXT("Cove key preserved"),P.bHasCoveKey);
        TestFalse(TEXT("New key starts locked"),P.bHasMoonlitRuinsKey);TestTrue(TEXT("Migrated save validates"),P.IsValid());
        TestFalse(TEXT("Migration once only"),UHumanFishingSaveSubsystem::MigrateSave(S));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingFirstDoctorBoost,"HumanFishing.Moon.FirstDoctorCollectionAssist",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingFirstDoctorBoost::RunTest(const FString&)
{
    TMap<FName,FHumanFishingCatchType> Types;
    for(const FName Name:{FName(TEXT("Farmer")),FName(TEXT("TideOracle")),FName(TEXT("Elijah"))})Types.Add(Name,FHumanFishingCatchType{});
    TSet<FName> Caught{FName(TEXT("Farmer")),FName(TEXT("TideOracle"))};
    using Crowd=AHumanFishingBeachCrowd;
    TestTrue(TEXT("All other profiles unlock Moon assist"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    TestFalse(TEXT("No assist on original Shore"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("Shore")));
    TestFalse(TEXT("No assist in Scenic Cove"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("ScenicCove")));
    Caught.Remove(TEXT("Farmer"));Caught.Add(TEXT("RemovedLegacyProfile"));
    TestFalse(TEXT("Raw collection count cannot replace missing profile"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    Caught.Add(TEXT("Farmer"));Caught.Add(TEXT("Elijah"));
    TestFalse(TEXT("First successful catch permanently ends assist"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    Caught.Remove(TEXT("Elijah"));Types.Add(TEXT("FutureVisitor"),FHumanFishingCatchType{});
    TestFalse(TEXT("New catalog members must also be discovered"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    Caught.Add(TEXT("FutureVisitor"));TestTrue(TEXT("No hardcoded roster count"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    Types.Remove(TEXT("Elijah"));TestFalse(TEXT("Missing Doctor catalog entry fails closed"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    Types.Reset();TestFalse(TEXT("Empty catalog has no boost"),Crowd::IsFirstDoctorBoostActive(Types,Caught,TEXT("MoonlitRuins")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingMoonPopulation,"HumanFishing.Moon.EligibilityAndPhases",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingMoonPopulation::RunTest(const FString&)
{
    FHumanFishingCatchType T;T.RequiredCatches=6;T.bUniquePerSession=true;
    using Crowd=AHumanFishingBeachCrowd;
    TestFalse(TEXT("Cove keeps capture gate"),Crowd::IsTypeEligible(T,TEXT("ScenicCove"),0,false,false,false,false));
    TestTrue(TEXT("Moon admits red immediately"),Crowd::IsTypeEligible(T,TEXT("MoonlitRuins"),0,true,true,false,false));
    TestTrue(TEXT("Moon allows recapture"),Crowd::IsTypeEligible(T,TEXT("MoonlitRuins"),0,true,true,true,false));
    TestFalse(TEXT("One special visitor at a time"),Crowd::IsTypeEligible(T,TEXT("MoonlitRuins"),99,true,true,true,true));
    TestFalse(TEXT("Cove keeps uniqueness"),Crowd::IsTypeEligible(T,TEXT("ScenicCove"),99,false,false,true,false));
    T.SpawnRegions={TEXT("MoonlitRuins")};T.bUniquePerSession=false;T.RequiredCatches=0;
    TestFalse(TEXT("Exclusive cannot roll on shore"),Crowd::IsTypeEligible(T,TEXT("Shore"),99,false,false,false,false));
    TestFalse(TEXT("Exclusive cannot roll in cove"),Crowd::IsTypeEligible(T,TEXT("ScenicCove"),99,false,false,false,false));
    TestTrue(TEXT("Exclusive joins normal rarity pool"),Crowd::IsTypeEligible(T,TEXT("MoonlitRuins"),0,true,true,false,false));
    TestEqual(TEXT("Reel phase"),Crowd::MoonPhase(2.39),0);TestEqual(TEXT("Warning phase"),Crowd::MoonPhase(2.4),1);
    TestEqual(TEXT("Rest phase"),Crowd::MoonPhase(3.),2);TestEqual(TEXT("Cycle rest end"),Crowd::MoonPhase(4.19),2);
    TestEqual(TEXT("Next cycle"),Crowd::MoonPhase(4.2),0);
    return true;
}
