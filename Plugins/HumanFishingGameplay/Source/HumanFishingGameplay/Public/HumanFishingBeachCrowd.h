#pragma once

#include "GameFramework/Actor.h"
#include "HumanFishingInventory.h"
#include "HumanFishingAudio.h"
#include "HumanFishingQTE.h"
#include "HumanFishingDoctorEncounter.h"
#include "HumanFishingBeachCrowd.generated.h"

class ACharacter;
class AAIController;
class AHUD;
class FAutoConsoleCommandWithWorldArgsAndOutputDevice;
class UAnimMontage;
class UBoxComponent;
class UHumanFishingBeachLayoutComponent;
class UStaticMeshComponent;

#if WITH_EDITOR
/** Beach areas the visitor AI derives from the Beach bounds, drawn by the editor layout preview. */
struct FHumanFishingBeachLayout
{
    /** Where FindInlandPoint picks walking destinations, before NavMesh projection. */
    FBox2D Roaming = FBox2D(ForceInit);

    /** X range of the SidePoint candidates where visitors arrive and leave. */
    double EntryMinX = 0.;
    double EntryMaxX = 0.;

    /** Y of the SidePoint candidates on the Max.Y (north) and Min.Y (south) sides. */
    double NorthY = 0.;
    double SouthY = 0.;
};
#endif

UCLASS()
class HUMANFISHINGGAMEPLAY_API AHumanFishingBeachCrowd : public AActor
{
    GENERATED_BODY()
    friend class UHumanFishingEditorLibrary;
    friend class AHumanFishingLifeguard;

public:
    AHumanFishingBeachCrowd();

    UPROPERTY(EditInstanceOnly, Category="Beach")
    TObjectPtr<AActor> Beach;

    UPROPERTY(EditAnywhere, Category="Beach")
    TSubclassOf<ACharacter> PedestrianClass;

    UPROPERTY(EditAnywhere, Category="Beach")
    TObjectPtr<UHumanFishingCatalog> Catalog;

    UPROPERTY(EditAnywhere, Category="Beach", meta=(ClampMin="1"))
    int32 MaxPedestrians = 6;

    UPROPERTY(EditAnywhere, Category="Beach", meta=(ClampMin="0.25"))
    float SpawnIntervalMin = 10.f;

    UPROPERTY(EditAnywhere, Category="Beach", meta=(ClampMin="0.25"))
    float SpawnIntervalMax = 16.f;

    UPROPERTY(EditInstanceOnly, Category="Beach")
    TMap<EHumanFishingRarity, int32> SpawnWeightOverrides;

    UPROPERTY(EditAnywhere, Category="Beach")
    FName SpawnRegion = TEXT("Shore");
    UPROPERTY(EditAnywhere, Category="Beach")
    bool bIgnoreCatchRequirements = false;
    UPROPERTY(EditAnywhere, Category="Beach")
    bool bAllowUniqueVisitorRecapture = false;
    UPROPERTY(EditAnywhere, Category="Beach", meta=(ClampMin="0"))
    int32 InitialVisitors = 0;

    /** Shared eligibility policy; normal rarity pools sample their members uniformly. */
    static bool IsTypeEligible(const FHumanFishingCatchType& Type, FName Region, int32 Captures,
        bool bIgnoreRequirements, bool bAllowRecapture, bool bPreviouslyCaught, bool bAlreadyPresent);
    static int32 MoonPhase(double Elapsed);
    /** Collection assist applies only to an uncaught Doctor in Moonlit Ruins. */
    static bool IsFirstDoctorBoostActive(const TMap<FName,FHumanFishingCatchType>& Types,
        const TSet<FName>& CaughtTypes,FName Region);

#if WITH_EDITORONLY_DATA
    /**
     * Draws the Beach bounds (cyan), the walking destination range (green), and the candidate entry and exit
     * lines (orange) in the editor viewport. Never drawn in game.
     */
    UPROPERTY(EditAnywhere, Category="Beach")
    bool bShowBeachLayout = true;
#endif

#if WITH_EDITOR
    static FHumanFishingBeachLayout GetBeachLayout(const FBox& Bounds);
#endif

