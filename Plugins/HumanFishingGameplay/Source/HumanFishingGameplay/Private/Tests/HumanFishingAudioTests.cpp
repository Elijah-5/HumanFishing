#include "Misc/AutomationTest.h"
#include "HumanFishingAudio.h"
#include "Engine/GameInstance.h"
#include "Sound/SoundWave.h"
#include "HumanFishingUIAction.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingAudioGates,"HumanFishing.Audio.Gates",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingAudioGates::RunTest(const FString&)
{
    FHumanFishingAudioGate Gate;
    TestFalse(TEXT("Inactive warning is silent"),Gate.Advance(false));
    TestTrue(TEXT("Entering a warning plays once"),Gate.Advance(true));
    TestFalse(TEXT("Repeated ticks do not repeat the warning"),Gate.Advance(true));
    TestFalse(TEXT("Recovery only rearms the warning"),Gate.Advance(false));
    TestTrue(TEXT("A later warning can play again"),Gate.Advance(true));
    TestFalse(TEXT("Rapid inputs are throttled"),FHumanFishingAudioGate::CanPlay(10.04,10.,.08f));
    TestTrue(TEXT("Input after cooldown is accepted"),FHumanFishingAudioGate::CanPlay(10.1,10.,.08f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingAudioVolumes,"HumanFishing.Audio.Volumes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingAudioVolumes::RunTest(const FString&)
{
    auto* Game=NewObject<UGameInstance>();
    auto* Audio=NewObject<UHumanFishingAudioSubsystem>(Game);
    TestEqual(TEXT("Master default"),Audio->GetVolume(EHumanFishingAudioBus::Master),.8f);
    TestEqual(TEXT("Effects default"),Audio->GetVolume(EHumanFishingAudioBus::Effects),1.f);
    TestEqual(TEXT("Ambience default"),Audio->GetVolume(EHumanFishingAudioBus::Ambience),.35f);
    Audio->SetVolume(EHumanFishingAudioBus::Master,-1);
    Audio->SetVolume(EHumanFishingAudioBus::Effects,2);
    TestEqual(TEXT("Master clamps to mute"),Audio->GetVolume(EHumanFishingAudioBus::Master),0.f);
    TestEqual(TEXT("Effects clamps to one"),Audio->GetVolume(EHumanFishingAudioBus::Effects),1.f);
    TestEqual(TEXT("Independent ambience retained"),Audio->GetVolume(EHumanFishingAudioBus::Ambience),.35f);
    Audio->StopWorldAudio();TestEqual(TEXT("Cleanup removes all loops"),Audio->GetActiveLoopCount(),0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingAudioAssets,"HumanFishing.Audio.Catalog",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingAudioAssets::RunTest(const FString&)
{
    auto* Catalog=LoadObject<UHumanFishingAudioCatalog>(nullptr,TEXT("/Game/HumanFishing/Audio/DA_AudioCatalog.DA_AudioCatalog"));
    if(!TestNotNull(TEXT("Audio catalog is present"),Catalog))return false;
    for(uint8 I=0;I<=static_cast<uint8>(EHumanFishingSFX::SharkArrival);++I)
    {
        const auto Event=static_cast<EHumanFishingSFX>(I);const auto* Entry=Catalog->Sounds.Find(Event);
        if(!TestNotNull(TEXT("Every event is mapped"),Entry))return false;
        TestTrue(TEXT("Event contains at least one variation"),Entry->Variants.Num()>0);
        for(const auto& Variant:Entry->Variants)TestNotNull(TEXT("Audio reference resolves"),Variant.Get());
        const bool bLoop=Event==EHumanFishingSFX::Reel || Event==EHumanFishingSFX::Sprint || Entry->bAmbience;
        for(const auto& Variant:Entry->Variants)if(auto* Wave=Cast<USoundWave>(Variant.Get()))
            TestEqual(TEXT("Looping agrees with event type"),Wave->bLooping,bLoop);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHumanFishingCatchAudio,"HumanFishing.Audio.CatchAndActions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHumanFishingCatchAudio::RunTest(const FString&)
{
    TSet<EHumanFishingSFX> Events;
    for(uint8 Rarity=0;Rarity<6;++Rarity)Events.Add(UHumanFishingAudioSubsystem::CatchEvent(static_cast<EHumanFishingRarity>(Rarity)));
    TestEqual(TEXT("Each rarity has its own event"),Events.Num(),6);
    TestTrue(TEXT("Gold celebration"),Events.Contains(EHumanFishingSFX::CatchGold));
    TestTrue(TEXT("Red celebration"),Events.Contains(EHumanFishingSFX::CatchRed));
    int32 Calls=0;
    HumanFishingUI::Action(nullptr,EHumanFishingSFX::Select,[&](){++Calls;return FReply::Handled();});
    HumanFishingUI::ResultAction(nullptr,EHumanFishingSFX::Purchase,[&](){++Calls;return true;});
    HumanFishingUI::ResultAction(nullptr,EHumanFishingSFX::Purchase,[&](){++Calls;return false;});
    TestEqual(TEXT("Each wrapped action executes exactly once"),Calls,3);
    return true;
}

#endif
