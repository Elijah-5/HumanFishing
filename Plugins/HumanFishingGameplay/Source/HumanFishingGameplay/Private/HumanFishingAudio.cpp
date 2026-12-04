#include "HumanFishingAudio.h"
#include "HumanFishingPlayerUI.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "UObject/UnrealType.h"

namespace {const TCHAR* AudioSection=TEXT("HumanFishing.Audio");}
UHumanFishingAudioSubsystem* UHumanFishingAudioSubsystem::Get(const UObject* Context)
{
    auto* Game=Context?UGameplayStatics::GetGameInstance(Context):nullptr;
    return Game?Game->GetSubsystem<UHumanFishingAudioSubsystem>():nullptr;
}
void UHumanFishingAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Catalog=LoadObject<UHumanFishingAudioCatalog>(nullptr,TEXT("/Game/HumanFishing/Audio/DA_AudioCatalog.DA_AudioCatalog"));
    if(GConfig)
    {
        GConfig->GetFloat(AudioSection,TEXT("Master"),Master,GGameUserSettingsIni);
        GConfig->GetFloat(AudioSection,TEXT("Effects"),Effects,GGameUserSettingsIni);
        GConfig->GetFloat(AudioSection,TEXT("Ambience"),Ambience,GGameUserSettingsIni);
    }
    Master=FMath::Clamp(Master,0.f,1.f);Effects=FMath::Clamp(Effects,0.f,1.f);Ambience=FMath::Clamp(Ambience,0.f,1.f);
    Attenuation=NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate=true;Attenuation->Attenuation.bSpatialize=true;
    Attenuation->Attenuation.AttenuationShape=EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents=FVector(150.f);
    Attenuation->Attenuation.FalloffDistance=3350.f;
    Concurrency=NewObject<USoundConcurrency>(this);
    Concurrency->Concurrency.MaxCount=12;
    Concurrency->Concurrency.ResolutionRule=EMaxConcurrentResolutionRule::StopOldest;
    CleanupHandle=FWorldDelegates::OnWorldCleanup.AddWeakLambda(this,[this](UWorld* World,bool,bool)
    {if(AudioWorld.Get()==World)StopWorldAudio(true);});
}
void UHumanFishingAudioSubsystem::Deinitialize()
{
    SaveVolumes();StopWorldAudio();FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);Super::Deinitialize();
}
float UHumanFishingAudioSubsystem::Gain(const FHumanFishingSoundEntry& Entry) const
{return Entry.Gain*Master*(Entry.bAmbience?Ambience:Effects)*
    (Entry.bAmbience?FMath::Min(bMenu?.2f:1.f,bDuckingCelebration?.35f:1.f):1.f);}
