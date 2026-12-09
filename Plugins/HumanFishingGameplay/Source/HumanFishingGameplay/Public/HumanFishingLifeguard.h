#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HumanFishingLifeguard.generated.h"

class ACharacter;
class AHumanFishingBeachCrowd;
class USoundBase;

UENUM()
enum class EHumanFishingLifeguardState : uint8
{
    // Walks the beach front.
    Patrol,
    // Saw the fish on the sand: whistles and chases, then keeps searching for a moment after losing sight.
    Alert,
    // Just freed a visitor; ignores everything for a moment.
    Cooldown
};

enum class EHumanFishingLifeguardEvent : uint8
{
    None,
    Spotted,
    Lost,
    Rescued
};

/** What the captain sees this frame, both limited to his sight radius. */
struct FHumanFishingLifeguardSenses
{
    /** The fish is on the sand within sight. */
    bool bFishSeen = false;
    /** A visitor being reeled in passes within sight. */
    bool bReelSeen = false;
    float DeltaSeconds = 0.f;
};

/** Pure rules for the lifeguard captain, kept apart from movement so they can be tested. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingLifeguardBrain
{
    /** How long the captain keeps whistling and searching after the fish leaves his sight. */
    static constexpr float SearchSeconds = 5.f;
    static constexpr float CooldownSeconds = 5.f;

    EHumanFishingLifeguardState State = EHumanFishingLifeguardState::Patrol;
    float SearchLeft = 0.f;
    float CooldownLeft = 0.f;

    EHumanFishingLifeguardEvent Advance(const FHumanFishingLifeguardSenses& Senses);
};

/**
 * A non-catchable lifeguard captain on the Scenic Cove and Moonlit Ruins beaches. A visitor reeled in within
 * SightRadius of him is freed on the spot, which fails the catch. A fish on the sand within SightRadius makes him
 * whistle and give chase until it has been out of sight for SearchSeconds. Spawned by AHumanFishingBeachCrowd.
 */
UCLASS(NotPlaceable)
class HUMANFISHINGGAMEPLAY_API AHumanFishingLifeguard : public AActor
{
    GENERATED_BODY()

public:
    AHumanFishingLifeguard();

    static bool PatrolsRegion(FName Region);
    /** Larger beaches get a sharper-eyed captain. */
    static float SightRadiusFor(FName Region);
    static AHumanFishingLifeguard* SpawnFor(AHumanFishingBeachCrowd& Crowd);

    ACharacter* GetGuard() const { return Guard.Get(); }
    EHumanFishingLifeguardState GetState() const { return Brain.State; }

    /** The captain notices the fish on the sand, or a visitor being reeled in, within this distance of himself. */
    UPROPERTY(EditAnywhere, Category="Lifeguard", meta=(ClampMin="0"))
    float SightRadius = 250.f;

    UPROPERTY(EditAnywhere, Category="Lifeguard", meta=(ClampMin="1"))
    float PatrolSpeed = 150.f;

    UPROPERTY(EditAnywhere, Category="Lifeguard", meta=(ClampMin="1"))
    float ChaseSpeed = 380.f;

protected:
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    bool CanSee(const AActor* Other) const;
    ACharacter* GetReeledVisitor() const;
    void MoveGuard(FVector Goal, float Speed);
    void PickPatrolPoint();
    void Rescue(ACharacter& Visitor);
    void Whistle() const;
    void Announce(const FText& Text, float Seconds) const;

    TWeakObjectPtr<AHumanFishingBeachCrowd> Crowd;
    TWeakObjectPtr<ACharacter> Guard;
    FHumanFishingLifeguardBrain Brain;
    TOptional<FVector> PatrolGoal;
    TOptional<FVector> LastSeenFish;
    double NextRoute = 0.;
    double NextWhistle = 0.;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> WhistleSound;
};
