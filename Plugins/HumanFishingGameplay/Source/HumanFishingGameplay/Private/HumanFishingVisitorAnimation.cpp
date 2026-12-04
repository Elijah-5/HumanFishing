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
    bWindCape=Profile && Profile->bAnimatedCape;
    LastCapeMotion=-1.f;
    bDoctorPhaseTwo=false;
    if(bWindCape)if(auto* Component=GetSkelMeshComponent())Component->SetBoundsScale(1.15f);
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
    if (!Pawn && PreviewWalkSpeed<0)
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
    if(bWindCape)
    {
        const float Motion=.75f+.55f*WalkBlendWeight+.25f*ArmActionWeight;
        if(FMath::Abs(Motion-LastCapeMotion)>.015f)if(auto* Component=GetSkelMeshComponent())
        {Component->SetScalarParameterValueOnMaterials(TEXT("CapeMotion"),Motion);LastCapeMotion=Motion;}
    }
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
    if(bDoctorPhaseTwo)
    {
        // Keep the fitted stance. Rotate existing joint branches without
        // inheriting the template character's arm/hip translations.
        for(int32 B=0;B<Pose.Num();++B)Pose[B]=ReferenceCS[B];
        auto InBranch=[&](int32 B,int32 Root)
        {if(B==Root)return true;for(int32 P=Skeleton.GetParentIndex(B);P!=INDEX_NONE;P=Skeleton.GetParentIndex(P))if(P==Root)return true;return false;};
        auto RotateBranch=[&](int32 Root,const FVector& Axis,float Degrees)
        {
            if(!Pose.IsValidIndex(Root))return;
            const FVector At=Pose[Root].GetLocation();const FQuat Rotation(Axis,FMath::DegreesToRadians(Degrees));
            for(int32 B=0;B<Pose.Num();++B)if(InBranch(B,Root))
            {Pose[B].SetLocation(At+Rotation.RotateVector(Pose[B].GetLocation()-At));Pose[B].SetRotation((Rotation*Pose[B].GetRotation()).GetNormalized());}
        };
        const int32 Left=Skeleton.FindBoneIndex(TEXT("UpperLeg_L")),Right=Skeleton.FindBoneIndex(TEXT("UpperLeg_R"));
        if(Pose.IsValidIndex(Left) && Pose.IsValidIndex(Right))
        {
            const FVector Across=(ReferenceCS[Left].GetLocation()-ReferenceCS[Right].GetLocation()).GetSafeNormal();
            const float Cycle=ArmTime*(2.f+WalkBlendWeight*3.f);
            for(const TCHAR* Side:{TEXT("L"),TEXT("R")})
            {
                const float Swing=FMath::Sin(Cycle+(Side[0]=='L'?0.f:PI));
                RotateBranch(Skeleton.FindBoneIndex(FName(FString(TEXT("UpperLeg_"))+Side)),Across,(11.f*WalkBlendWeight+1.5f*ArmActionWeight)*Swing);
                RotateBranch(Skeleton.FindBoneIndex(FName(FString(TEXT("LowerLeg_"))+Side)),Across,-(7.f*WalkBlendWeight+ArmActionWeight)*FMath::Max(0.f,Swing));
            }
        }
        const FVector Pivot=Pose[ChestIndex].GetLocation();
        const float Roll=2.f+WalkBlendWeight+1.5f*ArmActionWeight;
        const FQuat Lean(FVector::ForwardVector,FMath::DegreesToRadians(Roll*FMath::Sin(ArmTime*(.8f+ArmActionWeight*.6f))));
        for(int32 B=0;B<Skeleton.GetNum();++B)
        {
            bool Upper=B==ChestIndex;
            for(int32 P=Skeleton.GetParentIndex(B);P!=INDEX_NONE && !Upper;P=Skeleton.GetParentIndex(P))Upper=P==ChestIndex;
            if(Upper){Pose[B].SetLocation(Pivot+Lean.RotateVector(Pose[B].GetLocation()-Pivot));Pose[B].SetRotation((Lean*Pose[B].GetRotation()).GetNormalized());}
        }
    }

    const FQuat ChestRotation=Pose[ChestIndex].GetRotation()*ReferenceCS[ChestIndex].GetRotation().Inverse();
    auto FollowChest=[&](const FVector& P){return Pose[ChestIndex].TransformPosition(ReferenceCS[ChestIndex].InverseTransformPosition(P));};
    // Doctor's sculpted neck/face must retain the approved rigid silhouette.
    // Legacy idle clips were authored for a different head and neck length.
    if(bWindCape)
    {
        for(int32 Index=0;Index<Skeleton.GetNum();++Index)
        {
            const FName Name=Skeleton.GetBoneName(Index);
            if(Name==TEXT("Neck") || Name==TEXT("Head") || Name==TEXT("Head_end"))
                Pose[Index]=ReferenceCS[Index].GetRelativeTransform(ReferenceCS[ChestIndex])*Pose[ChestIndex];
        }
        const int32 Head=Skeleton.FindBoneIndex(TEXT("Head")),Tip=Skeleton.FindBoneIndex(TEXT("Head_end"));
        if(Pose.IsValidIndex(Head))
        {
            const FQuat Turn(ChestRotation.RotateVector(FVector::UpVector),FMath::DegreesToRadians(2.5f*FMath::Sin(ArmTime*.47f)));
            const FQuat Nod(ChestRotation.RotateVector(FVector::ForwardVector),FMath::DegreesToRadians(1.2f*FMath::Sin(ArmTime*.73f+.8f)));
            Pose[Head].SetRotation((Turn*Nod*Pose[Head].GetRotation()).GetNormalized());
            if(Pose.IsValidIndex(Tip))Pose[Tip]=ReferenceCS[Tip].GetRelativeTransform(ReferenceCS[Head])*Pose[Head];
        }
    }
    for(const auto& Arm:ArmBindings)
    {
        if(!Pose.IsValidIndex(Arm.Wrist))continue;
        if(bDoctorPhaseTwo)
        {
            // Keep the authored elbow/wrist frame; the hand-on-hip side uses
            // a smaller arc so it stays close to the waist.
            const FVector Pivot=Pose[Arm.Upper].GetLocation();
            const float SideScale=Arm.Side>0.f?.28f:1.f;
            const float Degrees=FMath::Sin(ArmTime*(1.1f+WalkBlendWeight*2.f+ArmActionWeight*.7f)+Arm.Side)*(2.f+WalkBlendWeight*3.5f+ArmActionWeight*4.5f)*SideScale;
            const FQuat Rotation(ChestRotation.RotateVector(FVector::ForwardVector),FMath::DegreesToRadians(Degrees));
            for(int32 B=0;B<Skeleton.GetNum();++B)
            {
                bool InArm=B==Arm.Upper;
                for(int32 P=Skeleton.GetParentIndex(B);P!=INDEX_NONE && !InArm;P=Skeleton.GetParentIndex(P))InArm=P==Arm.Upper;
                if(InArm){Pose[B].SetLocation(Pivot+Rotation.RotateVector(Pose[B].GetLocation()-Pivot));Pose[B].SetRotation((Rotation*Pose[B].GetRotation()).GetNormalized());}
            }
            continue;
        }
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