bool UHumanFishingAudioSubsystem::Play(EHumanFishingSFX Event,const FVector& Location)
{
    LastSpawned.Reset();
    const auto* Entry=Catalog?Catalog->Sounds.Find(Event):nullptr;
    UWorld* World=GetGameInstance()->GetWorld();
    if(!Entry || Entry->Variants.IsEmpty() || !World || !World->IsGameWorld())return false;
    if(AudioWorld.IsValid() && AudioWorld.Get()!=World)StopWorldAudio(true);
    AudioWorld=World;
    const double Now=FPlatformTime::Seconds();
    const double* Last=LastPlayed.Find(Event);
    if(Last && !FHumanFishingAudioGate::CanPlay(Now,*Last,Entry->MinInterval))return false;
    LastPlayed.Add(Event,Now);
    auto* Sound=Entry->Variants[FMath::RandRange(0,Entry->Variants.Num()-1)].Get();
    if(!Sound)return false;
    UAudioComponent* Component=Entry->bSpatial?
        UGameplayStatics::SpawnSoundAtLocation(World,Sound,Location,FRotator::ZeroRotator,Gain(*Entry),FMath::FRandRange(.97f,1.03f),0,Attenuation,Concurrency,true):
        UGameplayStatics::CreateSound2D(World,Sound,Gain(*Entry),1.f,0,Concurrency,Entry->bUI,true);
    if(Component)
    {
        Component->bIsUISound=Entry->bUI;
        Component->bShouldRemainActiveIfDropped=false;
        if(!Entry->bSpatial)Component->Play();
        Shots.RemoveAll([](const auto& Shot){return !Shot.Value.IsValid();});
        Shots.Emplace(Event,Component);
        LastSpawned=Component;
    }
    ++Played.FindOrAdd(Event);
    return true;
}
EHumanFishingSFX UHumanFishingAudioSubsystem::CatchEvent(EHumanFishingRarity Rarity)
{
    const int32 Index=FMath::Clamp(static_cast<int32>(Rarity),0,5);
    return static_cast<EHumanFishingSFX>(static_cast<int32>(EHumanFishingSFX::CatchWhite)+Index);
}
bool UHumanFishingAudioSubsystem::PlayCatch(EHumanFishingRarity Rarity)
{
    const auto Event=CatchEvent(Rarity);
    const bool bRare=Event==EHumanFishingSFX::CatchGold || Event==EHumanFishingSFX::CatchRed;
    if(bRare && Celebration.IsValid())Celebration->FadeOut(.08f,0.f);
    if(!Play(Event))return false;
    if(bRare)
    {
        Celebration=LastSpawned;
        bDuckingCelebration=Celebration.IsValid();RefreshVolumes();
    }
    return true;
}
void UHumanFishingAudioSubsystem::SetLoop(EHumanFishingSFX Event,bool bActive)
{
    auto* Entry=Catalog?Catalog->Sounds.Find(Event):nullptr;
    if(!Entry || Entry->Variants.IsEmpty())return;
    auto* Existing=Loops.Find(Event);
    if(!bActive)
    {if(Existing && Existing->IsValid()){Retiring.Emplace(Event,Existing->Get());Existing->Get()->FadeOut(.12f,0.f);}Loops.Remove(Event);return;}
    if(Existing && Existing->IsValid())return;
    UWorld* World=GetGameInstance()->GetWorld();if(!World || !World->IsGameWorld())return;
    AudioWorld=World;
    auto* Component=UGameplayStatics::CreateSound2D(World,Entry->Variants[0],Gain(*Entry),1.f,0,nullptr,false,true);
    if(Component)
    {
        Component->bIsUISound=Entry->bAmbience;
        Component->FadeIn(Entry->bAmbience?.75f:.06f,1.f);Loops.Add(Event,Component);
    }
}
void UHumanFishingAudioSubsystem::UpdatePlayer(const UObject* Context,bool bUnderwater,bool bMenuOpen)
{
    Retiring.RemoveAll([](const auto& Pair){return !Pair.Value.IsValid();});
    if(bDuckingCelebration && (!Celebration.IsValid() || !Celebration->IsPlaying()))
    {bDuckingCelebration=false;RefreshVolumes();}
    if(AudioWorld.IsValid() && AudioWorld.Get()!=Context->GetWorld())StopWorldAudio(true);
    AudioWorld=Context->GetWorld();
    if(bMenu!=bMenuOpen)
    {
        bMenu=bMenuOpen;
        if(bMenu){SetLoop(EHumanFishingSFX::Reel,false);SetLoop(EHumanFishingSFX::Sprint,false);}
        RefreshVolumes();
    }
    if(!bHadWaterState || bWasUnderwater!=bUnderwater)
    {
        if(bHadWaterState)Play(bUnderwater?EHumanFishingSFX::WaterEnter:EHumanFishingSFX::WaterExit);
        bWasUnderwater=bUnderwater;bHadWaterState=true;
        const auto Incoming=bUnderwater?EHumanFishingSFX::UnderwaterAmbience:EHumanFishingSFX::BeachAmbience;
        const auto Outgoing=bUnderwater?EHumanFishingSFX::BeachAmbience:EHumanFishingSFX::UnderwaterAmbience;
        if(auto* Previous=Loops.Find(Outgoing))if(Previous->IsValid())
        {Retiring.Emplace(Outgoing,Previous->Get());Previous->Get()->FadeOut(.75f,0.f);}
        Loops.Remove(Outgoing);SetLoop(Incoming,true);
    }
}
void UHumanFishingAudioSubsystem::StopWorldAudio(bool bPreserveUI)
{
    for(auto& Pair:Loops)if(Pair.Value.IsValid())Pair.Value->Stop();
    for(auto& Shot:Shots)if(Shot.Value.IsValid() && !(bPreserveUI && Shot.Value->bIsUISound))Shot.Value->Stop();
    for(auto& Pair:Retiring)if(Pair.Value.IsValid())Pair.Value->Stop();
    Loops.Empty();Shots.RemoveAll([bPreserveUI](const auto& Shot){return !bPreserveUI || !Shot.Value.IsValid() || !Shot.Value->bIsUISound;});
    Retiring.Empty();LastPlayed.Empty();AudioWorld.Reset();bHadWaterState=false;bMenu=false;
    Celebration.Reset();bDuckingCelebration=false;
    FishingPhase=INDEX_NONE;bLowLine=false;PreviousDurability=0;
}
int32 UHumanFishingAudioSubsystem::GetActiveLoopCount() const
{int32 Count=0;for(const auto& Pair:Loops)if(Pair.Value.IsValid() && Pair.Value->IsPlaying())++Count;return Count;}
float UHumanFishingAudioSubsystem::GetVolume(EHumanFishingAudioBus Bus) const
{return Bus==EHumanFishingAudioBus::Master?Master:Bus==EHumanFishingAudioBus::Effects?Effects:Ambience;}
void UHumanFishingAudioSubsystem::SetVolume(EHumanFishingAudioBus Bus,float Value)
{
    Value=FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,1.f):0.f;
    if(Bus==EHumanFishingAudioBus::Master)Master=Value;else if(Bus==EHumanFishingAudioBus::Effects)Effects=Value;else Ambience=Value;
    RefreshVolumes();
}
void UHumanFishingAudioSubsystem::RefreshVolumes()
{
    if(!Catalog)return;
    for(auto& Pair:Loops)if(Pair.Value.IsValid())if(const auto* Entry=Catalog->Sounds.Find(Pair.Key))Pair.Value->SetVolumeMultiplier(Gain(*Entry));
    for(auto& Shot:Shots)if(Shot.Value.IsValid())if(const auto* Entry=Catalog->Sounds.Find(Shot.Key))Shot.Value->SetVolumeMultiplier(Gain(*Entry));
    for(auto& Pair:Retiring)if(Pair.Value.IsValid())if(const auto* Entry=Catalog->Sounds.Find(Pair.Key))Pair.Value->SetVolumeMultiplier(Gain(*Entry));
}
void UHumanFishingAudioSubsystem::SaveVolumes()
{
    if(!GConfig)return;
    GConfig->SetFloat(AudioSection,TEXT("Master"),Master,GGameUserSettingsIni);
    GConfig->SetFloat(AudioSection,TEXT("Effects"),Effects,GGameUserSettingsIni);
    GConfig->SetFloat(AudioSection,TEXT("Ambience"),Ambience,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);
}
bool UHumanFishingAudioSubsystem::HasCompleteCatalog() const
{
    if(!Catalog)return false;
    for(uint8 I=0;I<=static_cast<uint8>(EHumanFishingSFX::SharkArrival);++I)
    {const auto* Entry=Catalog->Sounds.Find(static_cast<EHumanFishingSFX>(I));if(!Entry || Entry->Variants.IsEmpty())return false;
     for(const auto& Sound:Entry->Variants)if(!Sound)return false;}
    return true;
}
void HumanFishingAudio::Play(const UObject* Context,EHumanFishingSFX Event,const FVector& Location)
{if(auto* Audio=UHumanFishingAudioSubsystem::Get(Context))Audio->Play(Event,Location);}
void UHumanFishingAudioLibrary::PlaySFX(const UObject* Context,EHumanFishingSFX Event,FVector Location)
{HumanFishingAudio::Play(Context,Event,Location);}
void UHumanFishingAudioLibrary::SetLoopActive(const UObject* Context,EHumanFishingSFX Event,bool bActive)
{if(auto* Audio=UHumanFishingAudioSubsystem::Get(Context))Audio->SetLoop(Event,bActive);}
float UHumanFishingAudioLibrary::GetAudioVolume(const UObject* Context,EHumanFishingAudioBus Bus)
{const auto* Audio=UHumanFishingAudioSubsystem::Get(Context);return Audio?Audio->GetVolume(Bus):0.f;}
void UHumanFishingAudioLibrary::SetAudioVolume(const UObject* Context,EHumanFishingAudioBus Bus,float Value)
{if(auto* Audio=UHumanFishingAudioSubsystem::Get(Context))Audio->SetVolume(Bus,Value);}
void UHumanFishingAudioLibrary::UpdateFishingAudio(UObject* Context)
{if(auto* Audio=UHumanFishingAudioSubsystem::Get(Context))Audio->TrackFishing(Context);}
void UHumanFishingAudioLibrary::PlayCatchSFX(const UObject* Context,EHumanFishingRarity Rarity)
{if(auto* Audio=UHumanFishingAudioSubsystem::Get(Context))Audio->PlayCatch(Rarity);}

