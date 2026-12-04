#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HumanFishingInventory.h"
#include "HumanFishingAudio.generated.h"

class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class USoundConcurrency;

UENUM(BlueprintType)
enum class EHumanFishingSFX : uint8
{
    BaitSwitch, Cast, Splash, HookReady, Hook, Reel, Tension, LowLine, LineBreak,
    Retrieve, Catch, Open, Close, Select, Purchase, Sell, Denied,
    JellyFire, VioletFire, JellyHit, VioletHit, Fizzle, SharkAlert, Hurt, Respawn,
    WaterEnter, WaterExit, Sprint, Locked, Travel, BeachAmbience, UnderwaterAmbience,
    UIIncrement, UIDecrement, UIExpand, UICollapse, UIConfirm, UIUpgrade, UICancel, UIDanger,
    BaitLandSand, CatchWhite, CatchGreen, CatchBlue, CatchPurple, CatchGold, CatchRed,
    QTEStart, QTEClick, QTESuccess, QTEFail, SharkArrival
};
UENUM(BlueprintType)
enum class EHumanFishingAudioBus : uint8 { Master, Effects, Ambience };

USTRUCT(BlueprintType)
struct FHumanFishingSoundEntry
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USoundBase>> Variants;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Gain=.65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinInterval=.08f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSpatial=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUI=false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAmbience=false;
};
UCLASS(BlueprintType)
class HUMANFISHINGGAMEPLAY_API UHumanFishingAudioCatalog : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<EHumanFishingSFX,FHumanFishingSoundEntry> Sounds;
};

/** Pure transition policy: warnings fire on entry; recovery rearms them. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingAudioGate
{
    bool bActive=false;
    bool Advance(bool bNowActive) { const bool bFire=bNowActive && !bActive;bActive=bNowActive;return bFire; }
    static bool CanPlay(double Now,double Last,float Interval){return Now-Last>=Interval;}
};

UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingAudioSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    static UHumanFishingAudioSubsystem* Get(const UObject* Context);
    bool Play(EHumanFishingSFX Event,const FVector& Location=FVector::ZeroVector);
    void SetLoop(EHumanFishingSFX Event,bool bActive);
    void UpdatePlayer(const UObject* Context,bool bUnderwater,bool bMenuOpen);
    void StopWorldAudio(bool bPreserveUI=false);
    bool PlayCatch(EHumanFishingRarity Rarity);
    static EHumanFishingSFX CatchEvent(EHumanFishingRarity Rarity);
    void TrackFishing(UObject* Source);
    float GetVolume(EHumanFishingAudioBus Bus) const;
    void SetVolume(EHumanFishingAudioBus Bus,float Value);
    void SaveVolumes();
    bool HasCompleteCatalog() const;
    int32 GetActiveLoopCount() const;
    int32 GetPlayedCount(EHumanFishingSFX Event) const {return Played.FindRef(Event);}
private:
    UPROPERTY(Transient) TObjectPtr<UHumanFishingAudioCatalog> Catalog;
    UPROPERTY(Transient) TObjectPtr<USoundAttenuation> Attenuation;
    UPROPERTY(Transient) TObjectPtr<USoundConcurrency> Concurrency;
    TMap<EHumanFishingSFX,TWeakObjectPtr<UAudioComponent>> Loops;
    TArray<TPair<EHumanFishingSFX,TWeakObjectPtr<UAudioComponent>>> Retiring;
    TArray<TPair<EHumanFishingSFX,TWeakObjectPtr<UAudioComponent>>> Shots;
    TMap<EHumanFishingSFX,double> LastPlayed;
    TMap<EHumanFishingSFX,int32> Played;
    TWeakObjectPtr<UWorld> AudioWorld;
    TWeakObjectPtr<UAudioComponent> Celebration;
    TWeakObjectPtr<UAudioComponent> LastSpawned;
    bool bDuckingCelebration=false;
    FDelegateHandle CleanupHandle;
    float Master=.8f,Effects=1.f,Ambience=.35f;
    bool bMenu=false,bHadWaterState=false,bWasUnderwater=false;
    int32 FishingPhase=INDEX_NONE;
    bool bLowLine=false;
    double PreviousDurability=0;
    float Gain(const FHumanFishingSoundEntry& Entry) const;
    void RefreshVolumes();
};

UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingAudioLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static void PlaySFX(const UObject* WorldContextObject,EHumanFishingSFX Event,FVector Location);
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static void SetLoopActive(const UObject* WorldContextObject,EHumanFishingSFX Event,bool bActive);
    UFUNCTION(BlueprintPure,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static float GetAudioVolume(const UObject* WorldContextObject,EHumanFishingAudioBus Bus);
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static void SetAudioVolume(const UObject* WorldContextObject,EHumanFishingAudioBus Bus,float Value);
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static void UpdateFishingAudio(UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Audio",meta=(WorldContext="WorldContextObject"))
    static void PlayCatchSFX(const UObject* WorldContextObject,EHumanFishingRarity Rarity);
};

namespace HumanFishingAudio
{
    HUMANFISHINGGAMEPLAY_API void Play(const UObject* Context,EHumanFishingSFX Event,const FVector& Location=FVector::ZeroVector);
}
