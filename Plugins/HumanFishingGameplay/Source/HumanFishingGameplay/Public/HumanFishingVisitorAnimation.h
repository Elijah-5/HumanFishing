#pragma once

#include "Animation/AnimInstance.h"
#include "HumanFishingVisitorAnimation.generated.h"

class UAnimSequence;
class USkeletalMesh;
struct FHumanFishingCatchType;

UCLASS(Blueprintable)
class HUMANFISHINGGAMEPLAY_API UHumanFishingVisitorAnimation : public UAnimInstance
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Locomotion")
    void InitializeLocomotion(UAnimSequence* Idle);

    UHumanFishingVisitorAnimation();
    void BeginNetStruggle();
    void Configure(const FHumanFishingCatchType* Profile);
    void ShowStruggle(double Time);
    void BeginWaterEntry();
    void BeginWaterReturn();
    void ClearFishingAction();
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
    virtual void NativePostEvaluateAnimation() override;
    void SetPreviewWalkSpeed(float Speed) { PreviewWalkSpeed=Speed; }
    void SetDoctorPhaseTwo(bool Value){bDoctorPhaseTwo=Value;}

protected:
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> StandingIdle;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
    TObjectPtr<UAnimSequence> ActiveIdle;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
    float WalkRate = 1.f;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Locomotion")
    float WalkBlendWeight = 0.f;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Fishing")
    TObjectPtr<UAnimSequence> FishingAction;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Fishing")
    float FishingActionTime = 0.f;

    UPROPERTY(Transient, BlueprintReadOnly, Category="Fishing")
    bool bShowFishingAction = false;

private:
    struct FArmBinding
    {
        int32 Upper=INDEX_NONE,Lower=INDEX_NONE,Wrist=INDEX_NONE;
        float Side=1.f;
        TArray<int32> Fingers;
    };
    TArray<FArmBinding> ArmBindings;
    TArray<FTransform> ReferenceCS;
    TWeakObjectPtr<USkeletalMesh> ArmMesh;
    int32 ChestIndex=INDEX_NONE;
    bool bOracleArms=false;
    bool bWindCape=false;
    bool bDoctorPhaseTwo=false;
    float LastCapeMotion=-1.f;
    float ArmTime=0.f,ArmActionWeight=0.f;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> ProfileIdle;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> Struggle;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WaterEntry;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WaterReel;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WaterReturn;

    float PreviewWalkSpeed=-1.f;
    float WalkBlendProgress = 0.f;
    UPROPERTY()
    TObjectPtr<UAnimSequence> NetStruggle;

    bool bLoopFishingAction = false;
};