void UHumanFishingAudioSubsystem::TrackFishing(UObject* Source)
{
    if(!Source)return;
    const auto* Phase=FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Phase"));
    if(!Phase)return;
    const int32 Current=Phase->GetPropertyValue_InContainer(Source);
    auto Number=[Source](const TCHAR* Name)
    {
        const auto* P=FindFProperty<FNumericProperty>(Source->GetClass(),Name);
        return P?P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Source)):0.;
    };
    const double Durability=Number(TEXT("LineDurability"));
    if(Current!=FishingPhase)
    {
        // BP_ShoreFishing's existing integer state machine: 2 flight, 3 wait, 5 hook prompt, 6/7 hooked/reeling.
        if(FishingPhase==2 && Current==3)
        {
            const auto* End=FindFProperty<FStructProperty>(Source->GetClass(),TEXT("CastEnd"));
            const FVector Location=End && End->Struct==TBaseStructure<FVector>::Get()?*End->ContainerPtrToValuePtr<FVector>(Source):FVector::ZeroVector;
            Play(EHumanFishingSFX::BaitLandSand,Location);
        }
        if(Current==5)Play(EHumanFishingSFX::HookReady);
        FishingPhase=Current;
    }
    if((Current==6 || Current==7) && Durability<=0 && PreviousDurability>0)Play(EHumanFishingSFX::LineBreak);
    const double Capacity=UHumanFishingBlueprintLibrary::GetLineCapacity(Source,Number(TEXT("MaxLineDurability")));
    const bool bNowLow=Current>=6 && Capacity>0 && Durability>0 && Durability<=Capacity*.25;
    if(bNowLow && !bLowLine)Play(EHumanFishingSFX::LowLine);
    bLowLine=bNowLow;PreviousDurability=Durability;
}
