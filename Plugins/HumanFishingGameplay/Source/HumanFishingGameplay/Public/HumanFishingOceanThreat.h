#pragma once

#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HumanFishingOceanThreat.generated.h"

class AHumanFishingShark;
class UHumanFishingInventory;

/** The ocean population belongs to the save slot, rather than a loaded map. */
UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingOceanThreatSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    void EnterOcean(UWorld* World);
    void Snapshot();
    bool Defeat(const FGuid& Id);
    void Stun(const FGuid& Id, float Seconds);
    float StunRemaining(const FGuid& Id) const;
    bool IsEntryProtected() const;
    bool GetArrivalCue(FVector& Position,float& SecondsLeft) const;
    FBox GetSwimBounds() const { return SwimBounds; }
    void ResetWorld();
#if !UE_BUILD_SHIPPING
    void AdvanceValidationClock(double Seconds);
#endif
private:
    bool Tick(float Delta);
    bool FindSpawn(FVector& Position,FVector* Ingress=nullptr) const;
    void Restore();
    UPROPERTY() TObjectPtr<UHumanFishingInventory> Inventory;
    TWeakObjectPtr<UWorld> OceanWorld;
    TMap<FGuid,TWeakObjectPtr<AHumanFishingShark>> Actors;
    FTSTicker::FDelegateHandle TickHandle;
    double EntryProtectedUntil=0., RetryAt=0., CueUntil=0., RestoreAfter=0.;
    FGuid CueShark;
    FBox SwimBounds=FBox(FVector(-2800,-2800,-1640),FVector(2800,2800,-160));
};
