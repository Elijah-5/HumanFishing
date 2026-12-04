#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HumanFishingTravelZone.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UStaticMeshComponent;
class APawn;

UENUM(BlueprintType)
enum class EHumanFishingTravelKey : uint8 {None,Cove,MoonlitRuins};

/** A visible, explicit interaction at each map exit. Never travels on overlap. */
UCLASS()
class HUMANFISHINGGAMEPLAY_API AHumanFishingTravelZone : public AActor
{
    GENERATED_BODY()
public:
    AHumanFishingTravelZone();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Travel")
    TSoftObjectPtr<UWorld> DestinationMap;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Travel")
    FName ArrivalTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Travel")
    FText DestinationLabel;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Travel")
    EHumanFishingTravelKey RequiredKey = EHumanFishingTravelKey::None;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Travel")
    TObjectPtr<UStaticMeshComponent> DoorLeft;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Travel")
    TObjectPtr<UStaticMeshComponent> DoorRight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Travel")
    TObjectPtr<UBoxComponent> TravelVolume;

    bool IsInRange(const APawn* Fish) const;
    bool IsLocked(const APawn* Fish) const;
    int32 GetUnlockCost() const;
    FText GetPrompt(const APawn* Fish) const;
    static AHumanFishingTravelZone* FindNearby(const APawn* Fish);
    void Interact();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    void CompleteTravel();
    UPROPERTY() TObjectPtr<UTextRenderComponent> Sign;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Beacon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RangeHighlight;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> HighlightMaterial;
    bool bInputEnabled = false;
    bool bTravelling = false;
    float DoorOpen = 0.f;
    float DoorClosedYaw = 0.f;
};
