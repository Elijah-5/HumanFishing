#include "HumanFishingVisitorAnimation.h"

#include "Animation/AnimSequence.h"
#include "GameFramework/Pawn.h"
#include "HumanFishingInventory.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"

UHumanFishingVisitorAnimation::UHumanFishingVisitorAnimation()
{
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(TEXT("/Game/HumanFishing/Fishing/Art/VisitorAnimation/A_WorkerStruggle"));
    NetStruggle = Clip.Object;
}

void UHumanFishingVisitorAnimation::BeginNetStruggle()
{
    FishingAction = Struggle ? Struggle : NetStruggle;
    FishingActionTime = 0.f;
    bLoopFishingAction = bShowFishingAction = FishingAction != nullptr;
}

void UHumanFishingVisitorAnimation::InitializeLocomotion(UAnimSequence* Idle)
{
    StandingIdle = Idle;
    ActiveIdle = ProfileIdle ? ProfileIdle.Get() : Idle;
}

void UHumanFishingVisitorAnimation::Configure(const FHumanFishingCatchType* Profile)
{
    bOracleArms=Profile && Profile->bAnimatedOracleArms;
    ProfileIdle = Profile ? Profile->IdleAnimation.Get() : nullptr;
    ActiveIdle = ProfileIdle ? ProfileIdle.Get() : StandingIdle.Get();
    Struggle = Profile ? Profile->StruggleAnimation.Get() : nullptr;
    WaterEntry = Profile ? Profile->WaterEntryAnimation.Get() : nullptr;
    WaterReel = Profile ? Profile->WaterReelAnimation.Get() : nullptr;
    WaterReturn = Profile ? Profile->WaterReturnAnimation.Get() : nullptr;
}

void UHumanFishingVisitorAnimation::ShowStruggle(double Time)
{
    if (Struggle)
    {
        FishingAction = Struggle;
        bShowFishingAction = Time >= 0.;
        FishingActionTime = FMath::Max(0., Time);
    }
}

void UHumanFishingVisitorAnimation::BeginWaterEntry()
{
    FishingAction = WaterEntry ? WaterEntry.Get() : WaterReel.Get();
    FishingActionTime = 0.f;
    bLoopFishingAction = bShowFishingAction = FishingAction != nullptr;
}

void UHumanFishingVisitorAnimation::BeginWaterReturn()
{
    FishingAction = WaterReturn;
    FishingActionTime = 0.f;
    bLoopFishingAction = bShowFishingAction = FishingAction != nullptr;
}

void UHumanFishingVisitorAnimation::ClearFishingAction()
{
    bLoopFishingAction = bShowFishingAction = false;
}

void UHumanFishingVisitorAnimation::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    ArmTime+=DeltaSeconds;
    ArmActionWeight=FMath::FInterpTo(ArmActionWeight,bShowFishingAction?1.f:0.f,DeltaSeconds,5.f);
    if (!ActiveIdle)
    {
        ActiveIdle = StandingIdle;
    }
    if (bLoopFishingAction && FishingAction)
    {
        FishingActionTime += DeltaSeconds;
        const float Length = FishingAction->GetPlayLength();
        if (Length > UE_SMALL_NUMBER && FishingActionTime >= Length)
        {
            FishingActionTime = FMath::Fmod(FishingActionTime, Length);
            if (FishingAction == WaterEntry && WaterReel)
            {
                FishingAction = WaterReel;
            }
        }
    }

    const APawn* Pawn = TryGetPawnOwner();
    if (!Pawn)
    {
        return;
    }
    const float Speed = PreviewWalkSpeed>=0?PreviewWalkSpeed:Pawn->GetVelocity().Size2D();
    const float Target = FMath::GetMappedRangeValueClamped(FVector2f(8.f, 110.f), FVector2f(0.f, 1.f), Speed);
    const float BlendTime = Target > WalkBlendProgress ? .30f : .42f;
    // Use the last gait phase at a standstill and ease its weight out. Reversing direction keeps the current blend.
    WalkRate = Speed > 8.f ? FMath::Clamp(Speed / 160.f, 0.f, 1.35f) : 0.f;
    WalkBlendProgress = FMath::FInterpConstantTo(WalkBlendProgress, Target, FMath::Min(DeltaSeconds, .05f), 1.f / BlendTime);
    WalkBlendWeight = FMath::SmoothStep(0.f, 1.f, WalkBlendProgress);
}

