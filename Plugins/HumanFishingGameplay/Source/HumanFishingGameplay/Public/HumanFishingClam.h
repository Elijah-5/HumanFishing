#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "HumanFishingClam.generated.h"

class APawn;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UHumanFishingPlayerUI;

enum class EHumanFishingClamPhase : uint8
{
    // Shut. Trembles during the last part as a warning that it is about to open.
    Closed,
    Opening,
    // The window for a successful grab.
    Open,
    Closing,
    // Snapped shut after a mistimed grab; can't be opened for a while.
    Locked,
    // Already collected; waits to be removed.
    Emptied
};

/** How a grab was timed. */
enum class EHumanFishingClamGrab : uint8
{
    Early,
    Late,
    Good,
    Perfect,
    // Locked or already emptied: nothing happens.
    Unavailable
};

/** Seconds for each part of the clam's rhythm. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingClamTiming
{
    float MinClosed = 2.5f;
    float MaxClosed = 5.f;
    float Warning = .8f;
    float Opening = .35f;
    float Open = .9f;
    float Closing = .3f;
    // Grabs this close to the open window, at the end of Opening or start of Closing, still count.
    float Grace = .1f;
    // Length of the Perfect window, centered in Open.
    float Perfect = .3f;
    float Locked = 3.f;
};

/** The clam's open/close rhythm and grab timing. Pure, so the timing rules can be tested. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingClamCycle
{
    FHumanFishingClamTiming Timing;
    EHumanFishingClamPhase Phase = EHumanFishingClamPhase::Closed;
    float PhaseTime = 0.f;
    float ClosedDuration = 3.f;

    /** Moves the rhythm forward. Random picks how long each closed spell lasts. */
    void Advance(float DeltaSeconds, FRandomStream& Random);
    /** How a grab right now would be judged, without changing anything. */
    EHumanFishingClamGrab Judge() const;
    /** Judges a grab and applies it: success empties the clam; an early or late grab locks it shut. */
    EHumanFishingClamGrab Grab();
    /** How far open the lid is, from 0 (shut) to 1 (fully open). */
    float GetLidOpen() const;
    /** True during the warning before the clam opens. */
    bool IsTrembling() const;
    /** Seaweed for a grab: Min..Max, multiplied for a Perfect grab, 0 for a miss. */
    static int32 RollSeaweed(EHumanFishingClamGrab Grab, int32 Min, int32 Max, float PerfectMultiplier, FRandomStream& Random);

private:
    void StartClosed(FRandomStream& Random);
};

/**
 * A giant clam on the deep-ocean floor that opens and closes in a rhythm. Press E while it is open to
 * collect seaweed; mistimed grabs snap the clam shut on the fish. UHumanFishingClamSubsystem spawns
 * these automatically, so they don't need to be placed by hand.
 */
UCLASS()
class HUMANFISHINGGAMEPLAY_API AHumanFishingClam : public AActor
{
    GENERATED_BODY()

public:
    AHumanFishingClam();

    /** The clam the fish can reach, if any. */
    static AHumanFishingClam* FindNearby(const APawn* Fish);

    /** Prompt for the bottom of the screen while the fish is in reach. */
    FText GetPrompt() const;

    /** Called when the player presses E in reach. */
    EHumanFishingClamGrab TryGrab(UHumanFishingPlayerUI* UI);

    EHumanFishingClamPhase GetPhase() const { return Cycle.Phase; }
    bool IsCollected() const { return Cycle.Phase == EHumanFishingClamPhase::Emptied; }

    UPROPERTY(EditAnywhere, Category="Clam|Reward", meta=(ClampMin="0"))
    int32 MinSeaweed = 3;

    UPROPERTY(EditAnywhere, Category="Clam|Reward", meta=(ClampMin="0"))
    int32 MaxSeaweed = 8;

    /** Reward multiplier for a grab in the middle of the open window. */
    UPROPERTY(EditAnywhere, Category="Clam|Reward", meta=(ClampMin="1"))
    float PerfectMultiplier = 2.f;

    /** Seconds the clam stays open for a grab. */
    UPROPERTY(EditAnywhere, Category="Clam|Timing", meta=(ClampMin="0.2"))
    float OpenSeconds = .9f;

    UPROPERTY(EditAnywhere, Category="Clam|Timing", meta=(ClampMin="0.5"))
    float MinClosedSeconds = 2.5f;

    UPROPERTY(EditAnywhere, Category="Clam|Timing", meta=(ClampMin="0.5"))
    float MaxClosedSeconds = 5.f;

    /** Seconds the clam stays shut after a mistimed grab. */
    UPROPERTY(EditAnywhere, Category="Clam|Timing", meta=(ClampMin="0"))
    float LockedSeconds = 3.f;

    /** Health lost when the clam snaps shut on a mistimed grab. */
    UPROPERTY(EditAnywhere, Category="Clam|Timing", meta=(ClampMin="0"))
    float SnapDamage = 5.f;

    /** How close the fish's center must be to grab. */
    UPROPERTY(EditAnywhere, Category="Clam", meta=(ClampMin="50"))
    float InteractRadius = 280.f;

    /** An uncollected clam this old is replaced elsewhere once the fish is far away. */
    UPROPERTY(EditAnywhere, Category="Clam", meta=(ClampMin="10"))
    float LifetimeSeconds = 240.f;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TObjectPtr<USceneComponent> Root;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TObjectPtr<UStaticMeshComponent> Shell;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TObjectPtr<USceneComponent> Hinge;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TObjectPtr<UStaticMeshComponent> Lid;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TArray<TObjectPtr<UStaticMeshComponent>> Seaweed;

    UPROPERTY(VisibleAnywhere, Category="Clam")
    TObjectPtr<UPointLightComponent> Glow;

private:
    void UpdateVisual();
    bool CanPlayerInteract(const APawn* Fish) const;

    FHumanFishingClamCycle Cycle;
    FRandomStream Random;
    float Age = 0.f;
    FVector BaseLocation = FVector::ZeroVector;
};

/**
 * Keeps up to MaxClams giant clams on the floor of the deep ocean. Clams appear at random spots away
 * from the shop, gates and Conservatory, and a new one replaces each collected clam after a short delay.
 */
UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingClamSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    static constexpr int32 MaxClams = 3;

    /**
     * Picks a random reachable spot on the seafloor inside SwimBounds, at least MinSpacing (measured
     * flat) from every point in Avoid and away from the shop, gates and Conservatory.
     * Returns false if none of the tries works.
     */
    static bool FindClamSpot(UWorld* World, const FBox& SwimBounds, const TArray<FVector>& Avoid, float MinSpacing,
        FRandomStream& Random, FVector& OutLocation, FVector& OutNormal);

    /** Spawns a clam on the floor at Location, facing a random direction. */
    static AHumanFishingClam* SpawnClam(UWorld* World, const FVector& Location, const FVector& Normal, FRandomStream& Random);

    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

protected:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
    FRandomStream Random;
    double Clock = 0.;
    double NextSpawnAt = 0.;
    int32 LastCount = 0;
};
