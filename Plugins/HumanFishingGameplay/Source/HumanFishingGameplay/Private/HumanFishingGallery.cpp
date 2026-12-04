#include "HumanFishingGallery.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingVisitorAnimation.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

AHumanFishingGallery::AHumanFishingGallery()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("GalleryRoot"));
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickInterval=.2f;InputPriority=180;
}
UHumanFishingInventory* AHumanFishingGallery::GetInventory() const
{return GetGameInstance()?GetGameInstance()->GetSubsystem<UHumanFishingInventory>():nullptr;}
const UHumanFishingCatalog* AHumanFishingGallery::GetCatalog() const
{auto* Fish=UGameplayStatics::GetPlayerPawn(this,0);auto* UI=Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;return UI?UI->GetCatalog():nullptr;}
FVector AHumanFishingGallery::ConsoleLocation() const
{return GetActorTransform().TransformPosition(FVector(-210,0,95));}
AHumanFishingGallery* AHumanFishingGallery::FindNearby(const APawn* Fish)
{
    if(!Fish)return nullptr;
    for(TActorIterator<AHumanFishingGallery> It(Fish->GetWorld());It;++It)
        if(FVector::DistSquared(Fish->GetActorLocation(),It->ConsoleLocation())<FMath::Square(350.f))return *It;
    return nullptr;
}
void AHumanFishingGallery::BeginPlay()
{
    Super::BeginPlay();if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {EnableInput(PC);InputComponent->BindKey(EKeys::E,IE_Pressed,this,&AHumanFishingGallery::OpenGallery).bConsumeInput=true;DisableInput(PC);}
    RefreshDisplays();
}
void AHumanFishingGallery::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* Fish=UGameplayStatics::GetPlayerPawn(this,0);auto* UI=Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;
    const bool Nearby=FindNearby(Fish)==this && UI && !UI->IsBackpackOpen() && !UI->IsShopOpen() && !UI->IsGalleryOpen() && !UI->IsTutorialOpen();
    if(Nearby!=bInputEnabled)if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {if(Nearby)EnableInput(PC);else DisableInput(PC);bInputEnabled=Nearby;}
    RefreshDisplays();
    for(auto Body:Bodies)if(Body)
    {const float Distance=Fish?FVector::Distance(Fish->GetActorLocation(),Body->GetComponentLocation()):MAX_flt;
     Body->SetVisibility(Distance<4200.f,true);Body->SetComponentTickInterval(Distance<1800.f?0.f:.1f);Body->SetComponentTickEnabled(Distance<4200.f);}
    for(int32 N=Particles.Num()-1;N>=0;--N)
    {auto* C=Particles[N].Get();if(!C){Particles.RemoveAt(N);continue;}
     const float Distance=Fish?FVector::Distance(Fish->GetActorLocation(),C->GetComponentLocation()):MAX_flt;
     const bool Crown=C->ComponentHasTag(TEXT("GalleryCrown"));
     C->SetRelativeRotation(FRotator(0,GetWorld()->GetTimeSeconds()*(Crown?16.f:-12.f),0));
     if(Crown)
     {if(Distance>1900.f && C->IsActive())C->DeactivateImmediate();else if(Distance<1700.f && !C->IsActive())C->Activate(true);continue;}
     if(Distance>3500.f){if(C->IsActive())C->DeactivateImmediate();continue;}
     const bool WasFar=C->ComponentHasTag(TEXT("GalleryFar"));const bool Far=WasFar?Distance>=1700.f:Distance>1900.f;
     if(Far!=WasFar)
     {const TCHAR* Color=C->ComponentHasTag(TEXT("Red"))?TEXT("Red"):C->ComponentHasTag(TEXT("Gold"))?TEXT("Gold"):TEXT("Purple");
      const FString Path=FString(TEXT("/Game/HumanFishing/Gallery/Particles/NS_Gallery"))+(Far?TEXT("Far"):TEXT(""))+Color;
      if(auto* System=LoadObject<UNiagaraSystem>(nullptr,*Path)){C->SetAsset(System);if(Far)C->ComponentTags.Add(TEXT("GalleryFar"));else C->ComponentTags.Remove(TEXT("GalleryFar"));C->Activate(true);}}
     else if(!C->IsActive() && Distance<3300.f)C->Activate(true);}

}
void AHumanFishingGallery::OpenGallery()
{
    auto* PC=UGameplayStatics::GetPlayerController(this,0);auto* Fish=PC?PC->GetPawn():nullptr;
    auto* UI=Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;
    if(!PC || !UI || FindNearby(Fish)!=this || UI->IsBackpackOpen() || UI->IsShopOpen() || UI->IsGalleryOpen() || UI->IsTutorialOpen())return;
    Menu=CreateWidget<UHumanFishingGalleryMenu>(PC);Menu->Gallery=this;Menu->AddToViewport(80);
}
void AHumanFishingGallery::RefreshDisplays()
{
    auto* Inventory=GetInventory();const auto* Catalog=GetCatalog();if(!Inventory || !Catalog)return;
    uint32 NewSignature=GetTypeHash(Inventory->GetExhibitCapacity());const auto Entries=Inventory->GetExhibits();
    for(const auto& E:Entries)NewSignature=HashCombine(NewSignature,HashCombine(GetTypeHash(E.Catch.Id),GetTypeHash(E.Slot)));
    if(NewSignature==Signature)return;Signature=NewSignature;
    const int32 Capacity=Inventory->GetExhibitCapacity();
    TSet<int32> PreviousIds;for(const auto& V:SlotVisuals)if(V.CatchId!=INDEX_NONE)PreviousIds.Add(V.CatchId);
    const bool Structural=BuiltCapacity!=Capacity;
    if(Structural)
    {for(auto Component:Generated)if(Component)Component->DestroyComponent();Generated.Reset();FillLights.Reset();TrimMeshes.Reset();RoomMeshes.Reset();BuiltCapacity=Capacity;}
    Bodies.Reset();SlotVisuals.SetNum(Capacity);
    const TCHAR* Root=TEXT("/Game/HumanFishing/Gallery/");
    auto Mesh=[&](const TCHAR* Name,FVector Location,FRotator Rotation=FRotator::ZeroRotator,FVector Scale=FVector(1))
    {
        auto* C=NewObject<UStaticMeshComponent>(this);AddInstanceComponent(C);C->SetupAttachment(RootComponent);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(FString(Root)+Name)));C->SetRelativeLocation(Location);C->SetRelativeRotation(Rotation);C->SetRelativeScale3D(Scale);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetLightingChannels(false,true,false);
        if(FString(Name).Contains(TEXT("Glass")) || FString(Name).Contains(TEXT("Halo")) || FString(Name).Contains(TEXT("Sparkle")))C->SetCastShadow(false);
        if(FString(Name).Contains(TEXT("Halo")) || FString(Name).Contains(TEXT("Sparkle")))C->SetCullDistance(2800.f);
        C->RegisterComponent();Generated.Add(C);return C;
    };
    auto Box=[&](FVector Location,FVector Extent)
    {auto* C=NewObject<UBoxComponent>(this);AddInstanceComponent(C);C->SetupAttachment(RootComponent);C->SetRelativeLocation(Location);C->SetBoxExtent(Extent);
     C->SetCollisionProfileName(TEXT("BlockAll"));C->SetCanEverAffectNavigation(false);C->RegisterComponent();Generated.Add(C);};
    auto Glow=[](UStaticMeshComponent* C,int32 Level)
    {
        const FLinearColor Color=Level>=5?FLinearColor(1,.12f,.38f):Level==4?FLinearColor(1,.68f,.14f):FLinearColor(.55f,.22f,1);
        if(auto* M=C->CreateAndSetMaterialInstanceDynamic(0)){M->SetVectorParameterValue(TEXT("RarityColor"),Color);M->SetScalarParameterValue(TEXT("RarityGlow"),Level>=5?2.f:Level==4?1.2f:Level==3?.2f:0.f);}
    };
    int32 Highest=0,GoldCount=0,RedCount=0;
    for(const auto& E:Entries)if(const auto* P=Catalog->Types.Find(E.Catch.Type))
    {const int32 R=static_cast<int32>(P->Rarity);Highest=FMath::Max(Highest,R);GoldCount+=R==4;RedCount+=R==5;}
    const float LightLevel=1.f+FMath::Min(2.f,GoldCount*.18f+RedCount*.3f);
    if(Structural)
    {
        Mesh(TEXT("SM_GalleryConsole"),FVector(-210,0,0));
        if(Capacity)
        {
            const FRotator Angles[]={FRotator(-35,-35,0),FRotator(-20,140,0),FRotator(40,55,0)};
            const FLinearColor Colors[]={FLinearColor(1.f,.94f,.84f),FLinearColor(.9f,.94f,1.f),FLinearColor(.72f,.86f,1.f)};
            for(int32 N=0;N<3;++N)
            {auto* C=NewObject<UDirectionalLightComponent>(this);AddInstanceComponent(C);C->SetupAttachment(RootComponent);
             C->SetMobility(EComponentMobility::Movable);C->SetRelativeRotation(Angles[N]);C->SetLightColor(Colors[N]);C->SetCastShadows(false);C->SetLightingChannels(false,true,false);C->RegisterComponent();Generated.Add(C);FillLights.Add(C);}
            TrimMeshes.Add(Mesh(TEXT("SM_Gallery_PearlShell"),FVector::ZeroVector,FRotator(0,90,0)));
            const int32 Rows=(Capacity+1)/2;
            for(int32 Row=0;Row<=Rows;++Row)
            {const float X=165.f+Row*335.f;TrimMeshes.Add(Mesh(TEXT("SM_Gallery_PearlGate"),FVector(X,0,0),FRotator(0,90,0)));
             for(float Side:{-1.f,1.f}){Box(FVector(X,Side*205,145),FVector(55,35,145));}Box(FVector(X,0,470),FVector(55,230,25));}
            for(int32 Slot=0;Slot<Capacity;++Slot)
            {const float Side=Slot%2==0?-1.f:1.f;const FVector P(332.5f+(Slot/2)*335.f,Side*290.f,0);const FRotator R(0,Side>0?180.f:0.f,0);
             RoomMeshes.Add(Mesh(TEXT("SM_Gallery_EmeraldShrine"),P,R));for(const TCHAR* Part:{TEXT("Front"),TEXT("Left"),TEXT("Right")})Mesh(*(FString(TEXT("SM_Gallery_EmeraldGlass_"))+Part),P,R);
             Box(P+FVector(0,0,190),FVector(161,138,190));}
        }
    }
    const float Lux[]={5.f,3.f,2.f};for(int32 N=0;N<FillLights.Num();++N)if(auto* C=FillLights[N].Get())C->SetIntensity(Lux[N]*LightLevel);
    for(auto Weak:TrimMeshes)if(auto* C=Weak.Get())Glow(C,Highest);
    for(int32 Slot=0;Slot<Capacity;++Slot)
    {
        const float Side=Slot%2==0?-1.f:1.f;const FVector Position(332.5f+(Slot/2)*335.f,Side*290.f,0);
        const auto* Entry=Entries.FindByPredicate([=](const auto& E){return E.Slot==Slot;});
        const auto* Profile=Entry?Catalog->Types.Find(Entry->Catch.Type):nullptr;const int32 Rarity=Profile?static_cast<int32>(Profile->Rarity):0;
        if(RoomMeshes.IsValidIndex(Slot))if(auto* C=RoomMeshes[Slot].Get())Glow(C,Rarity);
        auto& Visual=SlotVisuals[Slot];const int32 Id=Entry?Entry->Catch.Id:INDEX_NONE;
        if(Visual.CatchId==Id){if(Visual.Body.IsValid())Bodies.Add(Visual.Body.Get());continue;}
        for(auto Part:Visual.Parts){if(Part.IsValid())Part->DestroyComponent();}Visual.Parts.Reset();Visual.Body.Reset();Visual.CatchId=Id;
        if(!Profile || !Profile->BeachMesh)continue;
        auto* Body=NewObject<USkeletalMeshComponent>(this);AddInstanceComponent(Body);Body->SetupAttachment(RootComponent);
        Body->SetSkeletalMeshAsset(Profile->BeachMesh);
        auto* PawnClass=LoadClass<ACharacter>(nullptr,TEXT("/Game/HumanFishing/Fishing/BP_BeachHuman.BP_BeachHuman_C"));
        const auto* Template=PawnClass?PawnClass->GetDefaultObject<ACharacter>()->GetMesh():nullptr;
        Body->SetRelativeRotation(FRotator(0,Side>0?-90.f:90.f,0)+(Template?Template->GetRelativeRotation():FRotator::ZeroRotator));
        FVector BodyScale=Template?Template->GetRelativeScale3D():FVector(1);
        const FBox BodyBounds=Profile->BeachMesh->GetBounds().GetBox();
        BodyScale*=FMath::Min(1.f,165.f/FMath::Max(1.f,float(BodyBounds.GetSize().Z)*BodyScale.Z));
        Body->SetRelativeLocation(Position+FVector(0,Side*20,108-BodyBounds.Min.Z*BodyScale.Z));
        Body->SetRelativeScale3D(BodyScale);Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);Body->SetAnimInstanceClass(LoadClass<UAnimInstance>(nullptr,TEXT("/Game/HumanFishing/Fishing/ABP_BeachHuman.ABP_BeachHuman_C")));
        Body->SetLightingChannels(false,true,false);Body->RegisterComponent();Visual.Parts.Add(Body);Visual.Body=Body;Bodies.Add(Body);
        if(auto* Animation=Cast<UHumanFishingVisitorAnimation>(Body->GetAnimInstance()))
        {Animation->InitializeLocomotion(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/HumanFishing/Fishing/Art/A_BeachHuman_Idle.A_BeachHuman_Idle")));Animation->Configure(Profile);Animation->SetPreviewWalkSpeed(0);}
        for(const auto& Accessory:Profile->Accessories)if(Accessory.Mesh)
        {
            auto* Prop=NewObject<UStaticMeshComponent>(this);AddInstanceComponent(Prop);Prop->SetupAttachment(Body,Accessory.Bone);Prop->SetStaticMesh(Accessory.Mesh);
            FTransform Ref=FTransform::Identity;const auto& Skeleton=Profile->BeachMesh->GetRefSkeleton();
            for(int32 B=Skeleton.FindBoneIndex(Accessory.Bone);B!=INDEX_NONE;B=Skeleton.GetParentIndex(B))Ref=Ref*Skeleton.GetRefBonePose()[B];
            Prop->SetRelativeTransform(Ref.Inverse());Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);Prop->SetLightingChannels(false,true,false);Prop->RegisterComponent();Visual.Parts.Add(Prop);
        }
        if(Rarity>=3)
        {
            const TCHAR* Color=Rarity==5?TEXT("Red"):Rarity==4?TEXT("Gold"):TEXT("Purple");
            auto Effect=[&](bool Burst,bool Crown=false)
            {
                const FString Path=FString(TEXT("/Game/HumanFishing/Gallery/Particles/NS_Gallery"))+(Burst?TEXT("Bloom"):Crown?TEXT("Crown"):TEXT(""))+Color;
                auto* System=LoadObject<UNiagaraSystem>(nullptr,*Path);if(!System)return;
                auto* C=NewObject<UNiagaraComponent>(this);AddInstanceComponent(C);C->SetupAttachment(RootComponent);C->SetRelativeLocation(Position+FVector(0,0,Crown?282:132));
                if(Crown)C->ComponentTags.Add(TEXT("GalleryCrown"));
                C->ComponentTags.Add(FName(Color));
                C->SetAsset(System);C->SetAutoActivate(true);C->SetCastShadow(false);C->SetCanEverAffectNavigation(false);C->RegisterComponent();
                Visual.Parts.Add(C);if(!Burst)Particles.Add(C);
            };
            Effect(false);if(Rarity>=4)Effect(false,true);if(bBuiltOnce && !PreviousIds.Contains(Id))Effect(true);
        }
    }
    bBuiltOnce=true;
}
