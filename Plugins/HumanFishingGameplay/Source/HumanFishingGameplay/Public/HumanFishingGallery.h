#pragma once
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "HumanFishingGallery.generated.h"

class UHumanFishingInventory;
class UHumanFishingCatalog;
class UHumanFishingPlayerUI;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
class UHumanFishingGalleryMenu;
class UNiagaraComponent;
class UDirectionalLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;
struct FHumanFishingGalleryVisual
{
    int32 CatchId=INDEX_NONE;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TArray<TWeakObjectPtr<UActorComponent>> Parts;
};

UCLASS()
class HUMANFISHINGGAMEPLAY_API AHumanFishingGallery : public AActor
{
    GENERATED_BODY()
public:
    AHumanFishingGallery();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    static AHumanFishingGallery* FindNearby(const APawn* Fish);
    void OpenGallery();
    void RefreshDisplays();
    const UHumanFishingCatalog* GetCatalog() const;
    UHumanFishingInventory* GetInventory() const;
    FVector ConsoleLocation() const;
    int32 GetDisplayComponentCount() const { return Bodies.Num(); }
private:
    uint32 Signature=MAX_uint32;
    int32 BuiltCapacity=INDEX_NONE;
    bool bBuiltOnce=false;
    TArray<FHumanFishingGalleryVisual> SlotVisuals;
    TArray<TWeakObjectPtr<UNiagaraComponent>> Particles;
    TArray<TWeakObjectPtr<UDirectionalLightComponent>> FillLights;
    TArray<TWeakObjectPtr<UPointLightComponent>> PearlLights;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> TrimMeshes,RoomMeshes;
    bool bInputEnabled=false;
    UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> Generated;
    UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Bodies;
    UPROPERTY(Transient) TObjectPtr<UHumanFishingGalleryMenu> Menu;
};

UCLASS()
class HUMANFISHINGGAMEPLAY_API UHumanFishingGalleryMenu : public UUserWidget
{
    GENERATED_BODY()
public:
    void CloseGallery();
    UHumanFishingPlayerUI* GetPlayerUI() const;
    UPROPERTY() TObjectPtr<AHumanFishingGallery> Gallery;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
private:
    void RestoreGame();
    bool bOwnsPause=false;
    TSharedPtr<SWidget> Content;
};
