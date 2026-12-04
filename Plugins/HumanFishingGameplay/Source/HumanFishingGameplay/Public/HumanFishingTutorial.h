#pragma once
#include "Components/ActorComponent.h"
#include "HumanFishingTutorial.generated.h"
class UHumanFishingPlayerUI;
class UHumanFishingInventory;
class UTexture2D;
class ULocalPlayer;
class SWidget;

struct FHumanFishingTip
{
    FName Id;
    const TCHAR* Title;
    const TCHAR* Body;
    const TCHAR* Clip;
    bool bModal;
    int32 Priority;
};

UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingTutorial:public UActorComponent
{
    GENERATED_BODY()
public:
    UHumanFishingTutorial();
    static UHumanFishingTutorial* Get(const UObject* Context);
    static void Notify(const UObject* Context,FName Event);
    static const TArray<FHumanFishingTip>& Tips();
    void Request(FName Id);
    void Dismiss();
    void SetEnabled(bool Enabled,bool Reset=false);
    void Preview(FName Id);
    bool IsModalOpen() const;
    bool IsEnabled() const;
    const FHumanFishingTip* Active() const;
    UTexture2D* GetAtlas() const{return Atlas;}
    double MovieTime() const{return FMath::Max(0.,FPlatformTime::Seconds()-ShownAt);}
    bool GetObjective(FVector& Position,FText& Text) const;
    UHumanFishingPlayerUI* GetUI() const;
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool Allowed() const;
    bool ContextReady(const FHumanFishingTip& Tip) const;
    void Show(FName Id,bool Manual=false);
    UHumanFishingInventory* Inventory() const;
    TArray<FName> Pending;
    FName ActiveId;
    double ShownAt=0.,NextAt=0.,NextScan=0.;
    bool bOwnsPause=false,bManual=false;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Atlas;
    TSharedPtr<SWidget> Overlay;
    TWeakObjectPtr<ULocalPlayer> OverlayPlayer;
    TWeakPtr<SWidget> PreviousFocus;
};

TSharedRef<SWidget> MakeHumanFishingTutorialSettings(UHumanFishingPlayerUI* UI);