void UHumanFishingVisitorAnimation::NativePostEvaluateAnimation()
{
    Super::NativePostEvaluateAnimation();
    auto* Component=GetSkelMeshComponent();auto* Mesh=Component?Component->GetSkeletalMeshAsset():nullptr;
    if(!bOracleArms || !Mesh)return;
    const auto& Skeleton=Mesh->GetRefSkeleton();
    if(ArmMesh.Get()!=Mesh)
    {
        ArmMesh=Mesh;ReferenceCS.Reset();ArmBindings.Reset();
        ChestIndex=Skeleton.FindBoneIndex(TEXT("Chest"));
        for(int32 I=0;I<Skeleton.GetNum();++I)
        {
            const int32 Parent=Skeleton.GetParentIndex(I);
            ReferenceCS.Add(Parent==INDEX_NONE?Skeleton.GetRefBonePose()[I]:Skeleton.GetRefBonePose()[I]*ReferenceCS[Parent]);
        }
        for(const TCHAR* Side:{TEXT("L"),TEXT("R")})
        {
            FArmBinding Arm;Arm.Side=Side[0]=='L'?1.f:-1.f;
            Arm.Upper=Skeleton.FindBoneIndex(FName(FString(TEXT("UpperArm_"))+Side));
            Arm.Lower=Skeleton.FindBoneIndex(FName(FString(TEXT("LowerArm_"))+Side));
            Arm.Wrist=Skeleton.FindBoneIndex(FName(FString(TEXT("Wrist_"))+Side));
            if(Arm.Upper==INDEX_NONE || Arm.Lower==INDEX_NONE || Arm.Wrist==INDEX_NONE)continue;
            for(int32 I=0;I<Skeleton.GetNum();++I)
                for(int32 P=Skeleton.GetParentIndex(I);P!=INDEX_NONE;P=Skeleton.GetParentIndex(P))
                    if(P==Arm.Wrist){Arm.Fingers.Add(I);break;}
            ArmBindings.Add(MoveTemp(Arm));
        }
    }
    auto& Pose=Component->GetEditableComponentSpaceTransforms();
    if(!Pose.IsValidIndex(ChestIndex))return;
    const FQuat ChestRotation=Pose[ChestIndex].GetRotation()*ReferenceCS[ChestIndex].GetRotation().Inverse();
    auto FollowChest=[&](const FVector& P){return Pose[ChestIndex].TransformPosition(ReferenceCS[ChestIndex].InverseTransformPosition(P));};
    for(const auto& Arm:ArmBindings)
    {
        if(!Pose.IsValidIndex(Arm.Wrist))continue;
        const FVector RefShoulder=ReferenceCS[Arm.Upper].GetLocation();
        const FVector RefElbow=ReferenceCS[Arm.Lower].GetLocation();
        const FVector RefHand=ReferenceCS[Arm.Wrist].GetLocation();
        const float Cycle=ArmTime*(2.f+WalkBlendWeight*5.f+ArmActionWeight*2.f)+(Arm.Side>0?1.2f:0.f);
        const float Amplitude=.8f+WalkBlendWeight*2.3f+ArmActionWeight*3.8f;
        const FVector Offset(Arm.Side*FMath::Sin(Cycle)*Amplitude*.45f,FMath::Sin(Cycle)*Amplitude,FMath::Cos(Cycle)*Amplitude*.7f);
        const FVector Shoulder=FollowChest(RefShoulder);
        FVector Hand=FollowChest(RefHand+Offset);
        const FVector Pole=FollowChest(RefElbow+FVector(Arm.Side*6.f,3.f,0.f));
        const double UpperLength=(RefElbow-RefShoulder).Size(),LowerLength=(RefHand-RefElbow).Size();
        if(UpperLength<1. || LowerLength<1.)continue;
        const FVector Direction=(Hand-Shoulder).GetSafeNormal();
        const double Distance=FMath::Clamp((Hand-Shoulder).Size(),FMath::Abs(UpperLength-LowerLength)+.2,UpperLength+LowerLength-.2);
        Hand=Shoulder+Direction*Distance;
        const double Along=(UpperLength*UpperLength-LowerLength*LowerLength+Distance*Distance)/(2.*Distance);
        const FVector PoleDirection=((Pole-Shoulder)-Direction*FVector::DotProduct(Pole-Shoulder,Direction)).GetSafeNormal();
        const FVector Elbow=Shoulder+Direction*Along+PoleDirection*FMath::Sqrt(FMath::Max(0.,UpperLength*UpperLength-Along*Along));
        Pose[Arm.Upper].SetLocation(Shoulder);
        Pose[Arm.Upper].SetRotation((FQuat::FindBetweenNormals(ChestRotation.RotateVector((RefElbow-RefShoulder).GetSafeNormal()),(Elbow-Shoulder).GetSafeNormal())*ChestRotation*ReferenceCS[Arm.Upper].GetRotation()).GetNormalized());
        Pose[Arm.Lower].SetLocation(Elbow);
        Pose[Arm.Lower].SetRotation((FQuat::FindBetweenNormals(ChestRotation.RotateVector((RefHand-RefElbow).GetSafeNormal()),(Hand-Elbow).GetSafeNormal())*ChestRotation*ReferenceCS[Arm.Lower].GetRotation()).GetNormalized());
        Pose[Arm.Wrist].SetLocation(Hand);
        const FQuat Tilt(FVector(0,1,0),FMath::DegreesToRadians(FMath::Sin(Cycle)*(.8f+WalkBlendWeight*3.f+ArmActionWeight*5.f)));
        Pose[Arm.Wrist].SetRotation((ChestRotation*Tilt*ReferenceCS[Arm.Wrist].GetRotation()).GetNormalized());
        for(int32 Finger:Arm.Fingers)if(Pose.IsValidIndex(Finger))
            Pose[Finger]=ReferenceCS[Finger].GetRelativeTransform(ReferenceCS[Arm.Wrist])*Pose[Arm.Wrist];
    }
}
