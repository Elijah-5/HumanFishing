#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HumanFishingEditorLibrary.generated.h"
class UBlueprint;
class USkeletalMesh;
class UAnimSequence;
UCLASS()
class HUMANFISHINGEDITOR_API UHumanFishingEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool RebuildBeachNavigation();
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Editor")
    static FString CreateGalleryParticles();
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool ExtendFishingCastRange(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static FString DescribeVisitorPose(USkeletalMesh* Mesh,UAnimSequence* Animation,float Time);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static FString DescribeVisitorSkeleton(USkeletalMesh* Mesh);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool RebindVisitorReferencePose(USkeletalMesh* Mesh,USkeletalMesh* Reference);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static FString DescribeBlueprint(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static FString DescribeBlueprintSnapshot(const FString& ContentDirectory,const FString& RelativePackage,const FString& Label);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static FString MergeFishingBlueprintDelta(UBlueprint* Target,UBlueprint* Base,UBlueprint* Incoming);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool PatchFishingBlueprint(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool PatchFishingAudio(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static bool PatchFishingScroll(UBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="Human Fishing|Editor")
    static int32 ReplaceTemplateMesh(UBlueprint* Blueprint, USkeletalMesh* Mesh);
    UFUNCTION(BlueprintCallable,Category="Human Fishing|Editor")
    static bool HideLegacyHUD(UBlueprint* Blueprint);
};