    /** Spawn a registered visitor on the beach NavMesh near a restroom exit.
     * Returns nullptr when the crowd is full or the exit has no safe spawn location.
     * ExitLocation is a world position; its Z is projected to the beach floor.
     */
    UFUNCTION(BlueprintCallable, Category="Beach|Restroom")
    ACharacter* SpawnRestroomVisitor(FVector ExitLocation, FRotator ExitRotation);

    UFUNCTION(BlueprintCallable, Category="Beach")
    void ToggleBait();

    UFUNCTION(BlueprintCallable, Category="Beach|Net")
    bool PlaceNet(FVector Landing);

    UFUNCTION(BlueprintCallable, Category="Beach|Net")
    bool LandReeledNet();

    UFUNCTION(BlueprintPure, Category="Beach|Net")
    ACharacter* GetNetHookTarget() const;

    UFUNCTION(BlueprintPure, Category="Beach")
    FVector GetFishingRingAnchor(const ACharacter* Visitor) const;

    UFUNCTION(BlueprintPure, Category="Beach|Net")
    ACharacter* GetReeledPassenger() const;

    UFUNCTION(BlueprintCallable, Category="Beach|Net")
    void CancelNetBait();

    UFUNCTION(BlueprintPure, Category="Beach|Net")
    bool DidNetEscape() const;

    UFUNCTION(BlueprintCallable, Category="Beach")
    void SetCastBaitMesh(UStaticMeshComponent* Visual) const;

    UFUNCTION(BlueprintCallable, Category="Beach|Fishing")
    bool CanAdvanceReel(ACharacter* Pedestrian);
    /** Unified wheel / touchpad pulse; zero-valued axis events are ignored. */
    void ReelWheelAxis(float Value);

    UFUNCTION(BlueprintPure, Category="Beach")
    bool IsOnBeach(FVector Position) const;

    /** Returns true when a visitor takes the regular line. Net occupants are hooked on click. */
    UFUNCTION(BlueprintCallable, Category="Beach")
    bool ObserveBait(int32 CastId, FVector Bait, FVector Goal, double Appeal,
        ACharacter*& Candidate, double& Interest);

    UFUNCTION(BlueprintCallable, Category="Beach")
    bool ReleaseTarget(ACharacter* Pedestrian);

    UFUNCTION(BlueprintCallable, Category="Beach")
    void IgnoreCast(ACharacter* Pedestrian, int32 CastId);

