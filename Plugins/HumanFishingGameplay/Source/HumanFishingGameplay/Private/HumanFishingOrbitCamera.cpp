#include "HumanFishingOrbitCamera.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "Kismet/GameplayStatics.h"

namespace
{
TAutoConsoleVariable<bool> CVarOrbitKeepView(TEXT("hf.OrbitKeepView"), false,
    TEXT("0: after orbiting, the camera swings back behind the fish. 1: the fish turns to face where the camera was looking."));
}

FRotator FHumanFishingOrbitMath::ApplyInput(const FRotator& View, const FVector2D& MouseDelta, float DegreesPerUnit,
    float MinPitch, float MaxPitch)
{
    const double Low = FMath::Min(MinPitch, MaxPitch);
    const double High = FMath::Max(MinPitch, MaxPitch);
    const double Pitch = FRotator::NormalizeAxis(View.Pitch) + MouseDelta.Y * double(DegreesPerUnit);
    const double Yaw = FRotator::NormalizeAxis(View.Yaw + MouseDelta.X * double(DegreesPerUnit));
    return FRotator(FMath::Clamp(Pitch, Low, High), Yaw, 0.0);
}

FRotator FHumanFishingOrbitMath::StepToward(const FRotator& View, const FRotator& Target, float DeltaSeconds, float Speed)
{
    FRotator Result = FMath::RInterpTo(View, Target, DeltaSeconds, Speed).GetNormalized();
    Result.Roll = 0.f;
    return Result;
}

bool FHumanFishingOrbitMath::IsSettled(const FRotator& View, const FRotator& Target, float ToleranceDegrees)
{
    const FRotator Delta = (Target - View).GetNormalized();
    return FMath::Abs(Delta.Pitch) <= ToleranceDegrees && FMath::Abs(Delta.Yaw) <= ToleranceDegrees;
}

UHumanFishingOrbitCamera::UHumanFishingOrbitCamera()
{
    PrimaryComponentTick.bCanEverTick = true;
    // Before the spring arm updates, so the camera moves in the same frame as the mouse.
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

bool UHumanFishingOrbitCamera::CanOrbit(const APawn* Pawn) const
{
    if (UGameplayStatics::IsGamePaused(this))
    {
        return false;
    }
    const UHumanFishingPlayerUI* UI = Pawn->FindComponentByClass<UHumanFishingPlayerUI>();
    if (!UI)
    {
        return true;
    }
    // The fishing camera owns the spring arm while casting and reeling; menus need the mouse.
    const UHumanFishingInventory* Inventory = UI->GetInventory();
    return !UI->IsFishingCameraActive() && !(Inventory && Inventory->HasActiveBaitUse()) && !UI->IsShopOpen()
        && !UI->IsBackpackOpen() && !UI->IsGalleryOpen() && !UI->IsTutorialOpen();
}

bool UHumanFishingOrbitCamera::AttachToBoom(const APawn* Pawn)
{
    USpringArmComponent* Arm = Pawn->FindComponentByClass<USpringArmComponent>();
    // Orbiting works by overriding the rotation the arm would take from the controller.
    if (!Arm || !Arm->bUsePawnControlRotation || Arm->IsUsingAbsoluteRotation())
    {
        return false;
    }
    Boom = Arm;
    SavedRelativeRotation = Arm->GetRelativeRotation();
    bSavedInheritPitch = Arm->bInheritPitch;
    bSavedInheritYaw = Arm->bInheritYaw;
    // With inheritance off, the arm reads these axes from its relative rotation as world angles.
    Arm->bInheritPitch = false;
    Arm->bInheritYaw = false;
    return true;
}

void UHumanFishingOrbitCamera::ApplyView()
{
    if (USpringArmComponent* Arm = Boom.Get())
    {
        Arm->SetRelativeRotation(FRotator(View.Pitch, View.Yaw, SavedRelativeRotation.Roll));
    }
}

void UHumanFishingOrbitCamera::SetLookBlocked(APlayerController* Controller, bool bBlocked)
{
    // SetIgnoreLookInput is a counter shared with menus, so only undo a block this component added.
    if (bBlocked && !LookBlockedOn.IsValid() && Controller)
    {
        Controller->SetIgnoreLookInput(true);
        LookBlockedOn = Controller;
    }
    else if (!bBlocked)
    {
        if (APlayerController* Blocked = LookBlockedOn.Get())
        {
            Blocked->SetIgnoreLookInput(false);
        }
        LookBlockedOn.Reset();
    }
}

void UHumanFishingOrbitCamera::StopOrbit()
{
    SetLookBlocked(nullptr, false);
    if (USpringArmComponent* Arm = Boom.Get())
    {
        Arm->SetRelativeRotation(SavedRelativeRotation);
        Arm->bInheritPitch = bSavedInheritPitch;
        Arm->bInheritYaw = bSavedInheritYaw;
    }
    Boom.Reset();
    Phase = EPhase::Idle;
}

void UHumanFishingOrbitCamera::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    const APawn* Pawn = Cast<APawn>(GetOwner());
    APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
    if (!Controller || !Controller->IsLocalController())
    {
        if (Phase != EPhase::Idle) StopOrbit();
        return;
    }
    if (TickAfter.Get() != Controller)
    {
        // Read the mouse after the controller has processed this frame's input.
        AddTickPrerequisiteActor(Controller);
        TickAfter = Controller;
    }
    if (!CanOrbit(Pawn))
    {
        if (Phase != EPhase::Idle) StopOrbit();
        return;
    }

    const bool bHeld = Controller->IsInputKeyDown(OrbitKey);
    const FRotator Heading = Controller->GetControlRotation().GetNormalized();
    switch (Phase)
    {
    case EPhase::Idle:
        if (!bHeld || !AttachToBoom(Pawn))
        {
            return;
        }
        View = FRotator(Heading.Pitch, Heading.Yaw, 0.f);
        SetLookBlocked(Controller, true);
        Phase = EPhase::Orbiting;
        break;

    case EPhase::Orbiting:
        if (bHeld)
        {
            float DeltaX = 0.f, DeltaY = 0.f;
            Controller->GetInputMouseDelta(DeltaX, DeltaY);
            View = FHumanFishingOrbitMath::ApplyInput(View, FVector2D(DeltaX, DeltaY), DegreesPerMouseUnit, MinPitch, MaxPitch);
            break;
        }
        SetLookBlocked(Controller, false);
        if (CVarOrbitKeepView.GetValueOnGameThread())
        {
            // The fish now heads where the camera was looking.
            Controller->SetControlRotation(View);
            StopOrbit();
            return;
        }
        Phase = EPhase::Returning;
        [[fallthrough]];

    case EPhase::Returning:
        if (bHeld)
        {
            SetLookBlocked(Controller, true);
            Phase = EPhase::Orbiting;
            break;
        }
        // Mouse look works again here, so the camera chases wherever the player is now steering.
        View = FHumanFishingOrbitMath::StepToward(View, Heading, DeltaTime, ReturnSpeed);
        if (FHumanFishingOrbitMath::IsSettled(View, Heading))
        {
            StopOrbit();
            return;
        }
        break;
    }
    ApplyView();
}

void UHumanFishingOrbitCamera::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopOrbit();
    Super::EndPlay(EndPlayReason);
}
