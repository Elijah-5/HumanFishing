#include "HumanFishingEditorLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraScript.h"
#include "NiagaraScriptSource.h"
#include "NiagaraGraph.h"
#include "NiagaraNodeFunctionCall.h"
#include "NiagaraNodeOutput.h"
#include "NiagaraSpriteRendererProperties.h"
#include "ViewModels/Stack/NiagaraStackGraphUtilities.h"
#include "NiagaraSystemFactoryNew.h"
#include "NiagaraEditorUtilities.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

FString UHumanFishingEditorLibrary::CreateGalleryParticles()
{
    auto* Template=LoadObject<UNiagaraEmitter>(nullptr,TEXT("/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"));
    if(!Template)return TEXT("ERROR: Fountain template unavailable");
    FString Report;
    for(const TCHAR* Name:{TEXT("NS_GalleryPurple"),TEXT("NS_GalleryGold"),TEXT("NS_GalleryRed"),TEXT("NS_GalleryFarPurple"),TEXT("NS_GalleryFarGold"),TEXT("NS_GalleryFarRed"),TEXT("NS_GalleryCrownGold"),TEXT("NS_GalleryCrownRed"),TEXT("NS_GalleryBloomPurple"),TEXT("NS_GalleryBloomGold"),TEXT("NS_GalleryBloomRed")})
    {
        const FString Path=FString(TEXT("/Game/HumanFishing/Gallery/Particles/"))+Name;
        auto* System=LoadObject<UNiagaraSystem>(nullptr,*(Path+TEXT(".")+Name));
        if(!System)
        {
            auto* Factory=NewObject<UFactory>(GetTransientPackage(),LoadClass<UFactory>(nullptr,TEXT("/Script/NiagaraEditor.NiagaraSystemFactoryNew")));
            System=Cast<UNiagaraSystem>(Factory->FactoryCreateNew(UNiagaraSystem::StaticClass(),CreatePackage(*Path),FName(Name),RF_Public|RF_Standalone,nullptr,GWarn));
            FAssetRegistryModule::AssetCreated(System);
        }
        System->WaitForCompilationComplete();
        const bool Burst=FString(Name).Contains(TEXT("Bloom"));
        const bool Far=FString(Name).Contains(TEXT("Far")),CrownAsset=FString(Name).Contains(TEXT("Crown"));
        const int32 Rarity=FString(Name).Contains(TEXT("Red"))?2:FString(Name).Contains(TEXT("Gold"))?1:0;
        auto* Source=Burst?LoadObject<UNiagaraEmitter>(nullptr,TEXT("/Niagara/DefaultAssets/Templates/Emitters/SimpleSpriteBurst.SimpleSpriteBurst")):Template;
        if(!Source)return TEXT("ERROR: burst template unavailable");
        TSet<FGuid> Old;for(const auto& H:System->GetEmitterHandles())Old.Add(H.GetId());System->RemoveEmitterHandlesById(Old);
        for(int32 N=0;N<(Burst || Far || CrownAsset?1:2);++N)
        {
            const auto Id=FNiagaraEditorUtilities::AddEmitterToSystem(*System,*Source,Source->GetExposedVersion().VersionGuid);
            for(auto& H:System->GetEmitterHandles())if(H.GetId()==Id)H.SetName(FName(CrownAsset?TEXT("Crown"):N==0?TEXT("Core"):TEXT("Outer")),*System);
        }
        System->bFixedBounds=true;System->SetFixedBounds(FBox(FVector(-150,-150,-60),FVector(150,150,230)));
        System->SetWarmupTime(Burst?0.f:3.f);
        int32 Index=0;
        for(auto& Handle:System->GetEmitterHandles())
        {
            auto Instance=Handle.GetInstance();auto* Data=Instance.GetEmitterData();if(!Data)continue;
            Data->RemoveParent();Data->SimTarget=ENiagaraSimTarget::CPUSim;Data->bLocalSpace=true;
            for(auto* Renderer:Data->GetRenderers())if(auto* Sprite=Cast<UNiagaraSpriteRendererProperties>(Renderer))
                Sprite->Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HumanFishing/Gallery/Particles/M_GalleryParticle.M_GalleryParticle"));
            if(Burst)if(auto* SpawnSource=Cast<UNiagaraScriptSource>(Data->SpawnScriptProps.Script->GetSource(Instance.Version)))
            {
                if(auto* Output=SpawnSource->NodeGraph->FindEquivalentOutputNode(ENiagaraScriptUsage::ParticleSpawnScript,FGuid()))
                    for(const TCHAR* Module:{TEXT("/Niagara/Modules/Spawn/Location/V2/ShapeLocation.ShapeLocation"),TEXT("/Niagara/Modules/Spawn/Velocity/AddVelocity.AddVelocity")})
                        if(auto* Script=LoadObject<UNiagaraScript>(nullptr,Module))FNiagaraStackGraphUtilities::AddScriptModuleToStack(Script,*Output);
            }
            ++Index;
        }
        System->RequestCompile(true);System->WaitForCompilationComplete();Index=0;
        for(auto& Handle:System->GetEmitterHandles())
        {
            auto Instance=Handle.GetInstance();auto* Data=Instance.GetEmitterData();if(!Data)continue;
            const bool Crown=CrownAsset;
            const float Lifetime=Burst?1.15f:Crown?4.f:3.f;
            const int32 Counts[]={24,64,96};const int32 Count=Burst?24+Rarity*16:Crown?Counts[Rarity]/4:Index==0?Counts[Rarity]/2:Rarity?Counts[Rarity]/4:12;
            const FLinearColor Color=Rarity==2?FLinearColor(1,.12f,.38f,1):Rarity==1?FLinearColor(1,.68f,.14f,1):FLinearColor(.55f,.22f,1,1);
            TArray<UNiagaraScript*> Scripts;Data->GetScripts(Scripts);Scripts.AddUnique(Data->EmitterUpdateScriptProps.Script);Scripts.AddUnique(Data->EmitterSpawnScriptProps.Script);
            for(auto* Script:Scripts)
            {
                if(!Script)continue;
                Report+=FString::Printf(TEXT("%s %s\n"),Name,*Script->GetName());
                const auto Variables=Script->RapidIterationParameters.ReadParameterVariables();
                for(const auto& V:Variables)
                {
                    const FString Key=V.GetName().ToString();
                    auto Set=[&](const auto& Value){Script->RapidIterationParameters.SetParameterData(reinterpret_cast<const uint8*>(&Value),V);};
                    if(V.GetType()==FNiagaraTypeDefinition::GetFloatDef())
                    {
                        if(Key.Contains(TEXT("InitializeParticle.Lifetime")))Set(Lifetime);
                        if(Key.EndsWith(TEXT("SpawnRate.SpawnRate")))Set(Count/Lifetime);
                        if(Key.EndsWith(TEXT("SpawnBurst_Instantaneous.Spawn Count")))Set(float(Count));
                        if(Key.Contains(TEXT("InitializeParticle.Uniform Sprite Size")))Set(Crown?6.f:7.f+Rarity*1.5f);
                        if(Key.EndsWith(TEXT("ShapeLocation.Sphere Radius")))Set(Crown?42.f:Index==0?58.f:84.f);
                        if(Key.EndsWith(TEXT("ShapeLocation.Sphere Surface Distribution")))Set(1.f);
                        if(Key.EndsWith(TEXT("RandomRangeFloat.Minimum")))Set(Burst?80.f:Crown?0.f:18.f);
                        if(Key.EndsWith(TEXT("RandomRangeFloat.Maximum")))Set(Burst?110.f:Crown?0.f:24.f);
                        if(Key.EndsWith(TEXT("AddVelocity.Cone Angle")))Set(Burst?85.f:0.f);
                        if(Key.EndsWith(TEXT("Drag.Drag")))Set(.1f);
                        if(Key.EndsWith(TEXT("RotateAroundPoint.Rotation Rate")))Set(Index==1?-.07f:.09f);
                    }
                    if(V.GetType()==FNiagaraTypeDefinition::GetIntDef() && Key.Contains(TEXT("SpawnBurst")))
                    {if(Key.EndsWith(TEXT("Spawn Count")))Set(Count);if(Key.EndsWith(TEXT("Loop Count Limit")))Set(1);}
                    if(V.GetType()==FNiagaraTypeDefinition::GetColorDef() && Key.EndsWith(TEXT("InitializeParticle.Color")))Set(Color);
                    if(V.GetType()==FNiagaraTypeDefinition::GetVec3Def())
                    {
                        if(Key.EndsWith(TEXT("GravityForce.Gravity")))Set(FVector3f::ZeroVector);
                        if(Key.EndsWith(TEXT("ShapeLocation.Non Uniform Scale")))Set(FVector3f(1,.7f,Crown?.08f:Index==0?.45f:.7f));
                        if(Key.EndsWith(TEXT("InitializeParticle.Position Offset")))Set(FVector3f::ZeroVector);
                        if(Key.EndsWith(TEXT("RotateAroundPoint.Rotation Axis")))Set(FVector3f(0,0,1));
                        if(Burst && Key.EndsWith(TEXT("AddVelocity.Velocity")))Set(FVector3f(0,0,80));
                    }
                    Report+=V.GetName().ToString()+TEXT(" : ")+V.GetType().GetName();
                    const auto* Bytes=Script->RapidIterationParameters.GetParameterData(V);
                    if(Bytes && V.GetType()==FNiagaraTypeDefinition::GetFloatDef())Report+=FString::Printf(TEXT(" = %.3f"),*reinterpret_cast<const float*>(Bytes));
                    Report+=TEXT("\n");
                }
                if(auto* ScriptSource=Cast<UNiagaraScriptSource>(Script->GetSource(Instance.Version)))
                    for(auto Node:ScriptSource->NodeGraph->Nodes)if(auto* F=Cast<UNiagaraNodeFunctionCall>(Node))
                        Report+=TEXT("MODULE ")+F->GetFunctionName()+TEXT(" ")+(F->FunctionScript?F->FunctionScript->GetPathName():TEXT("none"))+TEXT("\n");
            }
            ++Index;
        }
        System->RequestCompile(true);System->WaitForCompilationComplete();
        if(!System->IsValid())return FString(TEXT("ERROR: invalid Niagara system "))+Name+TEXT("\n")+Report;
        TArray<UNiagaraScript*> Compiled={System->GetSystemSpawnScript(),System->GetSystemUpdateScript()};
        for(auto& H:System->GetEmitterHandles())H.GetEmitterData()->GetScripts(Compiled);
        for(auto* Script:Compiled)if(Script && Script->GetVMExecutableData().LastCompileStatus==ENiagaraScriptCompileStatus::NCS_Error)
            return FString(TEXT("ERROR: "))+Name+TEXT(" ")+Script->GetVMExecutableData().ErrorMsg;
        FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;Args.SaveFlags=SAVE_NoError;
        UPackage::SavePackage(System->GetOutermost(),System,*FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension()),Args);
    }
    return Report;
}