    UFUNCTION(BlueprintPure, Category="Beach")
    FName GetCatchType(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    double GetInterestDecay(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    double GetLineWear(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    bool NeedsWaterContact(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    bool IsWaterReel(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    bool CanStartSpecialReel(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    bool UsesSpecialReel(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    bool HasMissedBrace(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintCallable, Category="Beach")
    void DrawBraceReel(AHUD* HUD, const ACharacter* Pedestrian, int32 SizeX, int32 SizeY) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    FString GetInterestCaption(const ACharacter* Pedestrian) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    FString GetReelPrompt(const ACharacter* Pedestrian, const FString& DefaultText) const;

    UFUNCTION(BlueprintPure, Category="Beach")
    UAnimMontage* GetInspectAnimation(const ACharacter* Pedestrian, UAnimMontage* DefaultAnimation) const;

    UFUNCTION(BlueprintCallable, Category="Beach")
    void BeginReelSession(ACharacter* Pedestrian, const ACharacter* Fish, FVector ShoreGoal);

    UFUNCTION(BlueprintCallable, Category="Beach")
    void SetReelInput(ACharacter* Pedestrian, bool bPulling);

    /** Consumes gameplay left clicks only while a reel QTE is visible. */
    bool SubmitReelClick();
    const FHumanFishingClickQTE* GetActiveClickQTE() const;
    bool HasActiveReel() const;
    bool FilterReelWheel();
    /** 0=no encounter, 1=not ready, 2=one completed award, 3=already awarded. */
    int32 DoctorCaptureStatus() const;
    void MarkDoctorCaptureStored(){bDoctorAwardStored=true;}

    UFUNCTION(BlueprintCallable, Category="Beach")
    double SampleLineWear(ACharacter* Pedestrian);

    // -1 for a blocked route, 0 while pulling, 1 at contact.
    UFUNCTION(BlueprintCallable, Category="Beach")
    int32 AdvanceContactReel(ACharacter* Pedestrian, const ACharacter* Fish, double& Progress);

    // The same result codes as AdvanceContactReel, also used for Elijah's dry reel.
    UFUNCTION(BlueprintCallable, Category="Beach")
    int32 AdvanceSpecialReel(ACharacter* Pedestrian, const ACharacter* Fish, double& Progress);

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    enum class EVisitPhase : uint8
    {
        Entering,
        Staying,
        Leaving
    };

    enum class EWaterReelPhase : uint8
    {
        Dry,
        Crossing,
        InWater,
        Returning
    };

    struct FBraceReel
    {
        double StartDistance = 0.;
        double PullSeconds = 0.;
        double WearSeconds = 0.;
        double Progress = 0.;
        double CueStarted = -1.;
        int32 Resolved = 0;
        bool bStruck = false;
        bool bMissed = false;
        bool bNeedsRoute = false;

        bool IsBracing() const { return CueStarted >= 0.; }
    };

    struct FVisitor
    {
        TWeakObjectPtr<ACharacter> Pawn;
        FName Type;
        EVisitPhase Phase = EVisitPhase::Entering;
        TOptional<FVector> Destination;
        double RouteStartedAt = 0;
        double RouteAfter = 0;
        double StayUntil = 0;
        double CheckPathAfter = 0;
        double Interest = 0;
        double ReelStartedAt = 0;
        double LastWearSample = 0;
        double ExtraWear = 0;
        double TensionSeconds = 0.;
        double TotalReelDistance = 1;
        FVector ShoreGoal = FVector::ZeroVector;
        FVector DryAnchor = FVector::ZeroVector;
        FVector WaterAnchor = FVector::ZeroVector;
        FVector FishAnchor = FVector::ZeroVector;
        EWaterReelPhase WaterPhase = EWaterReelPhase::Dry;
        FBraceReel Brace;
        FHumanFishingClickQTE ClickQTE;
        FHumanFishingDoctorEncounter Doctor;
        bool bDoctorRetry=false;
        double WearSeconds=0., WaterWearSeconds=0., PullSinceQTE=0., ReelQuietSeconds=0.;
        double LastWheelAt=-100., QTEAfter=0.;
        bool bWheelRearm=false;
        int32 MoonPenaltyCycle = INDEX_NONE;
        int32 LastMoonPhase = INDEX_NONE;
        int32 IgnoredCast = INDEX_NONE;
        bool bReelActive = false;
        bool bScrollDriven = false;
        uint64 WheelFrame = MAX_uint64;
        double RouteBlockedAt = -1., RetryRouteAt = 0.;
        bool bPulling = false;
        FHumanFishingAudioGate AudioWarning;
        bool bReachedWaterAnchor = false;
        bool bCanReachBait = false;
        bool bExitNorth = false;
    };

    void QueueSpawn(double Now);
    bool SpawnVisitor(double Now, bool bNorth, FName Type, FVector Point, bool bStartInland = false);
#if !UE_BUILD_SHIPPING
    static FAutoConsoleCommandWithWorldArgsAndOutputDevice DeveloperCommand;
    void RunDeveloperCommand(const TArray<FString>& Args, FOutputDevice& Output);
#endif
    void WalkVisitors(double Now);
    bool AdvanceVisitor(FVisitor& Visitor, ACharacter& Pawn, double Now);
    bool StartRoute(FVisitor& Visitor, AAIController& AI, FVector Goal, double Now);
    void BeginStay(FVisitor& Visitor, double Now);
    void AdvanceReturn(FVisitor& Visitor, ACharacter& Pawn, float DeltaSeconds);
    bool FindInlandPoint(ACharacter& Pawn, bool bRoaming, FVector& Destination) const;
    bool ProjectToBeach(FVector Point, FVector& Projected) const;
    bool CanReach(ACharacter& Pawn, FVector Goal) const;
    bool UsesBraceReel(const ACharacter* Pedestrian) const;
    bool UsesMoonReel(const ACharacter* Pedestrian) const;
    bool UsesDoctorReel(const FVisitor& Visitor) const;
    void StartDoctorChallenge(FVisitor& Visitor,ACharacter& Pawn);
    bool RelocateDoctor(FVisitor& Visitor,ACharacter& Pawn);
    void DoctorBurst(const FVector& Position) const;
    void SetDoctorAppearance(FVisitor& Visitor,ACharacter& Pawn,bool PhaseTwo);
    int32 AdvanceDoctorReel(FVisitor& Visitor,ACharacter& Pawn,double& Progress);
    int32 AdvanceMoonReel(FVisitor& Visitor, ACharacter& Pawn, double& Progress);
    void SampleBrace(FVisitor& Visitor, ACharacter& Pawn, double Elapsed);
    void TickReel(FVisitor& Visitor,ACharacter& Pawn,float Delta);
    void StartClickQTE(FVisitor& Visitor,ACharacter& Pawn,int32 Count,double Window);
    void ClickPressed() { SubmitReelClick(); }
    void WheelPressed() { ReelWheelAxis(1.f); }
    void RefreshFishingBounds();
    TWeakObjectPtr<AActor> FishingActor;
    int32 AdvanceBraceReel(FVisitor& Visitor, ACharacter& Pawn, double& Progress);
    FVector SidePoint(bool bNorth) const;
    FName ChooseType() const;
    FName ChooseTypeForProgress(const TSet<FName>& CaughtTypes,int32 Captures) const;
    FVisitor* FindVisitor(const ACharacter* Pedestrian);
    const FVisitor* FindVisitor(const ACharacter* Pedestrian) const;
    const FHumanFishingCatchType* FindProfile(const FVisitor* Visitor) const;

    virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
    virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
    EHumanFishingBait GetCastBait() const;
    void EnterNet(ACharacter* Pawn);
    void StartNetReel(ACharacter* Lead);
    void ReleaseNet(bool bHaul);

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Net;
    UPROPERTY(Transient)
    TObjectPtr<UBoxComponent> NetTrigger;
    TArray<TWeakObjectPtr<ACharacter>> NetOccupants;
    FTransform PassengerStart;
    bool bPassengerCollision = true;
    bool bNetBaited = false;
    double NetEscapeAt = 0.;

    TArray<FVisitor> Visitors;
    TWeakObjectPtr<ACharacter> HeldVisitor;
    /** Freed by the lifeguard captain; walks off the beach once the fishing Blueprint releases it. */
    TWeakObjectPtr<ACharacter> RescuedVisitor;
    FBox BeachBounds = FBox(ForceInit);
    double SpawnAt = 0;
    double NextCrowdUpdate = 0;
    double HeldSince = 0;
    int32 InitialVisitorsRemaining = 0;
    int32 ObservedCast = INDEX_NONE;
    int32 RepeatedSide = 0;
    bool bLastSpawnNorth = false;
    bool bQTEInputEnabled = false;
    double DoctorAwardUntil=-1.;
    bool bDoctorAwardStored=false;
    EHumanFishingBait CastBait = EHumanFishingBait::Dollar;

#if WITH_EDITORONLY_DATA
    UPROPERTY()
    TObjectPtr<UHumanFishingBeachLayoutComponent> BeachLayout;
#endif
};
