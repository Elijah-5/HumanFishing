// Development-only end-to-end fixture. Never writes to the player's save profile.
#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HumanFishingInventory.h"
#include "HumanFishingOceanThreat.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/HUD.h"
#include "Components/TextRenderComponent.h"
#include "HumanFishingAudio.h"
#include "HumanFishingBeachCrowd.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "HumanFishingUIAction.h"
#include "AudioDevice.h"
#include "UObject/UnrealType.h"
#include "Misc/ConfigCacheIni.h"
#include "HumanFishingAbilities.h"
#include "HumanFishingSharkAnimation.h"
#include "HumanFishingVisitorAnimation.h"
#include "Materials/Material.h"
#include "Animation/AnimSequence.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingSave.h"
#include "HumanFishingShopMenu.h"
#include "HumanFishingShark.h"
#include "HumanFishingJellyshock.h"
#include "Components/BoxComponent.h"
#include "HumanFishingTravelZone.h"
#include "HumanFishingGallery.h"
#include "HumanFishingTutorial.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Widgets/SWindow.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"

namespace
{
struct FStandaloneValidation
{
    int32 Step=0;
    double Next=FPlatformTime::Seconds()+3, Started=FPlatformTime::Seconds();
    bool bFailed=false;
    bool bQuick=FParse::Param(FCommandLine::Get(),TEXT("HFQuickSmoke"));
    bool bMoon=FParse::Param(FCommandLine::Get(),TEXT("HFMoonSmoke"));
    bool bDrag=FParse::Param(FCommandLine::Get(),TEXT("HFDragSmoke"));
    bool bLine=FParse::Param(FCommandLine::Get(),TEXT("HFLineSmoke"));
    bool bUpdate=FParse::Param(FCommandLine::Get(),TEXT("HFGameplayUpdate"));
    bool bGallery=FParse::Param(FCommandLine::Get(),TEXT("HFGallerySmoke"));
    bool bOnboarding=FParse::Param(FCommandLine::Get(),TEXT("HFOnboardingSmoke"));
    bool bNet=FParse::Param(FCommandLine::Get(),TEXT("HFNetSmoke"));
    bool bPopulation=FParse::Param(FCommandLine::Get(),TEXT("HFPopulationSmoke"));
    bool bEnvironment=FParse::Param(FCommandLine::Get(),TEXT("HFEnvironmentArt"));
    bool bDoctor=FParse::Param(FCommandLine::Get(),TEXT("HFDoctorSmoke"));
    bool bDoctorMotion=FParse::Param(FCommandLine::Get(),TEXT("HFDoctorMotion"));
    bool bDoctorReview=FParse::Param(FCommandLine::Get(),TEXT("HFDoctorReview")) || bDoctorMotion;
    bool bDoctorEncounter=FParse::Param(FCommandLine::Get(),TEXT("HFDoctorEncounterSmoke")) || bDoctorReview;
    bool bDoctorDriving=false,bDoctorNetTrial=false,bDoctorSecondSeen=false;
    int32 DoctorSuccesses=0,DoctorMisses=0,DoctorNewId=INDEX_NONE;
    int32 DoctorBeforeNet=0;
    bool bDoctorNetHookChecked=false;
    double DoctorSecondAt=-1.;
    bool bDoctorReviewDone=false;
    int32 DoctorReviewView=INDEX_NONE;
    bool bDoctorJointsIntact=true;
    double DoctorMaxArmAngle=0.,DoctorMaxLegAngle=0.;
    EHumanFishingQTEPhase DoctorPreviousPhase=EHumanFishingQTEPhase::Inactive;
    double DoctorTrialWear=0.,DoctorNextWheel=0.,DoctorNextClick=0.;
    FVector DoctorGoal;
    TArray<FHumanFishingCatch> DoctorAwards;
    TWeakObjectPtr<ACharacter> Doctor;
    TWeakObjectPtr<ACameraActor> DoctorCamera;
    TWeakObjectPtr<UPointLightComponent> DoctorReviewLight;
    int32 DoctorLegacyId=INDEX_NONE,DoctorFrame=0;
    FString DoctorClip;
    double DoctorClipUntil=0.,DoctorNextFrame=0.;
    TWeakObjectPtr<ACameraActor> EnvironmentCamera;
    TArray<FString> EnvironmentGalleryStages;
    double PopulationStarted=-1.;
    int32 PopulationOpening[3]={},PopulationSteady[3]={};
    bool bPopulationOpeningRecorded=false;
    FVector NetLanding;
    int32 NetCatchSounds=0;
    bool bNetHookChecked=false;
    FString TutorialClip;
    double TutorialClipAt=0., TutorialMovieAt=0., PointerAt=0.;
    bool bPointerTween=false;
    FVector2D PointerStart;
    int32 ArrivalSounds=0;
    TWeakObjectPtr<AActor> SpawnBlocker;
    bool bGalleryCloseView=false;
    bool bSendGalleryWheel=false;
    double NextGalleryWheel=0.,GalleryReelStarted=0.,GalleryClock=0.;
    int32 GalleryCaptureBase=0;
    TWeakObjectPtr<ACharacter> QTEOracle;
    TWeakObjectPtr<AHumanFishingBeachCrowd> QTECrowd;
    FGuid PersistentShark;
    double OceanClockBefore=0.,StunDeadline=0.;
    bool bAutoQTEClick=false;
    bool bRecordedQTE=false;
    double NextValidationClick=0.;
    bool bMotion=FParse::Param(FCommandLine::Get(),TEXT("HFMotionSmoke"));
    TArray<TWeakObjectPtr<ACharacter>> MotionVisitors;
    bool bRecordMotion=FParse::Param(FCommandLine::Get(),TEXT("HFRecordMotion"));
    TWeakObjectPtr<ACharacter> RecordingOracle;
    int32 DragId=INDEX_NONE,DragBalance=0,DragValue=0,SaleSounds=0;
    FVector2D DragPosition,DragDestination;
    TArray<double> MoonFrameMs;
    TWeakObjectPtr<UWorld> ShaderWarmWorld;
    bool bPausedBeforeWarm=false;
    double DelayBeforeWarm=0;
    TWeakObjectPtr<ACharacter> MoonOracle;
    TWeakObjectPtr<ACameraActor> MoonCamera;
    bool bReadmeCapture=FParse::Param(FCommandLine::Get(),TEXT("HFReadmeCapture"));
    double NextFrame=0;
    int32 DemoFrame=0;
    FString PendingScreenshot;
    double ScreenshotAt=0;
    TWeakObjectPtr<UHumanFishingShopMenu> Shop;
    TWeakObjectPtr<AHumanFishingShark> EquipmentShark;
    TWeakObjectPtr<AHumanFishingJellyshock> DisplayJelly;
    FTransform InitialTail;
    FVector ShotTargetPosition=FVector::ZeroVector;
    UWorld* World() const
    {
        if (GEngine) for (const auto& Context:GEngine->GetWorldContexts())
            if (Context.World() && Context.World()->IsGameWorld()) return Context.World();
        return nullptr;
    }
    void Check(bool Condition,const TCHAR* Message)
    {
        if (!Condition) { bFailed=true; UE_LOG(LogTemp,Error,TEXT("HF_STANDALONE_FAIL %s"),Message); }
        else UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_OK %s"),Message);
    }
    void DriveDoctor(double Now)
    {
        if(!bDoctorDriving || !QTECrowd.IsValid())return;
        auto* W=World();if(!W || W->IsPaused())return;auto* PC=W->GetFirstPlayerController();auto* Fish=PC?PC->GetPawn():nullptr;
        auto* UI=Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;if(!UI)return;
        auto* I=UI->GetInventory();auto* Crowd=QTECrowd.Get();
        if(bDoctorNetTrial && I->GetCatches().Num()>=DoctorBeforeNet+2)
        {
            Check(DoctorSuccesses==6 && DoctorMisses==1 && bDoctorSecondSeen,TEXT("Real Blueprint Net passes six trials after one miss"));
            for(const auto& C:I->GetCatches())if(C.Id!=DoctorLegacyId && C.Type==TEXT("Elijah"))Check(C.Appearance==EHumanFishingCatchAppearance::Ragged,TEXT("Actual Blueprint haul keeps second outfit"));
            Check(!Crowd->LandReeledNet(),TEXT("Completed real Net cannot award twice"));bDoctorDriving=false;Next=Now+.2;return;
        }
        if(!Doctor.IsValid()){Check(false,TEXT("Doctor remains valid until capture"));bDoctorDriving=false;return;}
        auto* Pawn=Doctor.Get();
        if(bDoctorNetTrial && !Crowd->HasActiveReel())return;
        if(bDoctorNetTrial && !bDoctorNetHookChecked)
        {
            bDoctorNetHookChecked=true;Check(Number(Fishing(W),TEXT("LineDurability"))>0,TEXT("Real Blueprint hook initializes actual line durability"));
            Check(Crowd->GetReeledPassenger()!=nullptr,TEXT("Normal passenger stays in the closed Net"));
            Check(!Crowd->LandReeledNet(),TEXT("Real Net cannot skip Doctor trials"));
        }
        if(!DoctorCamera.IsValid())DoctorCamera=W->SpawnActor<ACameraActor>();
        const FVector Center=Pawn->GetActorLocation()+FVector(0,0,15),At=Center+Pawn->GetActorForwardVector()*570+FVector(0,0,45);
        DoctorCamera->SetActorLocation(At);DoctorCamera->SetActorRotation((Center-At).Rotation());DoctorCamera->GetCameraComponent()->SetFieldOfView(62);PC->SetViewTarget(DoctorCamera.Get());Fish->SetActorHiddenInGame(true);
        const bool Second=Pawn->GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_DoctorPhaseTwo");
        if(Second && !bDoctorSecondSeen)
        {
            bDoctorSecondSeen=true;Check(FVector::Dist2D(Pawn->GetActorLocation(),DoctorGoal)>=750.,TEXT("Phase-two warp restores a distant reachable challenge"));
            if(!bDoctorNetTrial){DoctorSecondAt=Now;Crowd->SetActorTickEnabled(false);}
            auto* Actual=Pawn->GetMesh()->GetMaterial(0);
            Check(Actual && Actual->GetMaterial()->GetPathName().Contains(TEXT("/PhaseTwo/")),TEXT("Second outfit uses its own material, not the first outfit MID"));
            Screenshot(bDoctorNetTrial?TEXT("DoctorNetStageTwo1280"):TEXT("DoctorStageTwo1280"));
            if(!bDoctorNetTrial){DoctorClip=TEXT("Encounter");DoctorFrame=0;DoctorNextFrame=Now+1.;DoctorClipUntil=Now+5.;}
        }
        if(Second && !bDoctorNetTrial && DoctorSecondAt>=0. && Now-DoctorSecondAt<(bDoctorMotion?20.2:16.2))
        {
            // Hold only the encounter logic while the actual skeletal component
            // and cape shader continue animating for the multi-angle review.
            const int32 View=FMath::Min(bDoctorMotion?9:7,int32((Now-DoctorSecondAt)/2.));
            const bool Face=View==1;const float Angle=View==2 || View==5?90.f:View==3 || View==9?180.f:View==4 || View==7?35.f:0.f;
            if(bDoctorReview && !DoctorReviewLight.IsValid())
            {
                // Inspection-only fill makes dark cape/skin seams readable.
                // It is never saved into a map or enabled in regular play.
                auto* Light=NewObject<UPointLightComponent>(DoctorCamera.Get());DoctorCamera->AddInstanceComponent(Light);
                Light->SetupAttachment(DoctorCamera->GetRootComponent());Light->SetIntensity(1800.f);Light->SetAttenuationRadius(1000.f);Light->SetCastShadows(false);Light->SetSourceRadius(100.f);Light->RegisterComponent();Light->SetRelativeLocation(FVector(-80,0,100));DoctorReviewLight=Light;
            }
            if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Pawn->GetMesh()->GetAnimInstance()))
            {Anim->SetPreviewWalkSpeed(View==5 || View==6 || View>=8?160.f:0.f);Anim->ShowStruggle(View>=7?FMath::Fmod(Now-DoctorSecondAt,1.7):-1.);}
            if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
            const FVector Look=Pawn->GetActorLocation()+FVector(0,0,Face?72:8);
            const FVector From=Look+Pawn->GetActorForwardVector().RotateAngleAxis(Angle,FVector::UpVector)*(Face?230.f:405.f)+FVector(0,0,Face?5:14);
            DoctorCamera->SetActorLocation(From);DoctorCamera->SetActorRotation((Look-From).Rotation());DoctorCamera->GetCameraComponent()->SetFieldOfView(Face?40:48);
            if(bDoctorMotion && Now-DoctorSecondAt>.3)
            {
                const auto* C=Pawn->GetMesh();const auto& R=C->GetSkeletalMeshAsset()->GetRefSkeleton();const auto& Poses=C->GetComponentSpaceTransforms();TArray<FTransform> Rest;
                for(int32 N=0;N<R.GetNum();++N){const int32 Parent=R.GetParentIndex(N);Rest.Add(Parent==INDEX_NONE?R.GetRefBonePose()[N]:R.GetRefBonePose()[N]*Rest[Parent]);}
                bool Intact=Poses.Num()==Rest.Num();
                for(int32 N=0;Intact && N<Rest.Num();++N)
                {
                    const int32 Parent=R.GetParentIndex(N);
                    Intact=Poses[N].GetScale3D().Equals(Rest[N].GetScale3D(),.001);
                    if(Parent!=INDEX_NONE)Intact&=FMath::Abs(FVector::Distance(Poses[N].GetLocation(),Poses[Parent].GetLocation())-FVector::Distance(Rest[N].GetLocation(),Rest[Parent].GetLocation()))<.05;
                }
                if(!Intact && bDoctorJointsIntact){Check(false,TEXT("Motion preserves every joint distance and bone scale"));bDoctorJointsIntact=false;}
                for(const FName Name:{FName(TEXT("UpperArm_R")),FName(TEXT("UpperLeg_L"))})
                {const int32 B=R.FindBoneIndex(Name);const double Degrees=FMath::RadiansToDegrees(Poses[B].GetRotation().AngularDistance(Rest[B].GetRotation()));
                 if(Name==TEXT("UpperArm_R"))DoctorMaxArmAngle=FMath::Max(DoctorMaxArmAngle,Degrees);else DoctorMaxLegAngle=FMath::Max(DoctorMaxLegAngle,Degrees);}
            }
            if(View!=DoctorReviewView)
            {
                DoctorReviewView=View;
                const TCHAR* Names[]={TEXT("DoctorSecondFront1280"),TEXT("DoctorSecondFace1280"),TEXT("DoctorSecondSide1280"),TEXT("DoctorSecondBack1280"),TEXT("DoctorSecondQuarter1280"),TEXT("DoctorSecondWalkSide1280"),TEXT("DoctorSecondWalkFront1280"),TEXT("DoctorSecondStruggle1280"),TEXT("DoctorSecondMaxFront1280"),TEXT("DoctorSecondMaxBack1280")};
                Screenshot(Names[View],.7);
                if(bDoctorMotion)
                {DoctorClip=View==5?TEXT("MotionWalk"):View==7?TEXT("MotionStruggle"):View==8?TEXT("MotionMaximum"):TEXT("");DoctorFrame=0;DoctorNextFrame=Now+.1;DoctorClipUntil=Now+1.95;}
                const auto* Component=Pawn->GetMesh();const auto& Ref=Component->GetSkeletalMeshAsset()->GetRefSkeleton();TArray<FTransform> Rest;
                for(int32 N=0;N<Ref.GetNum();++N){const int32 Parent=Ref.GetParentIndex(N);Rest.Add(Parent==INDEX_NONE?Ref.GetRefBonePose()[N]:Ref.GetRefBonePose()[N]*Rest[Parent]);}
                const auto& Pose=Component->GetComponentSpaceTransforms();const int32 Chest=Ref.FindBoneIndex(TEXT("Chest"));
                // The swap frame can still contain the previous mesh's pose;
                // check settled animation on the subsequent views.
                if(View>0)for(const FName Name:{FName(TEXT("Neck")),FName(TEXT("Head"))})
                {const int32 Bone=Ref.FindBoneIndex(Name);const auto Expected=Rest[Bone].GetRelativeTransform(Rest[Chest])*Pose[Chest];
                 Check(Pose[Bone].GetLocation().Equals(Expected.GetLocation(),.02) && Pose[Bone].GetScale3D().Equals(Expected.GetScale3D(),.001),TEXT("Second-outfit head/neck retain authored position and scale"));
                 Check(Pose[Bone].GetRotation().AngularDistance(Expected.GetRotation())<FMath::DegreesToRadians(3.5f),TEXT("Second-outfit head motion stays within small nod/turn bounds"));}
            }
            return;
        }
        if(Second && !bDoctorNetTrial && DoctorSecondAt>=0.)
        {
            if(bDoctorMotion)
            {Check(bDoctorJointsIntact,TEXT("All reviewed motion preserves bone scales and joint distances"));Check(DoctorMaxArmAngle>5. && DoctorMaxLegAngle>8.,TEXT("Larger arm and leg motion is present"));UE_LOG(LogTemp,Display,TEXT("HF_DOCTOR_MOTION arm=%.2f leg=%.2f degrees"),DoctorMaxArmAngle,DoctorMaxLegAngle);}
            if(auto* HUD=PC->GetHUD())HUD->bShowHUD=true;
            if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Pawn->GetMesh()->GetAnimInstance())){Anim->SetPreviewWalkSpeed(-1.f);Anim->ShowStruggle(-1.);}
            Crowd->SetActorTickEnabled(true);DoctorSecondAt=-1.;
            if(bDoctorReview){bDoctorDriving=false;bDoctorReviewDone=true;return;}
        }
        const auto* Q=Crowd->GetActiveClickQTE();const auto Phase=Q?Q->Phase:EHumanFishingQTEPhase::Inactive;
        if(Phase!=DoctorPreviousPhase)
        {
            if(Phase==EHumanFishingQTEPhase::Prepare)DoctorTrialWear=Crowd->SampleLineWear(Pawn);
            if(Phase==EHumanFishingQTEPhase::Feedback)
            {
                if(Q->bSucceeded)++DoctorSuccesses;
                else{++DoctorMisses;Check(FMath::Abs(Crowd->SampleLineWear(Pawn)-DoctorTrialWear-45.)<.1,TEXT("One real failed trial costs exactly 45 once"));}
                UE_LOG(LogTemp,Display,TEXT("HF_DOCTOR_TRIAL kind=%d hits=%d errors=%d success=%d"),int(Q->Kind),Q->Clicks,Q->Errors,Q->bSucceeded);
            }
            DoctorPreviousPhase=Phase;
        }
        if(Q && Phase==EHumanFishingQTEPhase::Active && !(DoctorSuccesses==0 && DoctorMisses==0))
        {
            bool Click=Q->Kind==EHumanFishingQTEKind::Burst && Now>=DoctorNextClick;
            if(Q->Kind==EHumanFishingQTEKind::Rhythm)for(int32 N=0;N<4;++N)
                if(Q->Beats[N]==0 && (Q->Window-Q->Left)>=.8*(N+1)-.18 && (Q->Window-Q->Left)<=.8*(N+1)+.12)Click=true;
            if(Click){PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Pressed,1.));PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Released,0.));DoctorNextClick=Now+.18;}
        }
        // Native encounter fixture: the old Blueprint hook state is not active.
        // Its wheel adapter calls StartReeling, so drive this native session
        // directly; the separate Net fixture checks the real wheel/BP adapter.
        if(Now>=DoctorNextWheel && !Q)
        {
            if(bDoctorNetTrial){PC->InputKey(FInputKeyParams(EKeys::MouseScrollUp,IE_Pressed,1.));PC->InputKey(FInputKeyParams(EKeys::MouseWheelAxis,1.,.016,1));PC->InputKey(FInputKeyParams(EKeys::MouseScrollUp,IE_Released,0.));}
            else Crowd->SetReelInput(Pawn,true);
            DoctorNextWheel=Now+.12;
        }
        double Progress=0.;const int32 Result=bDoctorNetTrial?0:Crowd->AdvanceSpecialReel(Pawn,Cast<ACharacter>(Fish),Progress);
        if(Crowd->SampleLineWear(Pawn)>=I->GetLineCapacity() || Result<0)
        {Check(false,TEXT("Max-tier line must complete the actual encounter after one miss"));bDoctorDriving=false;return;}
        if(Result==1)
        {
            Check(DoctorSuccesses==6 && DoctorMisses==1 && bDoctorSecondSeen,TEXT("Both phases require all six trials and survive one miss"));
            const int32 Before=I->GetCatches().Num();bDoctorDriving=false;
            if(bDoctorNetTrial)
            {Check(Crowd->LandReeledNet(),TEXT("Completed Doctor Net lands"));Check(I->GetCatches().Num()==Before+2,TEXT("Doctor and passenger are both stored"));Check(!Crowd->LandReeledNet(),TEXT("Doctor Net cannot award twice"));}
            else
            {Check(UI->TryStoreCatch(TEXT("Elijah")),TEXT("Completed encounter awards a real catch"));DoctorNewId=I->GetCatches().Last().Id;Crowd->ReleaseTarget(Pawn);Pawn->Destroy();}
            for(const auto& C:I->GetCatches())if(C.Id!=DoctorLegacyId && C.Type==TEXT("Elijah"))Check(C.Appearance==EHumanFishingCatchAppearance::Ragged,TEXT("Successful encounter retains second outfit"));
            Next=Now+.2;
        }
    }
    void Screenshot(const TCHAR* Name,double Delay=.75)
    {
        if(bReadmeCapture)return;
        PendingScreenshot=Name;
        if(GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
            PendingScreenshot.ReplaceInline(TEXT("1280"),*FString::FromInt(GEngine->GameViewport->Viewport->GetSizeXY().X));
        ScreenshotAt=FPlatformTime::Seconds()+Delay;
    }
    void CapturePending()
    {
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/Images");
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/(PendingScreenshot+TEXT(".png")),!PendingScreenshot.StartsWith(TEXT("DoctorSecond")),false);
        if (GEngine->GameViewport && GEngine->GameViewport->Viewport)
        { auto Size=GEngine->GameViewport->Viewport->GetSizeXY(); UE_LOG(LogTemp,Display,TEXT("HF_CAPTURE %s %dx%d"),*PendingScreenshot,Size.X,Size.Y); }
        PendingScreenshot.Reset();
        if(bUpdate || bGallery)NextFrame=FPlatformTime::Seconds()+.5;
    }
    void CaptureDemo(double Now)
    {
        if(!TutorialClip.IsEmpty() && Now-TutorialClipAt<3. && Now>=NextFrame && GEngine->GameViewport->Viewport->GetSizeXY().X<=1920)
        {
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/TutorialFrames")/TutorialClip;
            IFileManager::Get().MakeDirectory(*Dir,true);
            const FString Frame=FString::Printf(TEXT("%05d"),DemoFrame++);
            FScreenshotRequest::RequestScreenshot(Dir/(Frame+TEXT(".png")),true,false);
            if(TutorialClip==TEXT("Gallery"))if(auto Viewport=GEngine->GameViewport->GetGameViewportWidget())
            {const auto& G=Viewport->GetCachedGeometry();const auto P=G.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos())/G.GetLocalSize()*FVector2D(GEngine->GameViewport->Viewport->GetSizeXY());
             FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"x\":%.2f,\"y\":%.2f}"),P.X,P.Y),*(Dir/(Frame+TEXT(".json"))));}
            NextFrame=Now+.125;return;
        }
        if(bGallery && Step>=3 && Step<=8 && GEngine->GameViewport->Viewport->GetSizeXY().X<=1920)
        {
            if(Step==3 && !bGalleryCloseView && Now>=Next-2.)
            {
                if(auto* W=World())for(TActorIterator<AHumanFishingGallery> It(W);It;++It)
                {auto* PC=W->GetFirstPlayerController();auto* Camera=PC?Cast<ACameraActor>(PC->GetViewTarget()):nullptr;
                 if(Camera){Camera->SetActorLocation(It->GetActorTransform().TransformPosition(FVector(332.5f,65,215)));
                     Camera->SetActorRotation((It->GetActorTransform().TransformPosition(FVector(332.5f,-290,210))-Camera->GetActorLocation()).Rotation());
                     Screenshot(TEXT("GalleryOracle1280"),.2);}break;}
                bGalleryCloseView=true;
            }
            if(Now<NextFrame)return;
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/ReadmeFrames/pearl-conservatory");
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d.png"),DemoFrame++),true,false);
            NextFrame=Now+.2;return;
        }
        if(bUpdate && Step>=7 && Step<=10)
        {
            if(GEngine->GameViewport->Viewport->GetSizeXY().X>1920)return;
            if(Now<NextFrame)return;
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/ReadmeFrames/click-qte");
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d-ClickQTE.png"),DemoFrame++),false,false);
            NextFrame=Now+.16;return;
        }

        if(bRecordMotion && bMotion && Step>=7 && Step<=10 && RecordingOracle.IsValid())
        {
            if(Now<NextFrame)return;
            const TCHAR* Stage=Step==7?TEXT("Walking"):Step==8?TEXT("Idle"):Step==9?TEXT("Struggling"):TEXT("InWater");
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/OracleMotionFrames");
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d-%s.png"),DemoFrame++,Stage),false,false);
            NextFrame=Now+.10;return;
        }
        if(!bReadmeCapture || !bQuick || Now<NextFrame)return;
        const TCHAR* Clip=Step==2 || Step==3?TEXT("shop-expansion"):
            Step==6 || Step==7?TEXT("jellyshock-stun"):
            Step==9 || Step==10?TEXT("violet-jellyshock"):nullptr;
        if(!Clip)return;
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/ReadmeFrames")/Clip;
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d.png"),DemoFrame++),true,false);
        NextFrame=Now+.08;
    }
    AHumanFishingTravelZone* Zone(UWorld* W,const FName Destination)
    {
        for (TActorIterator<AHumanFishingTravelZone> It(W);It;++It)
            if (It->DestinationMap.GetAssetName()==Destination.ToString()) return *It;
        return nullptr;
    }
    void Enter(UWorld* W,APawn* Fish,FName Destination,bool bTravel)
    {
        auto* Z=Zone(W,Destination); Check(Z!=nullptr,TEXT("Destination has an explicit entrance"));
        if (!Z) return;
        Fish->SetActorLocation(Z->GetActorLocation());
        Check(!UHumanFishingBlueprintLibrary::CanUseFishingInput(Fish),TEXT("Entrance blocks fishing input"));
        if (bTravel) Z->Interact();
    }
    TSharedPtr<SWidget> FindWidget(TSharedRef<SWidget> Root,const FString& Type,const FString& Text=FString())
    {
        if(!Root->GetVisibility().IsVisible())return nullptr;
        if(Root->GetTypeAsString()==Type && (Text.IsEmpty() || StaticCastSharedRef<STextBlock>(Root)->GetText().ToString()==Text))return Root;
        FChildren* Children=Root->GetChildren();
        for(int32 N=0;N<Children->Num();++N)if(auto Found=FindWidget(Children->GetChildAt(N),Type,Text))return Found;
        return nullptr;
    }
    TSharedPtr<SWidget> FindWidget(const FString& Type,const FString& Text=FString())
    {auto Window=GEngine->GameViewport->GetWindow();return Window.IsValid()?FindWidget(Window->GetContent(),Type,Text):nullptr;}
    void Mouse(FVector2D At,bool bDown,bool bUp=false)
    {
        auto& Slate=FSlateApplication::Get();TSet<FKey> Buttons;if(bDown)Buttons.Add(EKeys::LeftMouseButton);
        FPointerEvent Event(0,At,DragPosition,Buttons,(bUp || bDown)?EKeys::LeftMouseButton:EKeys::Invalid,0,FModifierKeysState());
        Slate.SetCursorPos(At);
        if(bUp)Slate.ProcessMouseButtonUpEvent(Event);
        else Slate.ProcessMouseMoveEvent(Event,false);
        DragPosition=At;
    }
    void PointerDrag(FVector2D From,FVector2D To)
    {
        DragPosition=From;Mouse(From,false);auto& Slate=FSlateApplication::Get();TSet<FKey> Pressed;Pressed.Add(EKeys::LeftMouseButton);
        FPointerEvent Down(0,From,From,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState());
        Slate.ProcessMouseButtonDownEvent(GEngine->GameViewport->GetWindow()->GetNativeWindow(),Down);Mouse(From+FVector2D(15,0),true);
        Check(Slate.IsDragDropping(),TEXT("Gallery real pointer drag starts"));PointerStart=From;DragDestination=To;PointerAt=FPlatformTime::Seconds();bPointerTween=true;
    }
    FVector2D BerthCenter(const TCHAR* Number)
    {auto W=FindWidget(TEXT("STextBlock"),Number);while(W && W->GetTypeAsString()!=TEXT("SGalleryBerth"))W=W->GetParentWidget();
     Check(W.IsValid(),TEXT("Real berth geometry is available"));return W?W->GetCachedGeometry().LocalToAbsolute(W->GetCachedGeometry().GetLocalSize()*.5):FVector2D::ZeroVector;}
    void StartTutorialClip(const TCHAR* Clip,double Now)
    {TutorialClip=Clip;TutorialClipAt=Now;NextFrame=Now;DemoFrame=0;}
    void BeginDrag(UHumanFishingInventory* I,int32 Side,bool bShop,bool bAbove=false,bool bOutside=false)
    {
        auto Grid=FindWidget(TEXT("SBackpackGrid"));Check(Grid.IsValid() && !I->GetCatches().IsEmpty(),TEXT("Visible backpack grid accepts real pointer input"));if(!Grid || I->GetCatches().IsEmpty())return;
        const auto& Catch=I->GetCatches()[0];DragId=Catch.Id;const auto G=Grid->GetCachedGeometry();const auto S=G.GetLocalSize();
        const FVector2D Cell(S.X/I->GetColumns(),S.Y/I->GetRows());
        DragPosition=G.LocalToAbsolute(FVector2D((Catch.Cell.X+.5)*Cell.X,(Catch.Cell.Y+.5)*Cell.Y));
        auto& Slate=FSlateApplication::Get();Slate.SetCursorPos(DragPosition);
        TSet<FKey> Pressed;Pressed.Add(EKeys::LeftMouseButton);
        FPointerEvent Down(0,DragPosition,DragPosition,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState());
        Slate.ProcessMouseButtonDownEvent(GEngine->GameViewport->GetWindow()->GetNativeWindow(),Down);
        Mouse(DragPosition+FVector2D(15,0),true);
        DragDestination=bAbove?G.LocalToAbsolute(FVector2D(S.X/2,-20)):
            G.LocalToAbsolute(FVector2D(Side<0?-(bShop?36:94):S.X+(bShop?36:94),S.Y/2));
        if(bOutside)DragDestination=GEngine->GameViewport->GetWindow()->GetPositionInScreen()-FVector2D(20,20);
        Mouse(DragDestination,true);
        Check(Slate.IsDragDropping(),TEXT("Real Slate drag operation started"));
    }
    bool ClickText(const TCHAR* Text)
    {
        auto Label=FindWidget(TEXT("STextBlock"),Text);if(!Label)return false;
        const auto G=Label->GetCachedGeometry();const auto At=G.LocalToAbsolute(G.GetLocalSize()/2);
        Mouse(At,false); // Route the hover transition before pressing the button.
        auto& Slate=FSlateApplication::Get();TSet<FKey> Pressed;Pressed.Add(EKeys::LeftMouseButton);
        FPointerEvent Down(0,At,At,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState());
        Slate.ProcessMouseButtonDownEvent(GEngine->GameViewport->GetWindow()->GetNativeWindow(),Down);Mouse(At,false,true);return true;
    }
    AActor* Fishing(UWorld* W)
    {for(TActorIterator<AActor> It(W);It;++It)if(It->FindFunction(TEXT("StartReeling")) && FindFProperty<FStructProperty>(It->GetClass(),TEXT("FishingWaterMin")))return *It;return nullptr;}
    double Number(AActor* A,const TCHAR* Name)
    {if(!A)return 0.;auto* P=FindFProperty<FNumericProperty>(A->GetClass(),Name);if(!P)return 0.;auto* Data=P->ContainerPtrToValuePtr<void>(A);return P->IsInteger()?double(P->GetSignedIntPropertyValue(Data)):P->GetFloatingPointPropertyValue(Data);}
    void SetNumber(AActor* A,const TCHAR* Name,double Value)
    {if(auto* P=FindFProperty<FNumericProperty>(A->GetClass(),Name)){auto* Data=P->ContainerPtrToValuePtr<void>(A);if(P->IsInteger())P->SetIntPropertyValue(Data,int64(Value));else P->SetFloatingPointPropertyValue(Data,Value);}}
    void ProbeShore(UWorld* W,APawn* Fish,APlayerController* PC)
    {
        auto* A=Fishing(W);Check(A!=nullptr,TEXT("Fishing Blueprint is present"));if(!A)return;
        auto VectorField=[&](const TCHAR* Name){auto* P=FindFProperty<FStructProperty>(A->GetClass(),Name);return P?*P->ContainerPtrToValuePtr<FVector>(A):FVector::ZeroVector;};
        const auto Min=VectorField(TEXT("FishingWaterMin")),Max=VectorField(TEXT("FishingWaterMax"));
        Check(Min.Y<=-2999 && Max.Y>=2999,TEXT("Fishing bounds cover the expanded 6000-unit coast"));
        for(float Y:{-2400.f,0.f,2400.f})
        {
            const auto* Route=UNavigationSystemV1::FindPathToLocationSynchronously(W,FVector(1450,Y,60),FVector(120,Y,0));
            Check(Route && Route->IsValid() && !Route->IsPartial(),TEXT("Expanded coastal lane has a complete navigation path"));
            Fish->SetActorLocation(FVector(-500,Y,-10));PC->SetControlRotation(FRotator(-20,0,0));
            if(auto* Character=Cast<ACharacter>(Fish))Character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
            if(auto* F=A->FindFunction(TEXT("BeginFishingAim")))A->ProcessEvent(F,nullptr);
            if(auto* F=A->FindFunction(TEXT("UpdateAim")))A->ProcessEvent(F,nullptr);
            const auto End=VectorField(TEXT("CastEnd"));
            Check(Number(A,TEXT("Phase"))==1 && FMath::Abs(End.Y-Y)<200 && End.X>0,TEXT("Aim reaches sand at each expanded coastal section"));
            if(auto* F=A->FindFunction(TEXT("ResetFishing")))A->ProcessEvent(F,nullptr);
        }
    }
    void SelectFirstBackpack(UHumanFishingInventory* Inventory)
    {
        auto Grid=FindWidget(TEXT("SBackpackGrid"));Check(Grid.IsValid() && !Inventory->GetCatches().IsEmpty(),TEXT("Gallery exposes a usable backpack"));if(!Grid || Inventory->GetCatches().IsEmpty())return;
        const auto& Catch=Inventory->GetCatches()[0];const auto G=Grid->GetCachedGeometry();
        const FVector2D Cell(G.GetLocalSize().X/Inventory->GetColumns(),G.GetLocalSize().Y/Inventory->GetRows());
        const auto At=G.LocalToAbsolute(FVector2D((Catch.Cell.X+.5)*Cell.X,(Catch.Cell.Y+.5)*Cell.Y));
        Mouse(At,false);TSet<FKey> Buttons;Buttons.Add(EKeys::LeftMouseButton);FPointerEvent Down(0,At,At,Buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
        FSlateApplication::Get().ProcessMouseButtonDownEvent(GEngine->GameViewport->GetWindow()->GetNativeWindow(),Down);Mouse(At,false,true);
    }
    bool Tick(float Delta)
    {
        const double Now=FPlatformTime::Seconds();
        if(bMoon && Step==6 && Delta>0 && Delta<.25f)MoonFrameMs.Add(Delta*1000.);
        if (Now-Started>(bDoctorEncounter?240.:bDoctor?150.:600.)) { Check(false,TEXT("Fixture timed out")); Finish(); return false; }
        if(GShaderCompilingManager)
        {
            // Uncooked -game sessions do not have the editor's shader finalize tick.
            GShaderCompilingManager->ProcessAsyncResults(true,false);
            if(GShaderCompilingManager->IsCompiling())
            {
                if(!ShaderWarmWorld.IsValid())if(auto* Warm=World())
                {ShaderWarmWorld=Warm;bPausedBeforeWarm=Warm->IsPaused();DelayBeforeWarm=FMath::Max(0.,Next-Now);UGameplayStatics::SetGamePaused(Warm,true);}
                return true;
            }
            if(ShaderWarmWorld.IsValid())
            {UGameplayStatics::SetGamePaused(ShaderWarmWorld.Get(),bPausedBeforeWarm);ShaderWarmWorld.Reset();Next=Now+DelayBeforeWarm;}
        }
        const bool bCapturedStill=!PendingScreenshot.IsEmpty() && Now>=ScreenshotAt;
        if(bCapturedStill)CapturePending();
        if(bPointerTween)Mouse(FMath::Lerp(PointerStart,DragDestination,FMath::Clamp((Now-PointerAt)/1.2,0.,1.)),true);
        CaptureDemo(Now);
        if((bDoctor || bDoctorEncounter) && !bCapturedStill && !DoctorClip.IsEmpty() && Now>=DoctorNextFrame && Now<DoctorClipUntil)
        {
            const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/Images/DoctorFrames")/DoctorClip;
            IFileManager::Get().MakeDirectory(*Dir,true);
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%04d.png"),DoctorFrame++),false,false);
            DoctorNextFrame=Now+.18;
        }
        if(bGallery && bAutoQTEClick && QTECrowd.IsValid() && QTECrowd->GetActiveClickQTE() && !bRecordedQTE)
        {StartTutorialClip(TEXT("QTE"),Now);bRecordedQTE=true;}
        if((bUpdate || bGallery || bNet) && bAutoQTEClick && QTECrowd.IsValid())
            if(const auto* Q=QTECrowd->GetActiveClickQTE();Q && Q->Phase==EHumanFishingQTEPhase::Active && Now>=NextValidationClick)
                if(auto* PC=World()?World()->GetFirstPlayerController():nullptr)
                {PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Pressed,1.));PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Released,0.));NextValidationClick=Now+.22;}
        if((bGallery || bNet) && bSendGalleryWheel && Now>=NextGalleryWheel)
            if(auto* Controller=World()?World()->GetFirstPlayerController():nullptr)
            {Controller->InputKey(FInputKeyParams(EKeys::MouseScrollUp,IE_Pressed,1.));Controller->InputKey(FInputKeyParams(EKeys::MouseWheelAxis,1.,Delta,1));Controller->InputKey(FInputKeyParams(EKeys::MouseScrollUp,IE_Released,0.));NextGalleryWheel=Now+.32;}
        if(bDoctorEncounter)DriveDoctor(Now);
        if(bDoctorReviewDone){Finish();return false;}
        if (Now<Next) return true;
        UWorld* W=World(); if (!W || !W->GetGameInstance()) return true;
        auto* PC=UGameplayStatics::GetPlayerController(W,0);
        auto* Fish=PC?PC->GetPawn():nullptr;
        auto* UI=Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;
        auto* I=W->GetGameInstance()->GetSubsystem<UHumanFishingInventory>();
        auto* Save=W->GetGameInstance()->GetSubsystem<UHumanFishingSaveSubsystem>();
        const FName Level(*UGameplayStatics::GetCurrentLevelName(W));
        if (!PC || !I || !Save) return true;
        if(bDoctorEncounter)
        {
            if(Step==0){Check(Save->StartSlot(W,0,true),TEXT("Create isolated two-stage slot"));++Step;Next=Now+3.;return true;}
            if(!UI && Step!=11)return true;
            const auto* P=UI?UI->GetCatalog()->Types.Find(TEXT("Elijah")):nullptr;
            auto Call=[&](const TCHAR* Name)
            {auto* A=Fishing(W);auto* Function=A?A->FindFunction(Name):nullptr;Check(Function!=nullptr,TEXT("Doctor fixture finds Blueprint function"));if(Function)A->ProcessEvent(Function,nullptr);};
            auto Vector=[&](const TCHAR* Name,FVector Value)
            {auto* A=Fishing(W);auto* Property=A?FindFProperty<FStructProperty>(A->GetClass(),Name):nullptr;Check(Property!=nullptr,TEXT("Doctor fixture finds Blueprint vector"));if(Property)*Property->ContainerPtrToValuePtr<FVector>(A)=Value;};
            auto NetMesh=[&]()->UStaticMeshComponent*
            {if(!QTECrowd.IsValid() || !UI)return nullptr;TArray<UStaticMeshComponent*> Parts;QTECrowd->GetComponents(Parts);for(auto* C:Parts)if(C->GetStaticMesh()==UI->GetCatalog()->NetMesh || C->GetStaticMesh()==UI->GetCatalog()->ClosedNetMesh)return C;return nullptr;};
            switch(Step)
            {
            case 1:
                if(Level!=Save->ShoreLevel)return true;
                Check(P && P->PhaseTwoMesh && P->PhaseTwoPortrait,TEXT("Both outfits and portraits are installed"));
                if(!bDoctorMotion)
                {I->SetSeaweed(10000);for(int N=0;N<7;++N)I->BuyBraidedLine();for(int N=0;N<4;++N)I->BuyBackpackUpgrade();
                 Check(I->GetLineCapacity()==210,TEXT("Use actual maximum line"));I->TryAddCatch(TEXT("Elijah"),{3,3});DoctorLegacyId=I->GetCatches().Last().Id;}
                UGameplayStatics::OpenLevel(W,Save->MoonlitRuinsLevel);break;
            case 2:
                if(Level!=Save->MoonlitRuinsLevel)return true;
                Check(Save->EnterDeveloperMode(W),TEXT("Begin isolated scripted arrivals"));
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C){QTECrowd=*C;for(TActorIterator<ACharacter> A(W,C->PedestrianClass);A;++A)A->Destroy();}
                Fish->SetActorLocation(FVector(-450,0,-120));PC->ConsoleCommand(TEXT("hf.dev spawn Elijah"));break;
            case 3:
                for(TActorIterator<ACharacter> A(W);A;++A)if(QTECrowd->GetCatchType(*A)==TEXT("Elijah"))Doctor=*A;
                Check(Doctor.IsValid(),TEXT("Spawn the actual Doctor"));if(!Doctor.IsValid()){Finish();return false;}
                if(bDoctorMotion)
                {
                    auto* C=Doctor->GetMesh();C->EmptyOverrideMaterials();C->SetSkeletalMeshAsset(P->PhaseTwoMesh.Get());
                    if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(C->GetAnimInstance())){Anim->Configure(P);Anim->SetDoctorPhaseTwo(true);}
                    if(auto* AI=Cast<AAIController>(Doctor->GetController()))AI->StopMovement();Doctor->GetCharacterMovement()->DisableMovement();
                    Doctor->SetActorLocationAndRotation(FVector(650,0,80.15),FRotator(0,180,0));QTECrowd->SetActorTickEnabled(false);
                    bDoctorDriving=bDoctorSecondSeen=true;DoctorSecondAt=Now;break;
                }
                DoctorGoal=FVector(140,0,80.15);Doctor->SetActorLocation(DoctorGoal+FVector(20,0,0));
                QTECrowd->BeginReelSession(Doctor.Get(),Cast<ACharacter>(Fish),DoctorGoal);
                Check(FVector::Dist2D(Doctor->GetActorLocation(),DoctorGoal)>=750.,TEXT("Point-blank hook warps to a distant NavMesh location"));
                bDoctorDriving=true;DoctorSuccesses=DoctorMisses=0;DoctorPreviousPhase=EHumanFishingQTEPhase::Inactive;break;
            case 4:
                if(bDoctorDriving){Next=Now+.2;return true;}if(DoctorNewId==INDEX_NONE){Finish();return false;}
                I->BuyNet();I->BuyBait(EHumanFishingBait::HundredDollarBill,2);I->EquipNet();I->ReserveSelectedBait();
                {auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);FNavLocation Sand;Check(Nav && Nav->ProjectPointToNavigation(FVector(500,0,0),Sand,FVector(150)),TEXT("Doctor Net uses reachable open sand"));NetLanding=Sand.Location;}
                Fish->SetActorLocation(FVector(-300,NetLanding.Y,-40));PC->SetControlRotation(FRotator(0,0,0));
                {auto* A=Fishing(W);SetNumber(A,TEXT("Phase"),2);SetNumber(A,TEXT("PhaseTime"),W->GetTimeSeconds()-2.);SetNumber(A,TEXT("CastDuration"),.1);Vector(TEXT("CastEnd"),NetLanding);Call(TEXT("UpdateBaitFlight"));}
                Check(NetMesh()!=nullptr,TEXT("Actual Blueprint deploys Doctor Net"));break;
            case 5:
                Call(TEXT("ResetFishing"));I->EquipNet();I->ToggleBait();I->ToggleBait();Check(I->ReserveSelectedBait(),TEXT("Reserve purchased bait for Doctor Net"));
                PC->ConsoleCommand(TEXT("hf.dev spawn Worker"));PC->ConsoleCommand(TEXT("hf.dev spawn Elijah"));
                {ACharacter* Candidate=nullptr;double Interest=0.;QTECrowd->ObserveBait(9001,NetLanding,FVector(140,NetLanding.Y,0),1.,Candidate,Interest);
                 auto* A=Fishing(W);SetNumber(A,TEXT("CastId"),9001);Vector(TEXT("CastEnd"),NetLanding);SetNumber(A,TEXT("Phase"),3);}
                UE_LOG(LogTemp,Display,TEXT("HF_DOCTOR_NET_BAIT %s net=%s"),*QTECrowd->GetReelPrompt(nullptr,TEXT("not baited")),*GetNameSafe(NetMesh()));break;
            case 6:
                for(const FName Type:{FName(TEXT("Worker")),FName(TEXT("Elijah"))})for(TActorIterator<ACharacter> A(W);A;++A)if(QTECrowd->GetCatchType(*A)==Type)
                {if(auto* AI=Cast<AAIController>(A->GetController()))AI->StopMovement();A->SetActorLocation(NetLanding+FVector(0,Type==TEXT("Worker")?-25:25,A->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2));}
                break;
            case 7:
                Doctor=QTECrowd->GetNetHookTarget();Check(Doctor.IsValid() && QTECrowd->GetCatchType(Doctor.Get())==TEXT("Elijah"),TEXT("Doctor becomes Net lead even when he enters second"));
                UE_LOG(LogTemp,Display,TEXT("HF_DOCTOR_NET_STATE %s lead=%s"),*QTECrowd->GetReelPrompt(nullptr,TEXT("not baited")),*GetNameSafe(Doctor.Get()));
                if(!Doctor.IsValid()){Finish();return false;}DoctorGoal=FVector(140,NetLanding.Y,80.15);
                DoctorBeforeNet=I->GetCatches().Num();PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Pressed,1.));PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Released,0.));
                bDoctorNetTrial=bDoctorDriving=true;bDoctorSecondSeen=false;DoctorSuccesses=DoctorMisses=0;DoctorPreviousPhase=EHumanFishingQTEPhase::Inactive;break;
            case 8:
                if(bDoctorDriving){Next=Now+.2;return true;}
                DoctorAwards.Reset();for(const auto& C:I->GetCatches())if(C.Id!=DoctorLegacyId)DoctorAwards.Add(C);
                Check(DoctorAwards.Num()==3,TEXT("Both encounters keep unique awards"));Check(Save->LeaveDeveloperMode(W),TEXT("Leave scripted-arrival sandbox"));break;
            case 9:
                if(Level!=Save->MoonlitRuinsLevel)return true;
                for(const auto& C:DoctorAwards){Check(I->TryAddCatchWithAppearance(C.Type,C.Size,C.Appearance),TEXT("Restore validated awards after sandbox checkpoint"));Check(I->GetCatches().Last().Id==C.Id,TEXT("Restored award preserves capture ID"));}
                UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 10:
                if(Level!=Save->OceanLevel)return true;
                I->BuyExhibitSlot();Check(I->DepositExhibit(DoctorNewId,0),TEXT("Store new outfit in actual conservatory"));
                Check(Save->Flush() && Save->ReturnToMenu(W),TEXT("Save v12 collection"));break;
            case 11:
                if(Level!=Save->MenuLevel)return true;Check(Save->StartSlot(W,0,false),TEXT("Continue v12 collection"));break;
            case 12:
                if(Level!=Save->OceanLevel)return true;
                Check(I->FindCatch(DoctorLegacyId) && I->FindCatch(DoctorLegacyId)->Appearance==EHumanFishingCatchAppearance::Original,TEXT("Old catch keeps full outfit"));
                Check(I->GetExhibits().Num()==1 && I->GetExhibits()[0].Catch.Appearance==EHumanFishingCatchAppearance::Ragged,TEXT("Saved exhibit keeps second outfit"));
                Check(UI->GetCatalog()->GetCatchSeaweedValue(I->GetExhibits()[0].Catch)==900,TEXT("Doctor reward is 900 seaweed"));
                for(TActorIterator<AHumanFishingGallery> G(W);G;++G)
                {auto* Camera=W->SpawnActor<ACameraActor>();const auto T=G->GetActorTransform();const FVector At=T.TransformPosition(FVector(332,-290,210)),Position=T.TransformPosition(FVector(-220,-100,240));
                 Camera->SetActorLocation(Position);Camera->SetActorRotation((At-Position).Rotation());Camera->GetCameraComponent()->SetFieldOfView(62);PC->SetViewTarget(Camera);Fish->SetActorHiddenInGame(true);}
                Screenshot(TEXT("DoctorExhibit1280"));break;
            case 13:Finish();return false;
            }
            ++Step;Next=Now+(Step==6?.25:Step==7?.35:2.);return true;
        }
        if(bDoctor)
        {
            if(Step==0){Check(Save->StartSlot(W,0,true),TEXT("Create isolated Doctor slot"));++Step;Next=Now+3.;return true;}
            if((!UI && Step!=11) || (Step==1 && Level!=Save->ShoreLevel) || (Step>=2 && Step<=8 && Level!=Save->MoonlitRuinsLevel) || ((Step==9 || Step==10 || Step==12) && Level!=Save->OceanLevel) || (Step==11 && Level!=Save->MenuLevel))return true;
            auto* Catalog=UI?UI->GetCatalog():nullptr;const auto* Profile=Catalog?Catalog->Types.Find(TEXT("Elijah")):nullptr;
            auto View=[&](bool Close,float Azimuth=0.f)
            {
                if(!Doctor.IsValid())return;
                if(!DoctorCamera.IsValid())DoctorCamera=W->SpawnActor<ACameraActor>();
                const FVector Center=Doctor->GetActorLocation()+FVector(0,0,Close?72:10);
                const FVector At=Center+Doctor->GetActorForwardVector().RotateAngleAxis(Azimuth,FVector::UpVector)*(Close?290.f:610.f)+FVector(0,0,Close?8.f:42.f);
                DoctorCamera->SetActorLocation(At);DoctorCamera->SetActorRotation((Center-At).Rotation());DoctorCamera->GetCameraComponent()->SetFieldOfView(Close?48:62);
                PC->SetViewTarget(DoctorCamera.Get());Fish->SetActorHiddenInGame(true);
            };
            auto Clip=[&](const TCHAR* Name){DoctorClip=Name;DoctorFrame=0;DoctorNextFrame=Now+1.3;DoctorClipUntil=Now+3.8;};
            float Delay=2.f;
            switch(Step)
            {
            case 1:
                Check(Profile && Profile->DisplayName.ToString()==TEXT("The Doctor"),TEXT("Legacy Elijah entry displays The Doctor"));
                Check(Profile && Profile->bAnimatedCape && Profile->bAnimatedOracleArms,TEXT("Doctor enables held-prop arms and masked cape wind"));
                Check(Profile && I->TryAddCatch(TEXT("Elijah"),Profile->Size),TEXT("Store a catch with the legacy identifier"));
                if(!I->GetCatches().IsEmpty())DoctorLegacyId=I->GetCatches().Last().Id;
                Check(Save->Flush(),TEXT("Save legacy catch before appearance review"));UGameplayStatics::OpenLevel(W,Save->MoonlitRuinsLevel);break;
            case 2:
                Check(Save->EnterDeveloperMode(W),TEXT("Enter isolated appearance review"));
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)P->Destroy();
                Fish->SetActorLocation(FVector(450,0,60));PC->ConsoleCommand(TEXT("hf.dev spawn Elijah"));break;
            case 3:
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                {C->SetActorTickEnabled(false);for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)if(C->GetCatchType(*P)==TEXT("Elijah"))Doctor=*P;}
                Check(Doctor.IsValid(),TEXT("Legacy developer ID spawns the new Doctor in Ruins"));
                if(Doctor.IsValid())
                {
                    if(auto* AI=Cast<AAIController>(Doctor->GetController()))AI->StopMovement();
                    Doctor->GetCharacterMovement()->DisableMovement();Doctor->SetActorLocationAndRotation(FVector(650,0,80.15),FRotator(0,180,0));
                    Check(Doctor->GetMesh()->GetSkeletalMeshAsset() && Doctor->GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Doctor"),TEXT("Actual pawn uses SK_Doctor"));
                    if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Doctor->GetMesh()->GetAnimInstance()))Anim->SetPreviewWalkSpeed(0);
                }
                Fish->SetActorLocation(FVector(-450,0,-120));
                View(false,-25.f);Screenshot(TEXT("DoctorIdle1280"));Clip(TEXT("Idle"));Delay=4.4f;break;
            case 4:
                DoctorClip.Reset();View(true);Screenshot(TEXT("DoctorFace1280"));
                if(Doctor.IsValid())
                {
                    auto* Component=Doctor->GetMesh();const auto& Ref=Component->GetSkeletalMeshAsset()->GetRefSkeleton();
                    TArray<FTransform> Rest;for(int32 N=0;N<Ref.GetNum();++N)
                    {const int32 Parent=Ref.GetParentIndex(N);Rest.Add(Parent==INDEX_NONE?Ref.GetRefBonePose()[N]:Ref.GetRefBonePose()[N]*Rest[Parent]);}
                    const auto& Pose=Component->GetComponentSpaceTransforms();const int32 Chest=Ref.FindBoneIndex(TEXT("Chest"));
                    for(const FName Name:{FName(TEXT("Neck")),FName(TEXT("Head"))})
                    {const int32 Bone=Ref.FindBoneIndex(Name);const auto Expected=Rest[Bone].GetRelativeTransform(Rest[Chest])*Pose[Chest];
                     Check(Pose[Bone].GetLocation().Equals(Expected.GetLocation(),.02) && Pose[Bone].GetScale3D().Equals(Expected.GetScale3D(),.001),TEXT("Head/neck retain authored position and scale relative to Chest"));
                     Check(Pose[Bone].GetRotation().AngularDistance(Expected.GetRotation())<FMath::DegreesToRadians(3.5f),TEXT("Rigid head motion stays within small nod/turn bounds"));}
                }
                break;
            case 5:
                if(Doctor.IsValid())if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Doctor->GetMesh()->GetAnimInstance()))Anim->SetPreviewWalkSpeed(160);
                View(false,135.f);Screenshot(TEXT("DoctorWalk1280"));Clip(TEXT("Walk"));Delay=4.4f;break;
            case 6:
                if(Doctor.IsValid())if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Doctor->GetMesh()->GetAnimInstance())){Anim->SetPreviewWalkSpeed(0);Anim->BeginNetStruggle();}
                View(false,25.f);Screenshot(TEXT("DoctorStruggle1280"));Clip(TEXT("Struggle"));Delay=4.4f;break;
            case 7:
                DoctorClip.Reset();if(Doctor.IsValid())if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(Doctor->GetMesh()->GetAnimInstance()))Anim->ClearFishingAction();
                Check(Save->LeaveDeveloperMode(W),TEXT("Restore original catch after review"));break;
            case 8:UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 9:
                I->SetSeaweed(1000);Check(I->BuyExhibitSlot(),TEXT("Prepare one real display berth"));
                Check(I->DepositExhibit(DoctorLegacyId,0),TEXT("Legacy catch transfers to display without changing ID"));break;
            case 10:
                {AHumanFishingGallery* G=nullptr;for(TActorIterator<AHumanFishingGallery> It(W);It;++It)G=*It;
                 Check(G && G->GetDisplayComponentCount()==1,TEXT("Doctor renders in the gallery"));}
                Check(Save->Flush() && Save->ReturnToMenu(W),TEXT("Save Doctor display and return to menu"));break;
            case 11:Check(Save->StartSlot(W,0,false),TEXT("Continue legacy identifier save"));break;
            case 12:
                Check(I->GetExhibits().Num()==1 && I->GetExhibits()[0].Catch.Id==DoctorLegacyId && I->GetExhibits()[0].Catch.Type==TEXT("Elijah"),TEXT("Save/continue preserves display catch ID and legacy type"));
                Check(Profile && Profile->DisplayName.ToString()==TEXT("The Doctor"),TEXT("Continued legacy catch retains new display name"));Finish();return false;
            }
            ++Step;Next=Now+Delay;return true;
        }
        if(bEnvironment)
        {
            if(Step==0){Check(Save->StartSlot(W,0,true),TEXT("Create isolated environment review slot"));++Step;Next=Now+3.;return true;}
            if((Step==1 && Level!=Save->ShoreLevel) || (Step>1 && Level!=Save->OceanLevel) || !UI)return true;
            AHumanFishingGallery* G=nullptr;for(TActorIterator<AHumanFishingGallery> It(W);It;++It)G=*It;
            auto View=[&](const TCHAR* Name,FVector Position,FVector Target,bool Local=true)
            {
                Check(G!=nullptr,TEXT("Gallery exists in the actual game"));if(!G)return;
                if(!EnvironmentCamera.IsValid())EnvironmentCamera=W->SpawnActor<ACameraActor>();
                auto* Camera=EnvironmentCamera.Get();const auto T=G->GetActorTransform();
                const FVector P=Local?T.TransformPosition(Position):Position,At=Local?T.TransformPosition(Target):Target;
                Camera->SetActorLocation(P);Camera->SetActorRotation((At-P).Rotation());Camera->GetCameraComponent()->SetFieldOfView(72);
                PC->SetViewTarget(Camera);Fish->SetActorLocation(T.TransformPosition(FVector(450,0,170)));Fish->SetActorHiddenInGame(true);
                if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;Screenshot(Name);
            };
            auto GroundAndAisle=[&](int32 Capacity)
            {
                Check(G && I->GetExhibitCapacity()==Capacity,TEXT("Actual gallery has the expected capacity"));if(!G)return;
                TArray<UStaticMeshComponent*> Meshes;G->GetComponents(Meshes);int32 Foundations=0;double Lowest=0.;bool Grounded=true;
                for(auto* C:Meshes)if(C->GetMaterial(0) && C->GetMaterial(0)->GetName().Contains(TEXT("M_GalleryPlinth")))
                {++Foundations;const double Z=C->Bounds.Origin.Z-C->Bounds.BoxExtent.Z;Lowest=FMath::Min(Lowest,Z);Grounded&=Z<=-1800.1;}
                Check(Foundations>0 && Grounded,TEXT("Every gallery foundation embeds into the seabed"));
                bool Aisle=true;
                const auto* FishCharacter=Cast<ACharacter>(Fish);const auto* FishCapsule=FishCharacter?FishCharacter->GetCapsuleComponent():nullptr;
                const float Radius=FishCapsule?FishCapsule->GetScaledCapsuleRadius():35.f,HalfHeight=FishCapsule?FishCapsule->GetScaledCapsuleHalfHeight():75.f;
                if(Capacity)for(float Y:{-65.f,0.f,65.f})
                {FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(GalleryArtAisle),false,Fish);
                 const auto T=G->GetActorTransform();const float Last=165.f+((Capacity+1)/2)*335.f;
                 Aisle&=!W->SweepSingleByChannel(Hit,T.TransformPosition(FVector(-260,Y,165)),T.TransformPosition(FVector(Last-180,Y,165)),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(Radius,HalfHeight),Params);}
                Check(Aisle,TEXT("Three capsule sweeps clear the visible central swimming aisle"));
                TArray<UPointLightComponent*> Lights;G->GetComponents(Lights);int32 Shadows=0;for(auto* L:Lights)Shadows+=L->CastShadows;
                Check(Shadows==0,TEXT("Pearl accent lights do not add dynamic shadow maps"));
                EnvironmentGalleryStages.Add(FString::Printf(TEXT("{\"capacity\":%d,\"foundations\":%d,\"lowest_base_z\":%.2f,\"grounded\":%s,\"aisle_clear\":%s,\"pearl_lights\":%d}"),Capacity,Foundations,Lowest,Grounded?TEXT("true"):TEXT("false"),Aisle?TEXT("true"):TEXT("false"),Lights.Num()));
            };
            switch(Step)
            {
            case 1:I->SetSeaweed(100000);UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 2:GroundAndAisle(0);View(TEXT("AtmosphereGallery0"),FVector(-600,-700,130),FVector(-210,0,35));break;
            case 3:Check(I->BuyExhibitSlot(),TEXT("Unlock the first supported gallery berth"));break;
            case 4:GroundAndAisle(1);View(TEXT("AtmosphereGallery1"),FVector(-450,-1250,300),FVector(330,0,160));break;
            case 5:
                while(I->GetExhibitCapacity()<12)Check(I->BuyExhibitSlot(),TEXT("Buy the remaining real berths"));
                {int32 Slot=0;for(const FName Type:{FName(TEXT("TideOracle")),FName(TEXT("AstralNavigator")),FName(TEXT("MoonCurator")),FName(TEXT("Farmer")),FName(TEXT("RelicSurveyor")),FName(TEXT("BeachTourist")),FName(TEXT("BusinessMan")),FName(TEXT("Worker")),FName(TEXT("AnimatedWoman")),FName(TEXT("Diver")),FName(TEXT("Lifeguard")),FName(TEXT("DeliveryRider"))})
                 {const auto& Profile=UI->GetCatalog()->Types[Type];Check(I->TryAddCatch(Type,Profile.Size),TEXT("Prepare an actual catalog display"));const int32 Id=I->GetCatches().Last().Id;Check(I->DepositExhibit(Id,Slot++),TEXT("Transfer the real catch to its berth"));}}break;
            case 6:GroundAndAisle(12);Check(G && G->GetDisplayComponentCount()==12,TEXT("All twelve original character models render"));View(TEXT("AtmosphereGalleryExterior"),FVector(1100,-1850,800),FVector(1100,0,170));break;
            case 7:View(TEXT("AtmosphereGalleryInterior"),FVector(-460,0,260),FVector(1500,0,220));break;
            case 8:View(TEXT("AtmosphereGalleryGround"),FVector(600,-1000,70),FVector(850,0,0));break;
            case 9:View(TEXT("AtmosphereDeepWithGallery"),FVector(2300,-2400,-380),FVector(0,250,-1270),false);break;
            case 10:
                FFileHelper::SaveStringToFile(TEXT("{\"stages\":[")+FString::Join(EnvironmentGalleryStages,TEXT(","))+TEXT("]}"),*(FPaths::ProjectSavedDir()/TEXT("Validation/EnvironmentGalleryRuntime.json")));
                Finish();return false;
            }
            ++Step;Next=Now+2.;return true;
        }
        if(bPopulation)
        {
            if(Step==0){Check(Save->StartSlot(W,0,true),TEXT("Create isolated population slot"));++Step;Next=Now+3.;return true;}
            const FName Maps[]={Save->ShoreLevel,Save->CoveLevel,Save->MoonlitRuinsLevel};const int32 Region=Step-1;
            if(Level!=Maps[Region])return true;
            AHumanFishingBeachCrowd* Crowd=nullptr;for(TActorIterator<AHumanFishingBeachCrowd> It(W);It;++It)Crowd=*It;
            if(!Crowd){Check(false,TEXT("Population map has a crowd director"));Finish();return false;}
            int32 Count=0;for(TActorIterator<ACharacter> It(W,Crowd->PedestrianClass);It;++It)if(!It->IsActorBeingDestroyed())++Count;
            if(PopulationStarted<0.)
            {
                const int32 Caps[]={8,12,18},Opening[]={0,8,12};const float Low[]={10,7,4},High[]={16,10,7};
                Check(Crowd->MaxPedestrians==Caps[Region] && Crowd->InitialVisitors==Opening[Region] && Crowd->SpawnIntervalMin==Low[Region] && Crowd->SpawnIntervalMax==High[Region],TEXT("Actual map uses progressive population settings"));
                PopulationStarted=W->GetTimeSeconds();W->GetWorldSettings()->SetTimeDilation(2.f);
            }
            const double Elapsed=W->GetTimeSeconds()-PopulationStarted;
            if(Elapsed>=5. && !bPopulationOpeningRecorded)
            {
                PopulationOpening[Region]=Count;bPopulationOpeningRecorded=true;
                if(Region>0)Check(Count>=Crowd->InitialVisitors,TEXT("Opening wave actually reaches its target"));
                UE_LOG(LogTemp,Display,TEXT("HF_POPULATION_OPENING %s %d"),*Level.ToString(),Count);
            }
            Check(Count<=Crowd->MaxPedestrians,TEXT("Live population stays below its cap"));
            if(Elapsed<50.){Next=Now+1.;return true;}
            PopulationSteady[Region]=Count;W->GetWorldSettings()->SetTimeDilation(1.f);
            UE_LOG(LogTemp,Display,TEXT("HF_POPULATION_STEADY %s %d"),*Level.ToString(),Count);
            if(Region<2)
            {PopulationStarted=-1.;bPopulationOpeningRecorded=false;++Step;UGameplayStatics::OpenLevel(W,Maps[Region+1]);Next=Now+3.;return true;}
            Check(PopulationOpening[0]<PopulationOpening[1] && PopulationOpening[1]<PopulationOpening[2],TEXT("Opening population: Shore < Cove < Ruins"));
            Check(PopulationSteady[0]<PopulationSteady[1] && PopulationSteady[1]<PopulationSteady[2],TEXT("Observed arrivals: Shore < Cove < Ruins"));
            const FString Report=FString::Printf(TEXT("{\"opening\":[%d,%d,%d],\"after_50_game_seconds\":[%d,%d,%d],\"caps\":[8,12,18]}"),PopulationOpening[0],PopulationOpening[1],PopulationOpening[2],PopulationSteady[0],PopulationSteady[1],PopulationSteady[2]);
            FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Validation/BeachPopulationRuntime.json")));Finish();return false;
        }
        if(bNet)
        {
            if(Step>0 && (!UI || Level!=Save->ShoreLevel))return true;
            auto Call=[&](const TCHAR* Name){auto* A=Fishing(W);auto* F=A?A->FindFunction(Name):nullptr;Check(F!=nullptr,TEXT("Merged fishing function exists"));if(F)A->ProcessEvent(F,nullptr);};
            auto Vector=[&](const TCHAR* Name,FVector V){auto* A=Fishing(W);if(auto* P=A?FindFProperty<FStructProperty>(A->GetClass(),Name):nullptr)*P->ContainerPtrToValuePtr<FVector>(A)=V;};
            auto NetMesh=[&]()->UStaticMeshComponent*
            {if(auto* Crowd=QTECrowd.Get()){TArray<UStaticMeshComponent*> Meshes;Crowd->GetComponents(Meshes);for(auto* M:Meshes)if(M->GetStaticMesh() && M->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Net")))return M;}return nullptr;};
            UE_LOG(LogTemp,Display,TEXT("HF_NET_STEP %d"),Step);
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated Net integration slot"));break;
            case 1:
                Save->EnterDeveloperMode(W);I->SetSeaweed(6000);Check(I->BuyNet(),TEXT("Buy reusable Net through the merged inventory"));
                Check(I->BuyBait(EHumanFishingBait::HundredDollarBill,2),TEXT("Buy consumable net bait"));while(!I->IsLineMaxed())I->BuyBraidedLine();
                for(TActorIterator<AHumanFishingBeachCrowd> It(W);It;++It)QTECrowd=*It;
                Check(QTECrowd.IsValid(),TEXT("Merged beach crowd exists"));
                Check(UI->GetCatalog()->NetMesh && UI->GetCatalog()->ClosedNetMesh && UI->GetCatalog()->NetPortrait,TEXT("Catalog retains all three Net assets"));
                Check(UI->GetCatalog()->Types.Contains(TEXT("TideOracle")),TEXT("Local Moonlit Ruins catalog retained"));
                PC->ConsoleCommand(TEXT("hf.dev spawn Worker"),true);PC->ConsoleCommand(TEXT("hf.dev spawn Diver"),true);break;
            case 2:
                if(auto* Crowd=QTECrowd.Get())
                {
                    auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);FNavLocation Sand;
                    Check(Nav && Nav->ProjectPointToNavigation(FVector(500,0,0),Sand,FVector(150,150,150)),TEXT("Net lands on reachable sand"));NetLanding=Sand.Location;
                    Fish->SetActorLocation(FVector(-300,NetLanding.Y,-40));PC->SetControlRotation(FRotator(0,0,0));I->EquipNet();
                    Check(I->ReserveSelectedBait(),TEXT("Deploy reservation uses reusable Net"));
                    auto* A=Fishing(W);SetNumber(A,TEXT("Phase"),2);SetNumber(A,TEXT("PhaseTime"),W->GetTimeSeconds()-2.);SetNumber(A,TEXT("CastDuration"),.1);Vector(TEXT("CastEnd"),NetLanding);Call(TEXT("UpdateBaitFlight"));
                    Check(NetMesh()!=nullptr && Crowd->GetCastBait()==EHumanFishingBait::Dollar,TEXT("Merged flight Blueprint deploys Net and offers free bait"));
                    Check(Number(A,TEXT("Phase"))==1,TEXT("Net deployment returns to aim without losing local cast flow"));
                }break;
            case 3:
                Call(TEXT("ResetFishing"));I->EquipNet();I->ToggleBait();I->ToggleBait();Check(I->ReserveSelectedBait(),TEXT("Reserve one purchased bill for Net"));
                if(auto* Crowd=QTECrowd.Get())
                {
                    ACharacter* Candidate=nullptr;double Interest=0.;Crowd->ObserveBait(1001,NetLanding,FVector(100,NetLanding.Y,0),1.,Candidate,Interest);
                    int32 N=0;for(TActorIterator<ACharacter> It(W);It;++It)if(Crowd->GetCatchType(*It)==TEXT("Worker") || Crowd->GetCatchType(*It)==TEXT("Diver"))
                    {if(auto* AI=Cast<AAIController>(It->GetController()))AI->StopMovement();It->SetActorLocation(NetLanding+FVector(0,(N++?25.:-25.),It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.));}
                    Check(N==2,TEXT("Two real registered visitors enter the baited Net"));
                    auto* A=Fishing(W);SetNumber(A,TEXT("CastId"),1001);Vector(TEXT("CastEnd"),NetLanding);SetNumber(A,TEXT("Phase"),3);
                }break;
            case 4:
                if(auto* Crowd=QTECrowd.Get())
                {
                    Check(Crowd->GetNetHookTarget()!=nullptr,TEXT("Actual collision overlap populates the Net"));
                    Check(I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==1,TEXT("Two occupants consume only one bait"));
                    PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Pressed,1.));PC->InputKey(FInputKeyParams(EKeys::LeftMouseButton,IE_Released,0.));
                    for(TActorIterator<ACharacter> It(W);It;++It)if(Crowd->GetCatchType(*It)==TEXT("Diver"))Check(!Crowd->NeedsWaterContact(*It),TEXT("Trapped diver retains the teammate's shore restraint"));
                    GalleryCaptureBase=I->GetLifetimeCatchCount();GalleryReelStarted=Now;bSendGalleryWheel=true;bAutoQTEClick=true;
                    if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))for(int32 E=int32(EHumanFishingSFX::CatchWhite);E<=int32(EHumanFishingSFX::CatchRed);++E)NetCatchSounds+=Audio->GetPlayedCount(EHumanFishingSFX(E));
                    Screenshot(TEXT("MergedNetHook1280"));
                }break;
            case 5:
                if(!bNetHookChecked)
                {
                    bNetHookChecked=true;
                    Check(Number(Fishing(W),TEXT("Phase"))==6 || Number(Fishing(W),TEXT("Phase"))==7,TEXT("Real click invokes FromNet hook branch on the next input tick"));
                    Check(QTECrowd.IsValid() && QTECrowd->GetReeledPassenger()!=nullptr,TEXT("Second visitor attaches to closed Net"));
                    Check(Number(Fishing(W),TEXT("LineDurability"))>0,TEXT("Hooked Net uses actual local line durability"));
                }
                if(I->GetLifetimeCatchCount()<GalleryCaptureBase+2 && Now-GalleryReelStarted<65.){Next=Now+.5;return true;}
                Check(I->GetLifetimeCatchCount()==GalleryCaptureBase+2,TEXT("Sparse wheel input and click QTE haul two unique catches"));
                Check(I->GetCatches().Num()==2 && I->GetCatches()[0].Id!=I->GetCatches()[1].Id,TEXT("Two backpack entries retain unique capture IDs"));
                Check(NetMesh()==nullptr,TEXT("Completed Net is removed exactly once"));
                Check(I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==1,TEXT("Landing and reset do not charge another bait"));
                Check(I->GetSelectedBait()==EHumanFishingBait::Net,TEXT("Reusable Net selected for next cast"));
                if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI)){int32 Sounds=0;for(int32 E=int32(EHumanFishingSFX::CatchWhite);E<=int32(EHumanFishingSFX::CatchRed);++E)Sounds+=Audio->GetPlayedCount(EHumanFishingSFX(E));Check(Sounds==NetCatchSounds+1,TEXT("Two-person haul plays exactly one rarity celebration"));}
                bSendGalleryWheel=false;bAutoQTEClick=false;Screenshot(TEXT("MergedNetHaul1280"));break;
            case 6:
                if(auto* Crowd=QTECrowd.Get())
                {
                    // Natural visitors spawned before developer mode can still
                    // wander into the reused trap. Keep this refund case empty.
                    for(TActorIterator<ACharacter> It(W);It;++It)if(!Crowd->GetCatchType(*It).IsNone())
                    {if(auto* AI=Cast<AAIController>(It->GetController()))AI->StopMovement();It->SetActorLocation(FVector(1600,0,It->GetActorLocation().Z));}
                    NetLanding.Y+=650.;
                    Check(Crowd->PlaceNet(NetLanding),TEXT("Reusable net can be placed again"));I->ToggleBait();I->ToggleBait();Check(I->ReserveSelectedBait(),TEXT("Reserve remaining bill"));
                    UE_LOG(LogTemp,Display,TEXT("HF_NET_CANCEL before raw=%d available=%d active=%d phase=%.0f"),I->GetProgress().HundredDollarBillCount,I->GetBaitCount(EHumanFishingBait::HundredDollarBill),I->HasActiveBaitUse(),Number(Fishing(W),TEXT("Phase")));
                    ACharacter* C=nullptr;double Interest=0.;Crowd->ObserveBait(1002,NetLanding,FVector(100,NetLanding.Y,0),1.,C,Interest);
                    Check(Crowd->GetNetHookTarget()==nullptr,TEXT("Refund fixture has no hooked visitor"));
                    SetNumber(Fishing(W),TEXT("Phase"),3);UHumanFishingBlueprintLibrary::PrepareFishingPause(Fishing(W));
                    UE_LOG(LogTemp,Display,TEXT("HF_NET_CANCEL after raw=%d available=%d active=%d phase=%.0f target=%s"),I->GetProgress().HundredDollarBillCount,I->GetBaitCount(EHumanFishingBait::HundredDollarBill),I->HasActiveBaitUse(),Number(Fishing(W),TEXT("Phase")),*GetNameSafe(Crowd->GetNetHookTarget()));
                    Check(NetMesh()==nullptr,TEXT("Merged ResetFishing cancels baited Net"));Check(I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==1,TEXT("Unhooked cancel refunds reservation once"));
                    Check(!Crowd->LandReeledNet(),TEXT("Repeated landing cannot duplicate captures"));
                }
                Check(I->GetProgress().IsValid(),TEXT("Combined progress validates"));Finish();return false;
            }
            ++Step;Next=Now+(Step==4?.35:Step==5?.5:1.);return true;
        }
        if(bOnboarding)
        {
            if(Step>0 && !UI)return true;
            if(Step>=1 && Step<=7 && Level!=Save->ShoreLevel)return true;
            if(Step>=8 && Level!=Save->OceanLevel)return true;
            auto* T=UHumanFishingTutorial::Get(UI);auto* Threat=W->GetGameInstance()->GetSubsystem<UHumanFishingOceanThreatSubsystem>();
            UE_LOG(LogTemp,Display,TEXT("HF_ONBOARDING_STEP %d"),Step);
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated onboarding slot"));break;
            case 1:
                Check(T && T->IsEnabled(),TEXT("New game enables contextual tutorials"));
                Fish->SetActorLocation(FVector(-500,0,-10));PC->SetControlRotation(FRotator(-20,0,0));
                if(auto* C=Cast<ACharacter>(Fish)){C->GetCharacterMovement()->StopMovementImmediately();C->GetCharacterMovement()->SetMovementMode(MOVE_Flying);}break;
            case 2:
                Check(T && T->Active() && T->Active()->Id==TEXT("Cast") && UGameplayStatics::IsGamePaused(W),TEXT("First shoreline encounter pauses for cast tutorial"));
                if(T){TutorialMovieAt=T->MovieTime();Check(T->GetAtlas()!=nullptr,TEXT("Cast teaching atlas loads"));}Screenshot(TEXT("TutorialCast1280"));break;
            case 3:
                Check(T && T->MovieTime()>TutorialMovieAt+1.,TEXT("Teaching animation advances while gameplay is paused"));
                if(T){T->Dismiss();T->Request(TEXT("Cast"));}Check(!UGameplayStatics::IsGamePaused(W),TEXT("Continue restores gameplay"));break;
            case 4:
                Check(T && !T->Active() && I->GetProgress().TutorialSeen.Contains(TEXT("Cast")),TEXT("Completed contextual tutorial does not repeat"));
                if(T)T->SetEnabled(false);
                if(auto* A=Fishing(W)){if(auto* F=A->FindFunction(TEXT("BeginFishingAim")))A->ProcessEvent(F,nullptr);if(auto* F=A->FindFunction(TEXT("UpdateAim")))A->ProcessEvent(F,nullptr);}
                StartTutorialClip(TEXT("Cast"),Now);break;
            case 5:
                if(auto* A=Fishing(W)){Check(Number(A,TEXT("Phase"))==1,TEXT("Cast demonstration begins with actual aim"));if(auto* F=A->FindFunction(TEXT("TryCastBait")))A->ProcessEvent(F,nullptr);}break;
            case 6:
                Check(Number(Fishing(W),TEXT("Phase"))>=2,TEXT("Teaching demonstration launches real bait"));TutorialClip.Reset();
                if(auto* A=Fishing(W))if(auto* F=A->FindFunction(TEXT("ResetFishing")))A->ProcessEvent(F,nullptr);
                if(T){T->SetEnabled(true);T->Preview(TEXT("QTE"));}Screenshot(TEXT("TutorialQTE1280"));break;
            case 7:
                Check(T && T->IsModalOpen() && T->GetAtlas(),TEXT("QTE tutorial can be replayed from help"));
                if(T){T->Dismiss();T->SetEnabled(false);}Save->Flush();UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 8:
                I->SetSeaweed(100);Check(I->BuyExhibitSlot(),TEXT("Purchase a real first gallery berth"));
                Check(I->TryAddCatch(TEXT("Farmer"),UI->GetCatalog()->Types[TEXT("Farmer")].Size),TEXT("Prepare first display tutorial catch"));
                if(T)T->SetEnabled(true);
                for(TActorIterator<AHumanFishingGallery> It(W);It;++It){Fish->SetActorLocation(It->ConsoleLocation());It->OpenGallery();break;}break;
            case 9:
                Check(T && T->Active() && T->Active()->Id==TEXT("Gallery") && UI->IsGalleryOpen() && UGameplayStatics::IsGamePaused(W),TEXT("Contextual gallery movie appears inside the paused management menu"));
                if(T)Check(T->GetAtlas()!=nullptr,TEXT("Gallery teaching atlas loads"));Screenshot(TEXT("TutorialGallery1280"));break;
            case 10:
                {auto Grid=FindWidget(TEXT("SBackpackGrid"));if(Grid && !I->GetCatches().IsEmpty())
                 {const auto G=Grid->GetCachedGeometry();const auto& C=I->GetCatches()[0];PointerDrag(G.LocalToAbsolute(FVector2D((C.Cell.X+.5)*G.GetLocalSize().X/I->GetColumns(),(C.Cell.Y+.5)*G.GetLocalSize().Y/I->GetRows())),BerthCenter(TEXT("01")));bPointerTween=false;Mouse(DragDestination,true);Mouse(DragDestination,false,true);}
                 Check(I->GetCatches().IsEmpty() && I->GetExhibits().Num()==1 && T && !T->Active(),TEXT("Successful real deposit completes and dismisses gallery coaching"));}
                if(T)T->SetEnabled(false);Check(ClickText(TEXT("Close (Esc)")),TEXT("Close tutorial gallery restores normal game input"));
                Fish->SetActorLocation(FVector(0,1600,-900));if(Threat)Threat->AdvanceValidationClock(60.);break;
            case 11:
                if(I->GetProgress().OceanThreat.Sharks.IsEmpty() && Now-Started<90.){Next=Now+.25;return true;}
                {FVector P;float Left=0.;Check(Threat && Threat->GetArrivalCue(P,Left) && Left>0,TEXT("An arrival cue refers to a successfully spawned shark"));
                 Check(Threat && Threat->GetSwimBounds().IsInside(P),TEXT("Arrival is inside the playable ocean"));
                 for(TActorIterator<AHumanFishingShark> It(W);It;++It)if(It->ManagedId.IsValid()){PC->SetControlRotation((It->GetActorLocation()-Fish->GetActorLocation()).Rotation());Check(PC->LineOfSightTo(*It),TEXT("Spawned shark has a clear approach route"));}
                 if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))ArrivalSounds=Audio->GetPlayedCount(EHumanFishingSFX::SharkArrival);
                 Check(ArrivalSounds==1,TEXT("Exactly one alert follows a real arrival"));Screenshot(TEXT("SharkArrival1280"));}break;
            case 12:
                if(Threat)Threat->AdvanceValidationClock(12.);
                for(TActorIterator<AHumanFishingShark> It(W);It;++It)if(It->ManagedId.IsValid()){Threat->Defeat(It->ManagedId);It->Destroy();}
                {auto* A=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(A);A->SetRootComponent(Box);Box->SetBoxExtent(FVector(10000));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();SpawnBlocker=A;}
                if(Threat)Threat->AdvanceValidationClock(400.);break;
            case 13:
                {FVector P;float Left=0;Check(I->GetProgress().OceanThreat.Sharks.IsEmpty() && !Threat->GetArrivalCue(P,Left),TEXT("Failed spawn produces no ghost record or directional alert"));
                 if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Check(Audio->GetPlayedCount(EHumanFishingSFX::SharkArrival)==ArrivalSounds,TEXT("Failed retries stay silent"));}
                if(SpawnBlocker.IsValid())SpawnBlocker->Destroy();Finish();return false;
            }
            ++Step;Next=Now+(Step==5?1.:Step==6?2.5:(Step==2 || Step==9)?3.:2.);return true;
        }
        if(bGallery)
        {
            if(Step>0 && Step!=8 && !UI)return true;
            if((Step==1 && Level!=Save->ShoreLevel) || (Step>=2 && Step<=7 && Level!=Save->OceanLevel) ||
               (Step==8 && Level!=Save->MenuLevel) || (Step==10 && Level!=Save->CoveLevel) || (Step>=11 && Level!=Save->MoonlitRuinsLevel))return true;
            UE_LOG(LogTemp,Display,TEXT("HF_GALLERY_STEP %d"),Step);
            auto FindGallery=[&]()->AHumanFishingGallery*{for(TActorIterator<AHumanFishingGallery> It(W);It;++It)return *It;return nullptr;};
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated gallery slot"));break;
            case 1:
                I->SetSeaweed(6000);while(!I->IsLineMaxed())Check(I->BuyBraidedLine(),TEXT("Purchase each line tier normally"));
                Check(I->GetLineCapacity()==210,TEXT("Two new line levels reach 210"));
                for(int32 N=0;N<4;++N)Check(I->BuyExhibitSlot(),TEXT("Buy one exhibit berth at a time"));
                {int32 Slot=0;for(const FName Type:{FName(TEXT("TideOracle")),FName(TEXT("AstralNavigator")),FName(TEXT("MoonCurator")),FName(TEXT("Farmer")),FName(TEXT("BeachTourist"))})
                 {const auto& Profile=UI->GetCatalog()->Types[Type];Check(I->TryAddCatch(Type,Profile.Size),TEXT("Prepare a real catalog catch"));const int32 Id=I->GetCatches().Last().Id;if(Slot<4)Check(I->DepositExhibit(Id,Slot),TEXT("Move the original catch into a berth"));++Slot;}}
                Save->Flush();UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 2:
                if(auto* Gallery=FindGallery())
                {Check(Gallery->GetDisplayComponentCount()==4,TEXT("Four stored people render with actual game meshes"));
                 auto* Camera=W->SpawnActor<ACameraActor>();Camera->SetActorLocation(Gallery->GetActorTransform().TransformPosition(FVector(-650,0,260)));
                 Camera->SetActorRotation((Gallery->GetActorTransform().TransformPosition(FVector(650,0,190))-Camera->GetActorLocation()).Rotation());Camera->GetCameraComponent()->SetFieldOfView(65);PC->SetViewTarget(Camera);Fish->SetActorHiddenInGame(true);}
                else Check(false,TEXT("Persistent gallery exists in Deep Ocean"));
                Screenshot(TEXT("GalleryOverview1280"));break;
            case 3:
                if(auto* Gallery=FindGallery()){Fish->SetActorLocation(Gallery->ConsoleLocation());Gallery->OpenGallery();}
                break;
            case 4:
                Check(UGameplayStatics::IsGamePaused(W),TEXT("Gallery management pauses the world"));GalleryClock=I->GetProgress().OceanThreat.Clock;
                Check(ClickText(TEXT("Add berth 5")),TEXT("Actual upgrade button accepts pointer input"));
                Check(I->GetExhibitCapacity()==5,TEXT("Management purchase adds exactly one berth"));Screenshot(TEXT("GalleryMenu1280"));break;
            case 5:
                {auto Grid=FindWidget(TEXT("SBackpackGrid"));const auto G=Grid->GetCachedGeometry();const auto& C=I->GetCatches()[0];
                 PointerDrag(G.LocalToAbsolute(FVector2D((C.Cell.X+.5)*G.GetLocalSize().X/I->GetColumns(),(C.Cell.Y+.5)*G.GetLocalSize().Y/I->GetRows())),BerthCenter(TEXT("05")));StartTutorialClip(TEXT("Gallery"),Now);}break;
            case 6:
                bPointerTween=false;Mouse(DragDestination,false,true);
                Check(I->GetExhibits().Num()==5 && I->GetCatches().IsEmpty(),TEXT("Deposit frees backpack without cloning"));
                {auto Grid=FindWidget(TEXT("SBackpackGrid"));const auto G=Grid->GetCachedGeometry();PointerDrag(BerthCenter(TEXT("01")),G.LocalToAbsolute(FVector2D(1.55*G.GetLocalSize().X/I->GetColumns(),1.55*G.GetLocalSize().Y/I->GetRows())));}break;
            case 7:
                bPointerTween=false;Mouse(DragDestination,false,true);TutorialClip.Reset();
                Check(I->GetExhibits().Num()==4 && I->GetCatches().Num()==1 && I->GetCatches()[0].Type==TEXT("TideOracle"),TEXT("Original person returns to the backpack"));
                {PointerDrag(BerthCenter(TEXT("02")),BerthCenter(TEXT("03")));bPointerTween=false;Mouse(DragDestination,true);Mouse(DragDestination,false,true);
                 const auto E=I->GetExhibits();Check(E.ContainsByPredicate([](const auto& V){return V.Slot==2 && V.Catch.Type==TEXT("AstralNavigator");}),TEXT("Real pointer swaps occupied berths"));}
                Check(FMath::Abs(I->GetProgress().OceanThreat.Clock-GalleryClock)<.05,TEXT("Shark clock freezes while the gallery is open"));
                Check(ClickText(TEXT("Close (Esc)")) && !UGameplayStatics::IsGamePaused(W),TEXT("Close restores gameplay"));
                Check(Save->Flush() && Save->ReturnToMenu(W),TEXT("Save v9 display collection and return to menu"));break;
            case 8:Check(Save->StartSlot(W,0,false),TEXT("Continue the v9 display save"));break;
            case 9:
                if(Level!=Save->OceanLevel){Next=Now+.2;return true;}
                Check(I->GetExhibitCapacity()==5 && I->GetExhibits().Num()==4 && I->GetLineCapacity()==210,TEXT("Continue preserves displays and new line levels"));
                UGameplayStatics::OpenLevel(W,Save->CoveLevel);break;
            case 10:ProbeShore(W,Fish,PC);UGameplayStatics::OpenLevel(W,Save->MoonlitRuinsLevel);break;
            case 11:
                ProbeShore(W,Fish,PC);Save->EnterDeveloperMode(W);I->RedeemCatches(UI->GetCatalog());PC->ConsoleCommand(TEXT("hf.dev spawn Worker"),true);
                for(TActorIterator<AHumanFishingBeachCrowd> It(W);It;++It)QTECrowd=*It;
                for(TActorIterator<ACharacter> It(W);It;++It)if(QTECrowd.IsValid() && QTECrowd->GetCatchType(*It)==TEXT("Worker")){QTEOracle=*It;break;}
                if(auto* Crowd=QTECrowd.Get();Crowd && QTEOracle.IsValid())
                {
                    auto* A=Fishing(W);Check(A!=nullptr,TEXT("Actual fishing Blueprint available for scroll regression"));if(!A)break;
                    PC->ConsoleCommand(TEXT("Log LogTemp Verbose"));
                    const float Y=Fish->GetActorLocation().Y;
                    FNavLocation Goal,Start;auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
                    Check(Nav && Nav->ProjectPointToNavigation(FVector(120,Y,0),Goal,FVector(100,100,150)),TEXT("Expanded coast has a reachable shoreline landing"));
                    Check(Nav && Nav->ProjectPointToNavigation(FVector(1450,Y,0),Start,FVector(400,400,150)),TEXT("Hook fixture starts on clear sand rather than inside a tree"));
                    QTEOracle->SetActorLocation(Start.Location+FVector(0,0,QTEOracle->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.));Crowd->BeginReelSession(QTEOracle.Get(),Cast<ACharacter>(Fish),Goal.Location);QTEOracle->GetCharacterMovement()->MaxWalkSpeed=220.f;
                    const auto* Route=UNavigationSystemV1::FindPathToLocationSynchronously(W,QTEOracle->GetActorLocation(),Goal.Location,QTEOracle.Get());
                    Check(Route && Route->IsValid() && !Route->IsPartial(),TEXT("Expanded edge links the visitor to the shoreline"));
                    if(auto* P=FindFProperty<FObjectPropertyBase>(A->GetClass(),TEXT("ShoreHuman")))P->SetObjectPropertyValue_InContainer(A,QTEOracle.Get());
                    SetNumber(A,TEXT("Phase"),6);SetNumber(A,TEXT("Interest"),100);SetNumber(A,TEXT("LineCapacity"),210);SetNumber(A,TEXT("LineDurability"),210);
                    GalleryCaptureBase=I->GetLifetimeCatchCount();GalleryReelStarted=Now;bSendGalleryWheel=true;bAutoQTEClick=true;
                }
                else Check(false,TEXT("Worker encounter is present"));break;
            case 12:
                Check(Number(Fishing(W),TEXT("Phase"))==7 && Number(Fishing(W),TEXT("LineDurability"))>0,TEXT("Sparse .32-second touchpad pulses keep the real reel session"));
                Check(QTEOracle.IsValid() && QTEOracle->GetActorLocation().X<1300,TEXT("Sparse pulses actually move the hooked visitor"));
                bSendGalleryWheel=false;break;
            case 13:
                Check(Number(Fishing(W),TEXT("Phase"))==7 && Number(Fishing(W),TEXT("LineDurability"))>0,TEXT("Stopping scroll pauses without an unexplained escape"));
                bSendGalleryWheel=true;break;
            case 14:
                if(I->GetLifetimeCatchCount()==GalleryCaptureBase && Now-GalleryReelStarted<40.)
                {UE_LOG(LogTemp,Display,TEXT("HF_REEL_DIAGNOSTIC phase=%.0f line=%.1f target=%s qte=%d prompt=%s"),Number(Fishing(W),TEXT("Phase")),Number(Fishing(W),TEXT("LineDurability")),QTEOracle.IsValid()?*QTEOracle->GetActorLocation().ToString():TEXT("gone"),QTECrowd.IsValid()&&QTECrowd->GetActiveClickQTE()?1:0,QTECrowd.IsValid()?*QTECrowd->GetReelPrompt(QTEOracle.Get(),TEXT("Pulling")):TEXT("none"));Next=Now+.5;return true;}
                Check(I->GetLifetimeCatchCount()==GalleryCaptureBase+1,TEXT("Resume and click QTEs finish one successful capture"));
                if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Check(Audio->GetPlayedCount(EHumanFishingSFX::QTESuccess)>0,TEXT("Continuous scroll resumes after successful click QTE"));
                bSendGalleryWheel=false;bAutoQTEClick=false;Screenshot(TEXT("TouchpadCatch1280"));break;
            case 15:Finish();return false;
            }
            ++Step;Next=Now+(Step==12?3.:Step==3?4.:2.);return true;
        }
        if(bUpdate)
        {
            if(Step>0 && !UI)return true;
            if((Step==1 && Level!=Save->ShoreLevel) || (Step>=2 && Step<=4 && Level!=Save->OceanLevel) ||
                (Step>=5 && Step<=12 && Level!=Save->MoonlitRuinsLevel) || (Step==13 && Level!=Save->OceanLevel))return true;
            UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_UPDATE_STEP %d"),Step);
            auto* Threat=W->GetGameInstance()->GetSubsystem<UHumanFishingOceanThreatSubsystem>();
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated update slot"));break;
            case 1:
                I->SetSeaweed(1000);Check(I->BuyMoonlitRuinsKey(),TEXT("Purchase moon key normally"));Save->Flush();
                UGameplayStatics::OpenLevel(W,Save->OceanLevel);break;
            case 2:
                Check(Threat!=nullptr,TEXT("Persistent ocean director exists"));
                if(Threat)Threat->AdvanceValidationClock(60.);
                Fish->SetActorLocation(FVector(0,2050,-850));PC->SetControlRotation(FRotator(0,90,0));break;
            case 3:
                if(I->GetProgress().OceanThreat.Sharks.IsEmpty()){Next=Now+.5;return true;}
                Check(I->GetProgress().OceanThreat.Sharks.Num()==1,TEXT("Only one distant arrival after elapsed time"));
                for(TActorIterator<AHumanFishingShark> It(W);It;++It)if(It->ManagedId.IsValid())
                {PersistentShark=It->ManagedId;It->ApplyStun(180.f);Check(It->GetStunTimeRemaining()>179.f,TEXT("Blue capsule duration supports three minutes"));break;}
                OceanClockBefore=I->GetProgress().OceanThreat.Clock;
                StunDeadline=I->GetProgress().OceanThreat.Sharks[0].StunnedUntil;Save->Flush();
                for(float Z:{-700.f,-850.f,-1050.f})
                {
                    Fish->SetActorLocation(FVector(0,2050,Z));FHitResult Hit;
                    Fish->SetActorLocation(FVector(0,2600,Z),true,&Hit);
                    if(Hit.bBlockingHit)UE_LOG(LogTemp,Error,TEXT("HF_GATE_BLOCK %s component=%s at=%s"),Hit.GetActor()?*Hit.GetActor()->GetPathName():TEXT("none"),Hit.GetComponent()?*Hit.GetComponent()->GetPathName():TEXT("none"),*Hit.ImpactPoint.ToString());
                    Check(!Hit.bBlockingHit && Fish->GetActorLocation().Y>2550,TEXT("Fish reaches moon gate directly from the front"));
                }
                Fish->SetActorLocation(FVector(0,2400,-850));Screenshot(TEXT("MoonGateFront1280"));break;
            case 4:
                Check(!UI->GetTravelPrompt().IsEmpty(),TEXT("Screen-space entrance instruction is present"));
                if(auto* Z=Zone(W,Save->MoonlitRuinsLevel))
                {TArray<UTextRenderComponent*> Texts;Z->GetComponents(Texts);
                 for(auto* C:Texts){Check(!C->IsVisible(),TEXT("Nearby world label does not overlap the HUD instruction"));}
                 Z->Interact();}break;
            case 5:
                Check(I->GetProgress().OceanThreat.Clock>OceanClockBefore,TEXT("Ocean clock advances on the beach"));
                Check(I->GetProgress().OceanThreat.Sharks.Num()==1 && I->GetProgress().OceanThreat.Sharks[0].Id==PersistentShark,TEXT("Travel retains the same shark"));
                Check(FMath::Abs(I->GetProgress().OceanThreat.Sharks[0].StunnedUntil-StunDeadline)<.1,TEXT("Travel retains stun deadline"));
                Save->EnterDeveloperMode(W);PC->ConsoleCommand(TEXT("hf.dev spawn TideOracle"),true);
                for(TActorIterator<AHumanFishingBeachCrowd> It(W);It;++It)QTECrowd=*It;
                for(TActorIterator<ACharacter> It(W);It;++It)if(It->GetMesh()->GetSkeletalMeshAsset()==UI->GetCatalog()->Types[TEXT("TideOracle")].BeachMesh){QTEOracle=*It;break;}
                Check(QTECrowd.IsValid() && QTEOracle.IsValid(),TEXT("Oracle QTE encounter is ready"));
                if(QTECrowd.IsValid() && QTEOracle.IsValid())
                {
                    if(auto* AI=Cast<AAIController>(QTEOracle->GetController()))AI->StopMovement();
                    QTEOracle->GetCharacterMovement()->DisableMovement();
                    QTEOracle->SetActorRotation(FRotator::ZeroRotator);
                    const FVector Here=QTEOracle->GetActorLocation();
                    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
                    QTECrowd->BeginReelSession(QTEOracle.Get(),Cast<ACharacter>(Fish),FVector(50,Here.Y,-10));QTECrowd->SetReelInput(QTEOracle.Get(),true);
                    auto* Camera=W->SpawnActor<ACameraActor>(Here+FVector(600,220,230),FRotator::ZeroRotator);
                    Camera->SetActorRotation((Here+FVector(0,0,5)-Camera->GetActorLocation()).Rotation());Camera->GetCameraComponent()->SetFieldOfView(49);PC->SetViewTarget(Camera);
                    Fish->SetActorHiddenInGame(true);
                }break;
            case 6:
                if(!QTECrowd.IsValid() || !QTECrowd->GetActiveClickQTE()){Next=Now+.1;return true;}
                Check(QTECrowd->GetActiveClickQTE()->Required==6,TEXT("Moon QTE requests six clicks"));
                bAutoQTEClick=true;Screenshot(TEXT("ClickQTE1280"),.8);break;
            case 7:
                bAutoQTEClick=false;
                if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Check(Audio->GetPlayedCount(EHumanFishingSFX::QTESuccess)==1,TEXT("Actual left mouse presses complete one QTE"));
                if(QTECrowd.IsValid())QTECrowd->SetReelInput(QTEOracle.Get(),true);break;
            case 8:
                if(!QTECrowd.IsValid() || !QTECrowd->GetActiveClickQTE()){Next=Now+.1;return true;}
                Check(QTECrowd->FilterReelWheel(),TEXT("QTE consumes scroll inertia"));
                if(QTECrowd.IsValid())
                {double Progress=0.;Check(QTECrowd->AdvanceSpecialReel(QTEOracle.Get(),Cast<ACharacter>(Fish),Progress)==0,TEXT("Auto-paused QTE does not cancel the fishing route"));}
                break;
            case 9:
                if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Check(Audio->GetPlayedCount(EHumanFishingSFX::QTEFail)==1,TEXT("Timeout produces exactly one failure cue"));
                if(QTECrowd.IsValid())QTECrowd->ReleaseTarget(QTEOracle.Get());
                HumanFishingAudio::Play(UI,EHumanFishingSFX::CatchGold);break;
            case 10:HumanFishingAudio::Play(UI,EHumanFishingSFX::CatchRed);Screenshot(TEXT("OracleAnimatedArms1280"));break;
            case 11:Check(Save->LeaveDeveloperMode(W),TEXT("Restore checkpoint after isolated encounter"));break;
            case 12:Enter(W,Fish,Save->OceanLevel,true);break;
            case 13:
                Check(I->GetProgress().OceanThreat.Sharks.Num()==1,TEXT("Returning does not add another shark"));
                for(TActorIterator<AHumanFishingShark> It(W);It;++It)if(It->ManagedId==PersistentShark)
                {Check(It->GetStunTimeRemaining()>100.f,TEXT("Restored shark remains stunned"));
                 It->Defeat();Check(I->GetProgress().OceanThreat.Sharks.IsEmpty(),TEXT("Violet removes the persistent individual"));break;}
                Check(I->GetProgress().OceanThreat.NextArrival-I->GetProgress().OceanThreat.Clock>359.,TEXT("Violet delays all reinforcements by six minutes"));
                Save->Flush();
                if(auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                {Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport();}break;
            case 14:
                if(auto Scroll=FindWidget(TEXT("SScrollBox")))StaticCastSharedPtr<SScrollBox>(Scroll)->ScrollToEnd();
                Screenshot(TEXT("MoonKeyShop1280"),1.);break;
            case 15:if(Shop.IsValid())Shop->RemoveFromParent();Finish();return false;
            }
            ++Step;Next=Now+((Step==7 || Step==9 || Step==11)?4.5:2.);return true;
        }
        if(bMotion)
        {
            if(Step>0 && (Level!=Save->ShoreLevel || !UI))return true;
            UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_MOTION_STEP %d"),Step);
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated motion-check slot"));break;
            case 1:
                {
                    Fish->SetActorLocation(FVector(-400,0,-20));
                    auto* Class=LoadClass<AActor>(nullptr,TEXT("/Game/HumanFishing/Fishing/BP_ShoreFishing.BP_ShoreFishing_C"));
                    AActor* Fishing=nullptr;for(TActorIterator<AActor> A(W,Class);A;++A){Fishing=*A;break;}
                    auto* End=Fishing?FindFProperty<FStructProperty>(Class,TEXT("CastEnd")):nullptr;
                    auto* Aim=Fishing?Fishing->FindFunction(TEXT("UpdateAim")):nullptr;
                    Check(End && Aim,TEXT("Actual fishing actor exposes aim target"));
                    if(End && Aim)
                    {
                        PC->SetControlRotation(FRotator(25,0,0));Fishing->ProcessEvent(Aim,nullptr);
                        const double Far=FVector::Dist2D(Fish->GetActorLocation(),*End->ContainerPtrToValuePtr<FVector>(Fishing));
                        Check(FMath::IsNearlyEqual(Far,1800.,2.),TEXT("Live aim reaches 18 metres"));
                        PC->SetControlRotation(FRotator(-55,0,0));Fishing->ProcessEvent(Aim,nullptr);
                        const double Near=FVector::Dist2D(Fish->GetActorLocation(),*End->ContainerPtrToValuePtr<FVector>(Fishing));
                        Check(FMath::IsNearlyEqual(Near,150.,2.),TEXT("Near aim remains controllable at 1.5 metres"));
                    }
                    if(Fishing)if(auto* Hide=Fishing->FindFunction(TEXT("HideAim")))Fishing->ProcessEvent(Hide,nullptr);
                    PC->SetControlRotation(FRotator::ZeroRotator);PC->ConsoleCommand(TEXT("hf.dev on"));
                    for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                        for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)P->Destroy();
                    int32 N=0;for(const TCHAR* Id:{TEXT("Worker"),TEXT("RelicSurveyor"),TEXT("MoonCurator"),TEXT("AstralNavigator"),TEXT("TideOracle")})
                    {Fish->SetActorLocation(FVector(-50,-500+N++*250,-80));PC->ConsoleCommand(FString(TEXT("hf.dev spawn "))+Id);}
                }break;
            case 2:
                {
                    int32 N=0;
                    for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                    {
                        C->SetActorTickEnabled(false);
                        for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)
                        {
                            if(auto* AI=Cast<AAIController>(P->GetController()))AI->StopMovement();
                            P->GetCharacterMovement()->DisableMovement();
                            P->SetActorLocationAndRotation(FVector(400,-500+N++*250,88),FRotator(0,180,0));
                            P->GetMesh()->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Fishing/Art/SK_BeachHuman_Anim_CharacterArmature_Walk")),false);
                            P->GetMesh()->SetPlayRate(0);P->GetMesh()->SetPosition(.25,false);MotionVisitors.Add(*P);
                        }
                    }
                    Check(N==5,TEXT("Old visitor and all four new meshes are present"));
                    auto* Camera=W->SpawnActor<ACameraActor>(FVector(-1050,-100,360),FRotator::ZeroRotator);
                    Camera->SetActorRotation((FVector(400,0,110)-Camera->GetActorLocation()).Rotation());PC->SetViewTarget(Camera);
                    Screenshot(TEXT("VisitorWalk0251280"));
                }break;
            case 3:
                for(auto P:MotionVisitors)if(P.IsValid())P->GetMesh()->SetPosition(.65,false);
                Screenshot(TEXT("VisitorWalk0651280"));break;
            case 4:
                for(auto P:MotionVisitors)if(P.IsValid())
                {P->GetMesh()->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Fishing/Art/VisitorAnimation/A_WorkerStruggle")),false);P->GetMesh()->SetPlayRate(0);P->GetMesh()->SetPosition(.35,false);}
                Screenshot(TEXT("VisitorStruggle1280"));break;
            case 5:
                for(auto P:MotionVisitors)if(P.IsValid())
                {P->GetMesh()->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Fishing/Art/VisitorAnimation/A_DiverWaterEntry")),false);P->GetMesh()->SetPlayRate(0);P->GetMesh()->SetPosition(.35,false);}
                Screenshot(TEXT("VisitorWaterEntry1280"));break;
            case 6:
                if(!bRecordMotion){Finish();return false;}
                for(auto P:MotionVisitors)if(P.IsValid() && P->GetMesh()->GetSkeletalMeshAsset()==UI->GetCatalog()->Types[TEXT("TideOracle")].BeachMesh)
                {RecordingOracle=P;
                 P->GetMesh()->SetAnimInstanceClass(LoadClass<UHumanFishingVisitorAnimation>(nullptr,TEXT("/Game/HumanFishing/Fishing/ABP_BeachHuman.ABP_BeachHuman_C")));
                 if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(P->GetMesh()->GetAnimInstance()))
                 {Anim->Configure(&UI->GetCatalog()->Types[TEXT("TideOracle")]);Anim->ClearFishingAction();Anim->SetPreviewWalkSpeed(160);}}
                Check(RecordingOracle.IsValid(),TEXT("Record the exact shipped Oracle mesh"));
                Fish->SetActorHiddenInGame(true);
                if(auto* HUD=PC->GetHUD())HUD->bShowHUD=false;
                if(RecordingOracle.IsValid())
                {
                    TArray<UActorComponent*> All;RecordingOracle->GetComponents(All);
                    for(auto* Part:All)UE_LOG(LogTemp,Display,TEXT("HF_ORACLE_COMPONENT %s %s"),*Part->GetClass()->GetName(),*Part->GetPathName());
                    TArray<UStaticMeshComponent*> Parts;RecordingOracle->GetComponents(Parts);
                    for(auto* Part:Parts)UE_LOG(LogTemp,Display,TEXT("HF_ORACLE_PART %s %s"),*Part->GetPathName(),Part->GetStaticMesh()?*Part->GetStaticMesh()->GetPathName():TEXT("none"));
                }
                if(RecordingOracle.IsValid())if(auto* Camera=Cast<ACameraActor>(PC->GetViewTarget()))
                {
                    for(auto Other:MotionVisitors)if(Other.IsValid() && Other!=RecordingOracle)Other->SetActorHiddenInGame(true);
                    RecordingOracle->SetActorLocationAndRotation(FVector(100,0,88),FRotator::ZeroRotator);
                    const FVector Here=RecordingOracle->GetActorLocation();
                    Camera->SetActorLocation(Here+FVector(520,140,130));
                    Camera->SetActorRotation((Here+FVector(0,0,12)-Camera->GetActorLocation()).Rotation());
                    Camera->GetCameraComponent()->SetFieldOfView(44);
                }
                break;
            case 7:
            case 8:
            case 9:
                if(RecordingOracle.IsValid())
                {
                    const auto& Profile=UI->GetCatalog()->Types[TEXT("TideOracle")];
                    if(auto* Anim=Cast<UHumanFishingVisitorAnimation>(RecordingOracle->GetMesh()->GetAnimInstance()))
                    {
                        Anim->SetPreviewWalkSpeed(0);
                        if(Step==7){Anim->Configure(&Profile);Anim->ClearFishingAction();}
                        else
                        {
                            FHumanFishingCatchType Preview=Profile;
                            auto* Clip=Step==8?Profile.StruggleAnimation.Get():LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Fishing/Art/A_BeachHuman_Restrained"));
                            Preview.WaterEntryAnimation=Clip;Preview.WaterReelAnimation=Clip;
                            Anim->Configure(&Preview);Anim->BeginWaterEntry();
                        }
                    }
                }break;
            case 10:Finish();return false;
            }
            ++Step;Next=Now+(bRecordMotion && Step>=7?4.:2.);return true;
        }
        if(bLine)
        {
            if((Step==1 && Level!=Save->ShoreLevel) || ((Step>=2 && Step<=5 || Step==7) && Level!=Save->OceanLevel) || (Step==6 && Level!=Save->MenuLevel))return true;
            if(Step!=0 && Step!=6 && !UI)return true;
            UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_LINE_STEP %d"),Step);
            auto Upgrade=[&](int32 Capacity)
            {Check(I->BuyBraidedLine(),TEXT("Buy next line tier"));Check(UHumanFishingBlueprintLibrary::GetLineCapacity(Fish,60)==Capacity,TEXT("Fishing Blueprint capacity follows the purchased tier"));};
            auto RevealLine=[&](const TCHAR* Label)
            {
                auto Text=FindWidget(TEXT("STextBlock"),Label);auto Scroll=FindWidget(TEXT("SScrollBox"));
                Check(Text.IsValid() && Scroll.IsValid(),TEXT("Shop shows the dynamic line row"));
                if(Text && Scroll)StaticCastSharedPtr<SScrollBox>(Scroll)->ScrollDescendantIntoView(Text.ToSharedRef(),false,EDescendantScrollDestination::Center);
            };
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated line-upgrade slot"));break;
            case 1:I->SetSeaweed(5000);Check(I->BuyMoonlitRuinsKey(),TEXT("Prepare unrelated permanent unlock"));Enter(W,Fish,Save->OceanLevel,true);break;
            case 2:
                Check(UHumanFishingBlueprintLibrary::GetLineCapacity(Fish,60)==60,TEXT("Unupgraded fishing line is 60"));
                Upgrade(75);Upgrade(90);
                if(auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                {Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);PC->SetShowMouseCursor(true);PC->SetInputMode(FInputModeUIOnly());}break;
            case 3:RevealLine(TEXT("Braided Line 90 → 110"));Check(I->GetLineUpgradeCost()==60,TEXT("Next line price updates"));Screenshot(TEXT("LineNext1280"));break;
            case 4:
                Upgrade(110);Upgrade(135);Upgrade(165);Upgrade(185);Upgrade(210);Check(I->IsLineMaxed(),TEXT("Line maximum reached"));
                {const int32 Balance=I->GetSeaweed();Check(!I->BuyBraidedLine() && I->GetSeaweed()==Balance,TEXT("Maximum line cannot charge again"));}
                RevealLine(TEXT("Braided Line (210)"));Check(FindWidget(TEXT("STextBlock"),TEXT("Max 210")).IsValid(),TEXT("Shop displays the maximum state"));Screenshot(TEXT("LineMax1280"));break;
            case 5:if(Shop.IsValid())Shop->CloseShop();Check(Save->Flush() && Save->ReturnToMenu(W),TEXT("Save v9 line upgrade"));break;
            case 6:Check(Save->StartSlot(W,0,false),TEXT("Continue v9 slot"));break;
            case 7:
                Check(I->GetLineTier()==7 && UHumanFishingBlueprintLibrary::GetLineCapacity(Fish,60)==210,TEXT("Continue restores line capacity"));
                Check(I->HasMoonlitRuinsKey() && I->GetSeaweed()==3858,TEXT("Continue keeps unlock and exact balance"));Finish();return false;
            }
            ++Step;Next=Now+2.;return true;
        }
        if(bDrag)
        {
            if((Step==1 && Level!=Save->ShoreLevel) || (Step>=2 && Level!=Save->OceanLevel) || (Step>=2 && !UI))return true;
            auto* Audio=W->GetGameInstance()->GetSubsystem<UHumanFishingAudioSubsystem>();
            UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_DRAG_STEP %d"),Step);
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated drag-validation slot"));break;
            case 1:I->SetSeaweed(1000);Enter(W,Fish,Save->OceanLevel,true);break;
            case 2:
                UI->TryStoreCatch(TEXT("BeachTourist"));UI->TryStoreCatch(TEXT("Farmer"));
                if(auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                {Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);PC->SetShowMouseCursor(true);PC->SetInputMode(FInputModeUIOnly());}break;
            case 3:
                DragBalance=I->GetSeaweed();DragValue=UI->GetCatalog()->GetCatchSeaweedValue(I->GetCatches()[0]);SaleSounds=Audio->GetPlayedCount(EHumanFishingSFX::Sell);
                BeginDrag(I,-1,true);Screenshot(TEXT("DragSell1280"),.2);break;
            case 4:
                Mouse(DragDestination,false,true);
                Check(!I->FindCatch(DragId) && I->GetSeaweed()==DragBalance+DragValue,TEXT("Left-side drag sells exactly the selected ID once"));
                Check(Audio->GetPlayedCount(EHumanFishingSFX::Sell)==SaleSounds+1,TEXT("Drag sale emits one coin result"));break;
            case 5:
                DragBalance=I->GetSeaweed();DragValue=UI->GetCatalog()->GetCatchSeaweedValue(I->GetCatches()[0]);BeginDrag(I,1,true);break;
            case 6:
                Mouse(DragDestination,false,true);Check(I->GetCatches().IsEmpty() && I->GetSeaweed()==DragBalance+DragValue,TEXT("Right-side shop drag also sells"));
                for(int32 N=0;N<4;++N)I->BuyBackpackUpgrade();UI->TryStoreCatch(TEXT("Farmer"));
                for(const TCHAR* Type:{TEXT("RelicSurveyor"),TEXT("MoonCurator"),TEXT("AstralNavigator"),TEXT("TideOracle")})
                    Check(UI->TryStoreCatch(Type),TEXT("New illustrated portrait fits its unchanged footprint"));
                if(Shop.IsValid())Shop->CloseShop();UI->SetBackpackOpen(true);break;
            case 7:BeginDrag(I,-1,false);Screenshot(TEXT("DragDiscard1280"),.2);break;
            case 8:
                Mouse(DragDestination,false,true);Check(I->FindCatch(DragId) && FindWidget(TEXT("STextBlock"),TEXT("Confirm discard")).IsValid(),TEXT("Side drop requests confirmation without deleting"));break;
            case 9:
                Check(ClickText(TEXT("Keep")),TEXT("Keep confirmation button is clickable"));Check(I->FindCatch(DragId)!=nullptr,TEXT("Keep preserves the catch"));BeginDrag(I,1,false,true);break;
            case 10:
                Mouse(DragDestination,false,true);Check(I->FindCatch(DragId) && !FindWidget(TEXT("STextBlock"),TEXT("Confirm discard")),TEXT("Vertical drop cancels"));BeginDrag(I,1,false,false,true);break;
            case 11:
                Mouse(DragDestination,false,true);Check(I->FindCatch(DragId) && !FindWidget(TEXT("STextBlock"),TEXT("Confirm discard")),TEXT("Outside-window drop cancels"));BeginDrag(I,1,false);break;
            case 12:
                FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));
                Check(I->FindCatch(DragId) && !FSlateApplication::Get().IsDragDropping(),TEXT("Esc cancels the drag without losing the catch"));Mouse(DragPosition,false,true);UI->SetBackpackOpen(true);break;
            case 13:BeginDrag(I,1,false);break;
            case 14:Mouse(DragDestination,false,true);break;
            case 15:
                Check(ClickText(TEXT("Confirm discard")),TEXT("Confirm discard button is clickable"));Check(!I->FindCatch(DragId),TEXT("Confirmed side drop discards exactly once"));
                UI->SetBackpackOpen(false);Check(Save->Flush(),TEXT("Drag outcomes persist to isolated slot"));Finish();return false;
            }
            ++Step;Next=Now+.9;return true;
        }
        if (bMoon)
        {
            if ((Step==1 && Level!=Save->ShoreLevel) || (Step>=2 && Step<=4 && Level!=Save->OceanLevel) ||
                (Step>=5 && Step<=11 && Level!=Save->MoonlitRuinsLevel) || (Step==12 && Level!=Save->OceanLevel) ||
                ((Step==13 || Step==14) && Level!=Save->CoveLevel) || (Step==15 && Level!=Save->OceanLevel) ||
                (Step==16 && Level!=Save->MenuLevel) || (Step==17 && Level!=Save->OceanLevel)) return true;
            if(Step!=0 && Step!=16 && !UI)return true;
            double Delay=2.;
            UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_MOON_STEP %d %s"),Step,*Level.ToString());
            switch(Step)
            {
            case 0:Check(Save->StartSlot(W,0,true),TEXT("Create isolated v6 slot"));break;
            case 1:
                I->SetSeaweed(1500);for(int32 T=0;T<4;++T)Check(I->BuyBackpackUpgrade(),TEXT("Prepare maximum backpack"));
                Check(I->BuyCoveKey(),TEXT("Cove key remains available"));Enter(W,Fish,Save->OceanLevel,true);break;
            case 2:
                if(auto* Z=Zone(W,Save->MoonlitRuinsLevel))
                {Check(Z->IsLocked(Fish) && Z->GetUnlockCost()==180,TEXT("Northern gate requires the 180-seaweed key"));
                 Fish->SetActorLocation(FVector(0,2050,-850));PC->SetControlRotation(FRotator(0,90,0));}
                else Check(false,TEXT("Northern moon entrance exists"));
                Screenshot(TEXT("MoonGateLocked1280"));break;
            case 3:
                Check(I->BuyMoonlitRuinsKey(),TEXT("Moon key purchase succeeds"));
                Check(!I->BuyMoonlitRuinsKey(),TEXT("Moon key cannot be bought twice"));Screenshot(TEXT("MoonGateOpen1280"),1.);break;
            case 4:Enter(W,Fish,Save->MoonlitRuinsLevel,true);Delay=8.;break;
            case 5:
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                {
                    Check(C->MaxPedestrians==18 && C->bIgnoreCatchRequirements && C->bAllowUniqueVisitorRecapture,TEXT("Moon population policy is configured"));
                    const auto Bounds=C->Beach->GetComponentsBoundingBox().GetSize();
                    Check(FMath::IsNearlyEqual(Bounds.X,3600.,1.) && FMath::IsNearlyEqual(Bounds.Y,6000.,1.),TEXT("Moon beach is 3600 by 6000"));
                    int32 Count=0;for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)++Count;
                    Check(Count>=12 && Count<=18,TEXT("Initial population arrives within the crowd cap"));
                }
                Check(I->GetLifetimeCatchCount()==0,TEXT("All moon rarities are available before any capture"));
                Fish->SetActorLocation(FVector(-320,-450,-80));PC->SetControlRotation(FRotator(0,25,0));Screenshot(TEXT("MoonOverview1280"));Delay=6.;break;
            case 6:
                if(!MoonFrameMs.IsEmpty())
                {
                    MoonFrameMs.Sort();double Total=0;for(double Ms:MoonFrameMs)Total+=Ms;
                    const FString Report=FString::Printf(TEXT("{\"samples\":%d,\"mean_frame_ms\":%.3f,\"p95_frame_ms\":%.3f,\"note\":\"Short Standalone natural-crowd sample; excludes >250ms loading frames\"}"),MoonFrameMs.Num(),Total/MoonFrameMs.Num(),MoonFrameMs[FMath::Min(MoonFrameMs.Num()-1,FMath::FloorToInt(MoonFrameMs.Num()*.95))]);
                    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Validation/MoonPerformance.json")));UE_LOG(LogTemp,Display,TEXT("HF_MOON_PERFORMANCE %s"),*Report);
                }
                PC->ConsoleCommand(TEXT("hf.dev on"));
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                    for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)P->Destroy();
                {
                    int32 N=0;for(const TCHAR* Id:{TEXT("RelicSurveyor"),TEXT("MoonCurator"),TEXT("AstralNavigator"),TEXT("TideOracle")})
                    {Fish->SetActorLocation(FVector(-50,-450+N++*300,-80));PC->ConsoleCommand(FString(TEXT("hf.dev spawn "))+Id);}
                }
                break;
            case 7:
                {
                    int32 Count=0;
                    for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)for(TActorIterator<ACharacter> P(W,C->PedestrianClass);P;++P)
                    {
                        const FName Type=C->GetCatchType(*P);
                        if(Type==TEXT("TideOracle"))MoonOracle=*P;
                        if(auto* AI=Cast<AAIController>(P->GetController()))AI->StopMovement();
                        P->GetCharacterMovement()->DisableMovement();P->SetActorRotation(FRotator(0,180,0));
                        ++Count;
                        const auto* Profile=UI->GetCatalog()->Types.Find(Type);
                        Check(Profile && P->GetMesh()->GetSkeletalMeshAsset()==Profile->BeachMesh,TEXT("Exclusive uses the portrait's exact authored mesh"));
                    }
                    Check(Count==4 && MoonOracle.IsValid(),TEXT("All four exclusive visitors spawn on the rebuilt NavMesh"));
                    auto* Camera=W->SpawnActor<ACameraActor>(FVector(-1050,-800,500),FRotator::ZeroRotator);
                    MoonCamera=Camera;Camera->SetActorRotation((FVector(350,0,130)-Camera->GetActorLocation()).Rotation());PC->SetViewTarget(Camera);
                    Screenshot(TEXT("MoonExclusiveModels1280"));
                }
                break;
            case 8:
                for(const TCHAR* Id:{TEXT("RelicSurveyor"),TEXT("MoonCurator"),TEXT("AstralNavigator"),TEXT("TideOracle")})
                    Check(UI->TryStoreCatch(FName(Id)),TEXT("Exclusive has a valid footprint, portrait and rarity cue"));
                UI->SetBackpackOpen(true);Screenshot(TEXT("MoonExclusivePortraits1280"));break;
            case 9:
                UI->SetBackpackOpen(false);
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C && MoonOracle.IsValid();++C)
                {C->BeginReelSession(MoonOracle.Get(),Cast<ACharacter>(Fish),FVector(50,MoonOracle->GetActorLocation().Y,-10));C->SetReelInput(MoonOracle.Get(),true);}
                Delay=3.2;break;
            case 10:
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C && MoonOracle.IsValid();++C)
                {
                    const double A=C->SampleLineWear(MoonOracle.Get()),B=C->SampleLineWear(MoonOracle.Get());
                    Check(A>0 && FMath::Abs(A-B)<.01,TEXT("Repeated wear samples do not settle the QTE twice"));
                    const auto* QTE=C->GetActiveClickQTE();
                    Check(QTE && QTE->Required==6,TEXT("Moon encounter displays a six-click window"));
                    C->SetReelInput(MoonOracle.Get(),false);C->ReleaseTarget(MoonOracle.Get());
                }
                Check(Save->LeaveDeveloperMode(W),TEXT("Restore checkpoint after presentation probe"));break;
            case 11:Enter(W,Fish,Save->OceanLevel,true);break;
            case 12:Enter(W,Fish,Save->CoveLevel,true);break;
            case 13:
                for(TActorIterator<AHumanFishingBeachCrowd> C(W);C;++C)
                {const auto Size=C->Beach->GetComponentsBoundingBox().GetSize();Check(FMath::IsNearlyEqual(Size.X,1800.,1.) && FMath::IsNearlyEqual(Size.Y,6000.,1.),TEXT("Cove area doubled along the shoreline"));}
                Fish->SetActorLocation(FVector(-350,600,-80));PC->SetControlRotation(FRotator(0,25,0));Screenshot(TEXT("CoveExpanded1280"));break;
            case 14:Enter(W,Fish,Save->OceanLevel,true);break;
            case 15:Check(Save->ReturnToMenu(W),TEXT("Save expanded areas and return to menu"));break;
            case 16:Check(Save->StartSlot(W,0,false),TEXT("Continue v6 slot"));break;
            case 17:
                Check(I->HasMoonlitRuinsKey() && I->HasCoveKey() && I->GetBackpackTier()==4,TEXT("Continue preserves both keys and maximum backpack"));
                Check(!AHumanFishingTravelZone::FindNearby(Fish),TEXT("Return spawn is outside every travel trigger"));Finish();return false;
            }
            ++Step;Next=Now+Delay;return true;
        }
        if (bQuick)
        {
            if (!UI) return true;
            double StepDelay=3.;
            switch (Step)
            {
            case 0:
                I->SetSeaweed(200);
                UI->TryStoreCatch(TEXT("Farmer"));
                Fish->SetActorLocation(FVector(740,0,-850));PC->SetControlRotation(FRotator(0,180,0));
                if (auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                { Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);PC->SetShowMouseCursor(true); }
                Check(Shop.IsValid(),TEXT("Shop opens for smoke check"));
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))Screenshot(TEXT("ShopSmoke1280"));break;
            case 1:
                Check(UI->IsShopOpen(),TEXT("Shop owns input"));
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))
                {
                    auto* Audio=UHumanFishingAudioSubsystem::Get(UI);
                    Check(Audio && Audio->HasCompleteCatalog(),TEXT("All audio event assets resolve in the cooked app"));
                    Check(W->GetAudioDevice().IsValid(),TEXT("Audio output device is active"));
                    if(Audio)
                    {
                        Check(Audio->GetActiveLoopCount()==1,TEXT("Exactly one ocean ambience loop is active"));
                        Check(Audio->Play(EHumanFishingSFX::Locked) && !Audio->Play(EHumanFishingSFX::Locked),TEXT("Duplicate feedback is throttled"));
                        int32 Clicks=0;const int32 PurchaseBefore=Audio->GetPlayedCount(EHumanFishingSFX::Purchase);
                        HumanFishingUI::Action(UI,EHumanFishingSFX::UIExpand,[&](){++Clicks;return FReply::Handled();});
                        HumanFishingUI::ResultAction(UI,EHumanFishingSFX::UIConfirm,[&](){++Clicks;return true;});
                        HumanFishingUI::ResultAction(UI,EHumanFishingSFX::Purchase,[&](){++Clicks;return false;});
                        Check(Clicks==3 && Audio->GetPlayedCount(EHumanFishingSFX::UIExpand)==1 && Audio->GetPlayedCount(EHumanFishingSFX::UIConfirm)==1 &&
                            Audio->GetPlayedCount(EHumanFishingSFX::Purchase)==PurchaseBefore && Audio->GetPlayedCount(EHumanFishingSFX::Denied)==1,
                            TEXT("Button wrappers emit one categorized result per click"));
                        Audio->SetLoop(EHumanFishingSFX::Reel,true);
                        Check(Audio->GetActiveLoopCount()==2,TEXT("Reel loop starts beside ambience"));
                        Audio->SetLoop(EHumanFishingSFX::Reel,false);
                        Check(Audio->GetActiveLoopCount()==1,TEXT("Stopped reel leaves only ambience"));
                        auto* Class=LoadClass<AActor>(nullptr,TEXT("/Game/HumanFishing/Fishing/BP_ShoreFishing.BP_ShoreFishing_C"));
                        auto* Probe=Class?W->SpawnActorDeferred<AActor>(Class,FTransform::Identity,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn):nullptr;
                        auto* Phase=Probe?FindFProperty<FIntProperty>(Class,TEXT("Phase")):nullptr;
                        auto* Line=Probe?FindFProperty<FNumericProperty>(Class,TEXT("LineDurability")):nullptr;
                        Check(Probe && Phase && Line,TEXT("Fishing observer matches the actual Blueprint schema"));
                        if(Probe && Phase && Line)
                        {
                            auto Observe=[&](int32 Value,double Durability)
                            {Phase->SetPropertyValue_InContainer(Probe,Value);Line->SetFloatingPointPropertyValue(Line->ContainerPtrToValuePtr<void>(Probe),Durability);Audio->TrackFishing(Probe);};
                            Observe(0,0);Observe(2,0);Observe(3,0);Observe(5,0);Observe(6,60);Observe(7,14);Observe(7,0);Observe(0,0);
                            Check(Audio->GetPlayedCount(EHumanFishingSFX::BaitLandSand)==1 && Audio->GetPlayedCount(EHumanFishingSFX::Splash)==0 && Audio->GetPlayedCount(EHumanFishingSFX::HookReady)==1 &&
                                Audio->GetPlayedCount(EHumanFishingSFX::LowLine)==1 && Audio->GetPlayedCount(EHumanFishingSFX::LineBreak)==1,
                                TEXT("Sand landing stays distinct from water; hook, low-line and break play once"));
                            Observe(6,60);Observe(0,0);
                            Check(Audio->GetPlayedCount(EHumanFishingSFX::LineBreak)==1,TEXT("Voluntary cancellation does not emit a line break"));
                        }
                        if(Probe)Probe->Destroy();
                    }
                }
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))
                {if(Shop.IsValid())Shop->CloseShop();UI->SetBackpackOpen(true);Screenshot(TEXT("Backpack16_1280"));}
                else Screenshot(TEXT("ShopSmoke1280"));break;
            case 2:
                if(UI->IsBackpackOpen())
                {
                    UI->SetBackpackOpen(false);
                    if(auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                    {Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);}
                }
                Check(I->BuyBackpackUpgrade() && I->GetColumns()==5,TEXT("Backpack expansion applies while shop is open"));
                Screenshot(TEXT("ShopExpanded1280"));break;
            case 3:
                FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));
                Check(!UI->IsShopOpen(),TEXT("Escape closes the shop"));
                Check(I->BuyJellyshock(2) && I->BuyTidalFins(),TEXT("Buy defense capsules and unlock water sprint"));
                // A passing map shark must not intercept the fixture's target shot.
                for(TActorIterator<AHumanFishingShark> It(W);It;++It)It->Destroy();
                Fish->SetActorLocation(FVector(-800,800,-800));PC->SetControlRotation(FRotator(0,0,0));break;
            case 4:
                {
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    EquipmentShark=W->SpawnActor<AHumanFishingShark>(Fish->GetActorLocation()+Facing.Vector()*700.f,FRotator::ZeroRotator);
                    Check(EquipmentShark.IsValid(),TEXT("Spawn animated shark"));
                    if(EquipmentShark.IsValid())
                    {EquipmentShark->ChaseSpeed=1.f;auto* Mesh=EquipmentShark->FindComponentByClass<USkeletalMeshComponent>();
                        InitialTail=Mesh->GetSocketTransform(TEXT("Tail"),RTS_Component);}
                    DisplayJelly=W->SpawnActor<AHumanFishingJellyshock>(View+Facing.Vector()*420.f+FRotationMatrix(Facing).GetUnitAxis(EAxis::Y)*100.f,FRotator(0,Facing.Yaw,0));
                    if(DisplayJelly.IsValid()){DisplayJelly->SetActorTickEnabled(false);DisplayJelly->SetLifeSpan(0);Screenshot(TEXT("JellyshockModel1280"));}
                }break;
            case 5:
                if(DisplayJelly.IsValid())DisplayJelly->Destroy();
                if(EquipmentShark.IsValid())
                {
                    auto* Mesh=EquipmentShark->FindComponentByClass<USkeletalMeshComponent>();
                    Check(Mesh->GetAnimInstance() && Mesh->GetAnimInstance()->IsA<UHumanFishingSharkAnimation>(),TEXT("Native swim and jaw graph active"));
                    Check(!Mesh->GetSocketTransform(TEXT("Tail"),RTS_Component).Equals(InitialTail,.001f),TEXT("Tail bones actually animate"));
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    EquipmentShark->SetActorLocation(Fish->GetActorLocation()+Facing.Vector()*300.f);
                    Screenshot(TEXT("SharkJaw1280"));
                }break;
            case 6:
                Check(EquipmentShark.IsValid() && EquipmentShark->GetJawOpen()>.5f,TEXT("Shark opens its mouth near the fish"));
                if(EquipmentShark.IsValid())ShotTargetPosition=EquipmentShark->GetActorLocation();
                Check(UI->GetAbilities() && UI->GetAbilities()->FireJellyshock(),TEXT("Launch capsule from water ability"));
                Check(I->GetJellyshockCount()==1,TEXT("Launch consumes exactly one capsule"));
                Screenshot(TEXT("JellyshockBurst1280"),.3);break;
            case 7:
                Check(EquipmentShark.IsValid() && EquipmentShark->GetStunTimeRemaining()>20.f,TEXT("Projectile collision stuns shark"));
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))
                    Check(Audio->GetPlayedCount(EHumanFishingSFX::JellyFire)==1 && Audio->GetPlayedCount(EHumanFishingSFX::JellyHit)==1,TEXT("Normal launch and hit each emit one sound"));
                if(EquipmentShark.IsValid())
                {
                    Check(EquipmentShark->GetActorLocation().Equals(ShotTargetPosition,2.f),TEXT("Stunned shark stays in place"));
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    EquipmentShark->SetActorLocation(Fish->GetActorLocation()+Facing.Vector()*70.f);
                    Check(!UI->GetAbilities()->QueryJellyshockAim(true).bBlocked,TEXT("Point-blank shark is not treated as a wall"));
                    EquipmentShark->SetActorLocation(ShotTargetPosition);
                }
                Screenshot(TEXT("JellyshockStun1280"));break;
            case 8:
                if(EquipmentShark.IsValid())EquipmentShark->ApplyStun(.1f);
                {
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    auto* Wall=W->SpawnActor<AActor>(Fish->GetActorLocation()+Facing.Vector()*55.f,FRotator::ZeroRotator);
                    auto* Collision=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Collision);
                    Collision->SetBoxExtent(FVector(15,100,100));Collision->SetCollisionObjectType(ECC_WorldStatic);
                    Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Collision->SetCollisionResponseToAllChannels(ECR_Block);
                    Collision->RegisterComponent();Collision->SetWorldLocation(Fish->GetActorLocation()+Facing.Vector()*55.f);
                    Check(UI->GetAbilities()->QueryJellyshockAim(true).bBlocked,TEXT("Obstructed muzzle detected"));
                    Check(!UI->GetAbilities()->FireJellyshock() && I->GetJellyshockCount()==1,TEXT("Blocked launch does not spend stock"));
                    Wall->Destroy();
                }break;
            case 9:
                Check(EquipmentShark.IsValid() && EquipmentShark->GetState()!=EHumanFishingSharkState::Stunned,TEXT("Shark recovers after stun expires"));
                Check(I->BuyVioletJellyshock(),TEXT("Buy premium violet capsule"));
                if(EquipmentShark.IsValid())
                {
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    EquipmentShark->SetActorLocation(Fish->GetActorLocation()+Facing.Vector()*450.f);
                    EquipmentShark->SetActorTickEnabled(false);
                }
                Check(UI->GetAbilities()->FireVioletJellyshock(),TEXT("Launch violet capsule"));
                Check(I->GetVioletJellyshockCount()==0 && I->GetJellyshockCount()==1,TEXT("Violet shot consumes only violet stock"));
                Screenshot(TEXT("VioletJellyshockBurst1280"),.4);break;
            case 10:
                Check(!EquipmentShark.IsValid() || EquipmentShark->IsActorBeingDestroyed(),TEXT("Violet hit defeats shark"));
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))
                    Check(Audio->GetPlayedCount(EHumanFishingSFX::VioletFire)==1 && Audio->GetPlayedCount(EHumanFishingSFX::VioletHit)==1,TEXT("Violet launch and hit each emit one sound"));
                {
                    FVector View;FRotator Facing;PC->GetPlayerViewPoint(View,Facing);
                    DisplayJelly=W->SpawnActor<AHumanFishingJellyshock>(View+Facing.Vector()*420.f+FRotationMatrix(Facing).GetUnitAxis(EAxis::Y)*100.f,FRotator(0,Facing.Yaw,0));
                    if(DisplayJelly.IsValid()){DisplayJelly->ConfigureVariant(true);DisplayJelly->SetActorTickEnabled(false);DisplayJelly->SetLifeSpan(0);Screenshot(TEXT("VioletJellyshockModel1280"));}
                }break;
            case 11:
                if(DisplayJelly.IsValid())DisplayJelly->Destroy();
                if(FParse::Param(FCommandLine::Get(),TEXT("HFAudio")))if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))
                {
                    const float Original=Audio->GetVolume(EHumanFishingAudioBus::Master);
                    Audio->SetVolume(EHumanFishingAudioBus::Master,0.f);Audio->SaveVolumes();
                    float Saved=-1;GConfig->GetFloat(TEXT("HumanFishing.Audio"),TEXT("Master"),Saved,GGameUserSettingsIni);
                    Check(Saved==0.f,TEXT("Audio preferences persist independently of progress saves"));
                    Audio->SetVolume(EHumanFishingAudioBus::Master,Original);Audio->SaveVolumes();
                    Audio->StopWorldAudio();Check(Audio->GetActiveLoopCount()==0,TEXT("Scene cleanup stops all loops"));
                    UI->OpenAudioSettings();Screenshot(TEXT("AudioSettings1280"));break;
                }
                Finish();return false;
            case 12:
                UI->SetBackpackOpen(false);I->SetSeaweed(1000);UI->SetBackpackOpen(true);
                Screenshot(TEXT("Backpack20_1280"));StepDelay=1.25;break;
            case 13:case 14:case 15:
                Check(I->BuyBackpackUpgrade(),TEXT("Purchase next backpack tier while open"));
                Check(I->GetCapacity()==(Step==13?25:Step==14?30:36),TEXT("Expanded row/column count updates immediately"));
                if(auto* Audio=UHumanFishingAudioSubsystem::Get(UI))Audio->Play(EHumanFishingSFX::UIUpgrade);
                Screenshot(*FString::Printf(TEXT("Backpack%d_1280"),I->GetCapacity()));StepDelay=1.25;break;
            case 16:
                UI->SetBackpackOpen(false);
                if(auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
                {Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);}
                Check(I->IsBackpackMaxed() && !I->BuyBackpackUpgrade(),TEXT("36-cell backpack rejects further purchases"));
                Screenshot(TEXT("ShopMax36_1280"));StepDelay=1.25;break;
            case 17:case 18:case 19:case 20:case 21:case 22:
                {
                    if(Shop.IsValid() && Shop->IsInViewport())Shop->CloseShop();
                    const auto Rarity=static_cast<EHumanFishingRarity>(Step-17);
                    FName Type;for(const auto& Pair:UI->GetCatalog()->Types)if(Pair.Value.Rarity==Rarity){Type=Pair.Key;break;}
                    auto* Audio=UHumanFishingAudioSubsystem::Get(UI);const auto Event=UHumanFishingAudioSubsystem::CatchEvent(Rarity);
                    const int32 Before=Audio?Audio->GetPlayedCount(Event):0;
                    Check(!Type.IsNone() && UI->TryStoreCatch(Type),TEXT("Capture a visitor from each rarity"));
                    Check(Audio && Audio->GetPlayedCount(Event)==Before+1,TEXT("Successful catch emits its own rarity feedback exactly once"));
                    if(!I->GetCatches().IsEmpty())I->TryDiscardCatch(I->GetCatches().Last().Id);
                    StepDelay=Rarity==EHumanFishingRarity::Gold?2.2:Rarity==EHumanFishingRarity::Red?4.2:1.;
                }break;
            case 23:
                {
                    TArray<int32> Ids;for(const auto& Catch:I->GetCatches())Ids.Add(Catch.Id);for(int32 Id:Ids)I->TryDiscardCatch(Id);
                    Check(I->TryAddCatch(TEXT("FullProbe"),FIntPoint(6,6)),TEXT("Fill the 36-cell grid"));
                    auto* Audio=UHumanFishingAudioSubsystem::Get(UI);const int32 Before=Audio?Audio->GetPlayedCount(EHumanFishingSFX::CatchRed):0;
                    Check(!UI->TryStoreCatch(TEXT("Elijah")),TEXT("Full backpack rejects another capture"));
                    Check(Audio && Audio->GetPlayedCount(EHumanFishingSFX::CatchRed)==Before,TEXT("Failed capture does not celebrate"));
                    if(Audio){Audio->StopWorldAudio();Check(Audio->GetActiveLoopCount()==0,TEXT("Final cleanup stops ambience and celebrations"));}
                }
                Finish();return false;
            }
            ++Step;Next=Now+StepDelay;return true;
        }
        if (Step>1 && Step<16 && !UI) return true;
        if ((Step==2 && Level!=Save->ShoreLevel) || (Step==6 && Level!=Save->OceanLevel) ||
            (Step==13 && Level!=Save->CoveLevel) || (Step==15 && Level!=Save->OceanLevel) ||
            (Step==16 && Level!=Save->MenuLevel) || (Step==17 && Level!=Save->OceanLevel)) return true;
        UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_STEP %d %s"),Step,*Level.ToString());
        switch(Step)
        {
        case 0: Screenshot(TEXT("SaveMenu1280")); break;
        case 1: Check(Save->StartSlot(W,0,true),TEXT("Create isolated save slot")); break;
        case 2:
            I->ToggleBait();Check(!I->CanCastSelectedBait(),TEXT("New game bill stock is zero"));
            Check(!UHumanFishingBlueprintLibrary::ReserveFishingBait(Fish),TEXT("Empty cast rejected in game"));
            Screenshot(TEXT("EmptyBait1280")); break;
        case 3:
            Check(UI->TryStoreCatch(TEXT("BeachTourist")),TEXT("Capture enters backpack"));
            Check(I->RedeemCatches(UI->GetCatalog())>0,TEXT("Redeem catch for seaweed"));
            I->SetSeaweed(200);
            Check(I->BuyBait(EHumanFishingBait::HundredDollarBill,5),TEXT("Purchase five bills"));
            Check(I->BuyBait(EHumanFishingBait::Flash,2),TEXT("Purchase two Flash bait"));
            Check(UHumanFishingBlueprintLibrary::ReserveFishingBait(Fish),TEXT("Reserve through fishing interface"));
            UHumanFishingBlueprintLibrary::FinishFishingBait(Fish,true);
            Check(I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==5,TEXT("Retrieve refunds in game"));
            Check(UHumanFishingBlueprintLibrary::ReserveFishingBait(Fish),TEXT("Reserve next cast"));
            UHumanFishingBlueprintLibrary::HookFishingBait(Fish);UHumanFishingBlueprintLibrary::FinishFishingBait(Fish,false);
            Check(I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==4,TEXT("Hook consumes in game"));
            Screenshot(TEXT("BaitStock1280"));break;
        case 4: Enter(W,Fish,Save->OceanLevel,false);Screenshot(TEXT("ShoreEntrance1280"));break;
        case 5: Enter(W,Fish,Save->OceanLevel,true);break;
        case 6:
            Check(AHumanFishingTravelZone::FindNearby(Fish)==nullptr,TEXT("Ocean spawn outside entrances"));
            if (auto* Z=Zone(W,Save->CoveLevel))Check(Z->IsLocked(Fish),TEXT("Cove locked before purchase"));
            for(TActorIterator<AHumanFishingShark> It(W);It;++It)
            { auto* Mesh=It->FindComponentByClass<USkeletalMeshComponent>();Check(Mesh && Mesh->GetSkeletalMeshAsset() && Mesh->GetAnimInstance(),TEXT("Shark has animated skeletal appearance")); }
            Screenshot(TEXT("OceanArrival1280"));break;
        case 7:
            Check(UI->TryStoreCatch(TEXT("BeachTourist")) && UI->TryStoreCatch(TEXT("Farmer")),TEXT("Shop backpack displays held catches"));
            Fish->SetActorLocation(FVector(740,0,-850));PC->SetControlRotation(FRotator(0,180,0));
            if (auto* Class=LoadClass<UHumanFishingShopMenu>(nullptr,TEXT("/Game/HumanFishing/UI/WBP_Shop.WBP_Shop_C")))
            { Shop=CreateWidget<UHumanFishingShopMenu>(PC,Class);Shop->AddToViewport(100);PC->SetShowMouseCursor(true);PC->SetInputMode(FInputModeUIOnly()); }
            Check(Shop.IsValid(),TEXT("Shop widget opens"));break;
        case 8:
            Check(UI->IsShopOpen() && !UHumanFishingBlueprintLibrary::CanUseFishingInput(Fish),TEXT("Shop blocks fishing input"));
            Screenshot(TEXT("Shop1280"));
            Check(I->RedeemCatch(UI->GetCatalog(),I->GetCatches()[0].Id)>0 && I->GetCatches().Num()==1,TEXT("Sell selected catch keeps other catches"));
            Check(I->BuyCoveKey(),TEXT("Buy permanent Cove key"));
            { int32 Balance=I->GetSeaweed();Check(!I->BuyCoveKey() && I->GetSeaweed()==Balance,TEXT("Repeat key purchase rejected")); }break;
        case 9:
            Check(I->RedeemCatches(UI->GetCatalog())>0 && I->GetCatches().IsEmpty(),TEXT("Sell all redeems the remaining backpack"));
            PC->ConsoleCommand(TEXT("r.SetRes 1920x1080w"));break;
        case 10:Screenshot(TEXT("Shop1920"));break;
        case 11:
            FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0));
            Check(!UI->IsShopOpen(),TEXT("Escape closes shop through Slate keyboard input"));
            if (Shop.IsValid() && Shop->IsInViewport())Shop->CloseShop();
            Enter(W,Fish,Save->CoveLevel,false);Screenshot(TEXT("CoveUnlocked1920"));break;
        case 12:Enter(W,Fish,Save->CoveLevel,true);break;
        case 13:
            Check(I->HasCoveKey() && I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==4,TEXT("Travel keeps key and bait stock"));
            Check(AHumanFishingTravelZone::FindNearby(Fish)==nullptr,TEXT("Cove spawn outside entrance"));
            Screenshot(TEXT("ScenicCove1920"));break;
        case 14:Enter(W,Fish,Save->OceanLevel,true);break;
        case 15:
            Check(Fish->GetActorLocation().X< -1800,TEXT("Cove return preserves Arrival spawn tag"));
            Check(Save->Flush() && Save->ReturnToMenu(W),TEXT("Save and return to menu"));break;
        case 16:Check(Save->StartSlot(W,0,false),TEXT("Continue saved slot"));break;
        case 17:
            Check(I->HasCoveKey() && I->GetBaitCount(EHumanFishingBait::HundredDollarBill)==4 && I->GetBaitCount(EHumanFishingBait::Flash)==2,TEXT("Continue restores key and both bait stocks"));
            Check(I->GetLifetimeCatchCount()==3 && I->GetCatches().IsEmpty(),TEXT("Continue preserves redeemed capture history"));
            Screenshot(TEXT("Continue1920"));break;
        case 18:Finish();return false;
        }
        ++Step;Next=Now+3.;return true;
    }
    void Finish()
    {
        const FString Result=bFailed?TEXT("FAIL"):TEXT("PASS");
        FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/(bQuick?TEXT("Validation/SmokeResult.txt"):TEXT("Validation/StandaloneResult.txt"))));
        UE_LOG(LogTemp,Display,TEXT("HF_STANDALONE_RESULT %s"),*Result);
        FPlatformMisc::RequestExit(false);
    }
};
TSharedPtr<FStandaloneValidation> Validation;
FAutoConsoleCommand ValidateCommand(TEXT("hf.validate"),TEXT("Run isolated end-to-end validation; requires -HFValidation -UserDir=<...humanfishing-validation-profile>."),
    FConsoleCommandDelegate::CreateLambda([]
    {
        FString UserDir;
        if(!FParse::Param(FCommandLine::Get(),TEXT("HFValidation")) ||
           !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir) || !UserDir.Contains(TEXT("humanfishing-validation-profile")))
        {UE_LOG(LogTemp,Warning,TEXT("Validation requires a disposable profile; player saves were not touched."));return;}
        if(Validation.IsValid())return;
        Validation=MakeShared<FStandaloneValidation>();
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float DT){return Validation->Tick(DT);}),
            (Validation->bReadmeCapture || Validation->bGallery || Validation->bOnboarding || Validation->bNet)?.01f:.25f);
    }));
}
#endif
