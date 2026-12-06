#pragma once

#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "HumanFishingOrbitCamera.generated.h"

class APawn;
class APlayerController;
class USpringArmComponent;

/** Orbit camera math, kept separate from input and components so it can be tested. */
struct HUMANFISHINGGAMEPLAY_API FHumanFishingOrbitMath
{
    /**
     * Turns View by a mouse delta. Moving the mouse right turns right and moving it up looks up,
     * like normal mouse look. Yaw wraps all the way around; pitch stays within MinPitch..MaxPitch.
     */
    static FRotator ApplyInput(const FRotator& View, const FVector2D& MouseDelta, float DegreesPerUnit,
        float MinPitch, float MaxPitch);

    /** Eases View toward Target the short way round. Speed works like FMath::RInterpTo. */
    static FRotator StepToward(const FRotator& View, const FRotator& Target, float DeltaSeconds, float Speed);

    /** True once View is within ToleranceDegrees of Target on pitch and yaw. */
    static bool IsSettled(const FRotator& View, const FRotator& Target, float ToleranceDegrees = .5f);
};

/**
 * Lets the player hold a key (right mouse button by default) to swing the camera around the fish
 * without changing where the fish is heading. On release, the camera eases back behind the fish.
 *
 * UHumanFishingPlayerUI adds this to the fish automatically. It needs the fish's spring arm to use
 * pawn control rotation, which BP_FishPlayer does. Orbiting is unavailable while fishing, while a
 * menu or tutorial card is open, and while the game is paused.
 *
 * Defaults can be changed in Config/DefaultGame.ini under
 * [/Script/HumanFishingGameplay.HumanFishingOrbitCamera], for example OrbitKey=MiddleMouseButton.
 */
UCLASS(ClassGroup=(HumanFishing), Config=Game, meta=(BlueprintSpawnableComponent))
class HUMANFISHINGGAMEPLAY_API UHumanFishingOrbitCamera : public UActorComponent
{
    GENERATED_BODY()

public:
    UHumanFishingOrbitCamera();

    /** Hold this key to orbit. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Human Fishing|Camera")
    FKey OrbitKey = EKeys::RightMouseButton;

    /** Degrees turned per unit of mouse movement. 2.5 matches the normal mouse look. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Human Fishing|Camera", meta=(ClampMin="0.1"))
    float DegreesPerMouseUnit = 2.5f;

    /** Lowest the orbit can look, in degrees. Negative looks down on the fish. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Human Fishing|Camera", meta=(ClampMin="-89", ClampMax="0"))
    float MinPitch = -70.f;

    /** Highest the orbit can look, in degrees. Positive looks up at the fish from below. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Human Fishing|Camera", meta=(ClampMin="0", ClampMax="89"))
    float MaxPitch = 60.f;

    /** How quickly the camera swings back behind the fish after release. Higher is faster. */
    UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category="Human Fishing|Camera", meta=(ClampMin="0.5"))
    float ReturnSpeed = 8.f;

    /** True while the orbit key is held and the camera is detached from the fish's heading. */
    UFUNCTION(BlueprintPure, Category="Human Fishing|Camera")
    bool IsOrbiting() const { return Phase == EPhase::Orbiting; }

    /** True while orbiting or still swinging back behind the fish. */
    UFUNCTION(BlueprintPure, Category="Human Fishing|Camera")
    bool IsCameraDetached() const { return Phase != EPhase::Idle; }

    /** Ends any orbit at once and gives the spring arm back its own settings. */
    void StopOrbit();

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    enum class EPhase : uint8 { Idle, Orbiting, Returning };

    bool CanOrbit(const APawn* Pawn) const;
    bool AttachToBoom(const APawn* Pawn);
    void SetLookBlocked(APlayerController* Controller, bool bBlocked);
    void ApplyView();

    EPhase Phase = EPhase::Idle;
    FRotator View = FRotator::ZeroRotator;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<APlayerController> LookBlockedOn;
    TWeakObjectPtr<APlayerController> TickAfter;
    FRotator SavedRelativeRotation = FRotator::ZeroRotator;
    bool bSavedInheritPitch = true;
    bool bSavedInheritYaw = true;
};
