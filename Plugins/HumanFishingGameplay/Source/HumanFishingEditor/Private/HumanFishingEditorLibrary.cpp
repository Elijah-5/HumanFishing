#include "HumanFishingEditorLibrary.h"
#include "Engine/Blueprint.h"
#include "Engine/World.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Modules/ModuleManager.h"
#include "HumanFishingPlayerUI.h"
#include "HumanFishingAudio.h"
#include "HumanFishingBeachCrowd.h"
#include "K2Node_CallFunction.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Self.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Components/SkeletalMeshComponent.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "Editor.h"
#include "EditorBuildUtils.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, HumanFishingEditor)

bool UHumanFishingEditorLibrary::ConnectWorldPositionOffset(UMaterial* Material,UMaterialExpression* Expression)
{
    if(!Material || !Expression)return false;
    auto* Input=Material->GetExpressionInputForProperty(MP_WorldPositionOffset);
    if(!Input)return false;
    Input->Connect(0,Expression);return true;
}

FString UHumanFishingEditorLibrary::AuditBeachSpawnPicker(const AHumanFishingBeachCrowd* Crowd,int32 Samples)
{
    // Editor snapshots have no live actors in the director, no game instance
    // progress and no simulation tick. Call the real picker, without spawning
    // people, changing save data, or adding any per-character preference.
    if(!Crowd || !Crowd->Catalog || !Crowd->GetWorld() || Crowd->GetWorld()->IsGameWorld() || !Crowd->Visitors.IsEmpty())return TEXT("{}");
    Samples=FMath::Clamp(Samples,1,1000000);
    TMap<FName,int32> Counts;
    for(int32 N=0;N<Samples;++N)++Counts.FindOrAdd(Crowd->ChooseType());
    auto Root=MakeShared<FJsonObject>();Root->SetNumberField(TEXT("samples"),Samples);
    Root->SetStringField(TEXT("region"),Crowd->SpawnRegion.ToString());
    Root->SetStringField(TEXT("context"),TEXT("editor snapshot; zero captures; no visitors present"));
    auto Types=MakeShared<FJsonObject>();
    for(const auto& Pair:Crowd->Catalog->Types)
    {
        const auto& P=Pair.Value;auto T=MakeShared<FJsonObject>();
        T->SetNumberField(TEXT("count"),Counts.FindRef(Pair.Key));
        T->SetNumberField(TEXT("fraction"),double(Counts.FindRef(Pair.Key))/Samples);
        T->SetNumberField(TEXT("rarity"),int32(P.Rarity));
        T->SetBoolField(TEXT("eligible_new"),AHumanFishingBeachCrowd::IsTypeEligible(P,Crowd->SpawnRegion,0,Crowd->bIgnoreCatchRequirements,Crowd->bAllowUniqueVisitorRecapture,false,false));
        T->SetBoolField(TEXT("eligible_after_capture"),AHumanFishingBeachCrowd::IsTypeEligible(P,Crowd->SpawnRegion,0,Crowd->bIgnoreCatchRequirements,Crowd->bAllowUniqueVisitorRecapture,true,false));
        T->SetBoolField(TEXT("eligible_while_present"),AHumanFishingBeachCrowd::IsTypeEligible(P,Crowd->SpawnRegion,0,Crowd->bIgnoreCatchRequirements,Crowd->bAllowUniqueVisitorRecapture,false,true));
        Types->SetObjectField(Pair.Key.ToString(),T);
    }
    Root->SetObjectField(TEXT("types"),Types);
    FString Text;auto Writer=TJsonWriterFactory<>::Create(&Text);FJsonSerializer::Serialize(Root,Writer);return Text;
}

FString UHumanFishingEditorLibrary::AuditFirstDoctorBoost(const AHumanFishingBeachCrowd* Crowd,int32 Samples)
{
    if(!Crowd || !Crowd->Catalog || !Crowd->GetWorld() || Crowd->GetWorld()->IsGameWorld() || !Crowd->Visitors.IsEmpty())return TEXT("{}");
    Samples=FMath::Clamp(Samples,1,1000000);const FName Doctor(TEXT("Elijah"));
    TSet<FName> Ready;FName Missing;
    for(const auto& Pair:Crowd->Catalog->Types)if(Pair.Key!=Doctor){Ready.Add(Pair.Key);Missing=Pair.Key;}
    auto Root=MakeShared<FJsonObject>();Root->SetStringField(TEXT("region"),Crowd->SpawnRegion.ToString());
    Root->SetNumberField(TEXT("samples_per_case"),Samples);Root->SetNumberField(TEXT("catalog_types"),Crowd->Catalog->Types.Num());
    auto Cases=MakeShared<FJsonObject>();
    for(int32 Case=0;Case<3;++Case)
    {
        TSet<FName> Caught=Ready;if(Case==0)Caught.Remove(Missing);if(Case==2)Caught.Add(Doctor);
        TMap<FName,int32> Counts;
        for(int32 N=0;N<Samples;++N)++Counts.FindOrAdd(Crowd->ChooseTypeForProgress(Caught,FMath::Max(6,Caught.Num())));
        auto Result=MakeShared<FJsonObject>();auto Fractions=MakeShared<FJsonObject>();
        for(const auto& Pair:Crowd->Catalog->Types)Fractions->SetNumberField(Pair.Key.ToString(),double(Counts.FindRef(Pair.Key))/Samples);
        Result->SetBoolField(TEXT("boost_condition"),AHumanFishingBeachCrowd::IsFirstDoctorBoostActive(Crowd->Catalog->Types,Caught,Crowd->SpawnRegion));
        Result->SetNumberField(TEXT("caught_type_count"),Caught.Num());Result->SetObjectField(TEXT("fractions"),Fractions);
        Cases->SetObjectField(Case==0?TEXT("missing_other"):Case==1?TEXT("ready"):TEXT("already_caught"),Result);
    }
    Root->SetObjectField(TEXT("cases"),Cases);FString Text;auto Writer=TJsonWriterFactory<>::Create(&Text);FJsonSerializer::Serialize(Root,Writer);return Text;
}

FString UHumanFishingEditorLibrary::DescribeBlueprintSnapshot(const FString& ContentDirectory,const FString& RelativePackage,const FString& Label)
{
    const FString Mount=TEXT("/HFMerge")+Label+TEXT("/");
    FString Directory=FPaths::ConvertRelativePathToFull(ContentDirectory);if(!Directory.EndsWith(TEXT("/")))Directory+=TEXT("/");
    FPackageName::RegisterMountPoint(Mount,Directory);
    return DescribeBlueprint(LoadObject<UBlueprint>(nullptr,*(Mount+RelativePackage)));
}

bool UHumanFishingEditorLibrary::RebuildBeachNavigation()
{
    return GEditor && FEditorBuildUtils::EditorBuild(GEditor->GetEditorWorldContext().World(),FBuildOptions::BuildAIPaths,false);
}

bool UHumanFishingEditorLibrary::RebindVisitorReferencePose(USkeletalMesh* Mesh,USkeletalMesh* Reference)
{
    if(!Mesh || !Reference || Mesh==Reference)return false;
    const auto& Target=Reference->GetRefSkeleton();const auto& Existing=Mesh->GetRefSkeleton();
    if(Target.GetRawBoneNum()!=Existing.GetRawBoneNum())return false;
    for(int32 I=0;I<Target.GetRawBoneNum();++I)
        if(Target.GetBoneName(I)!=Existing.GetBoneName(I) || Target.GetParentIndex(I)!=Existing.GetParentIndex(I))return false;
    // Reuse the animation's joint axes, while retaining the mesh-specific
    // joint positions. Cloning positions too makes a wide sculpted stance
    // rotate around the old, narrow template's knees and feet.
    TArray<FTransform> SourceWorld,AxesWorld,DesiredWorld;
    for(int32 I=0;I<Target.GetRawBoneNum();++I)
    {
        const int32 Parent=Target.GetParentIndex(I);
        SourceWorld.Add(Parent==INDEX_NONE?Existing.GetRefBonePose()[I]:Existing.GetRefBonePose()[I]*SourceWorld[Parent]);
        AxesWorld.Add(Parent==INDEX_NONE?Target.GetRefBonePose()[I]:Target.GetRefBonePose()[I]*AxesWorld[Parent]);
        FTransform Desired=AxesWorld[I];Desired.SetLocation(SourceWorld[I].GetLocation());DesiredWorld.Add(Desired);
    }
    FReferenceSkeleton Rebound=Target;
    {
        FReferenceSkeletonModifier Modifier(Rebound,Mesh->GetSkeleton());
        for(int32 I=0;I<Target.GetRawBoneNum();++I)
        {
            const int32 Parent=Target.GetParentIndex(I);
            Modifier.UpdateRefPoseTransform(I,Parent==INDEX_NONE?DesiredWorld[I]:DesiredWorld[I].GetRelativeTransform(DesiredWorld[Parent]));
        }
    }
    Mesh->Modify();Mesh->SetRefSkeleton(Rebound);Mesh->SetRetargetBasePose(Rebound.GetRefBonePose());
    if(auto* Skeleton=Mesh->GetSkeleton())
    {
        Skeleton->Modify();
        for(const FName Name:{FName(TEXT("LowerLeg_L")),FName(TEXT("Foot_L")),FName(TEXT("LowerLeg_R")),FName(TEXT("Foot_R"))})
        {
            const int32 Index=Skeleton->GetReferenceSkeleton().FindBoneIndex(Name);
            if(Index!=INDEX_NONE)Skeleton->SetBoneTranslationRetargetingMode(Index,EBoneTranslationRetargetingMode::AnimationRelative,false);
        }
        Skeleton->MarkPackageDirty();
    }
    Mesh->GetRefBasesInvMatrix().Reset();Mesh->CalculateInvRefMatrices();
    Mesh->InvalidateDeriveDataCacheGUID();Mesh->PostEditChange();Mesh->MarkPackageDirty();
    return true;
}

FString UHumanFishingEditorLibrary::DescribeVisitorSkeleton(USkeletalMesh* Mesh)
{
    FString Result;
    if(Mesh){const auto& R=Mesh->GetRefSkeleton();for(int32 I=0;I<R.GetNum();++I)
        Result+=FString::Printf(TEXT("%d %s %d %s\n"),I,*R.GetBoneName(I).ToString(),R.GetParentIndex(I),*R.GetRefBonePose()[I].ToString());}
    return Result;
}

FString UHumanFishingEditorLibrary::DescribeVisitorPose(USkeletalMesh* Mesh,UAnimSequence* Animation,float Time)
{
    if(!Mesh || !GEditor)return TEXT("invalid");
    auto* Component=NewObject<USkeletalMeshComponent>(GetTransientPackage());
    Component->SetSkeletalMesh(Mesh);
    Component->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Component->RegisterComponentWithWorld(GEditor->GetEditorWorldContext().World());
    Component->SetAnimation(Animation);Component->SetPosition(Time,false);
    Component->TickAnimation(0.f,false);Component->RefreshBoneTransforms();
    const auto& Pose=Component->GetComponentSpaceTransforms();
    FString Result=Mesh->GetPathName()+TEXT("\n");
    for(int32 I=0;I<Pose.Num();++I)
        Result+=FString::Printf(TEXT("%s %s\n"),*Mesh->GetRefSkeleton().GetBoneName(I).ToString(),*Pose[I].ToString());
    if(auto* Model=Mesh->GetImportedModel();Model && Model->LODModels.Num())
    {
        FBox Rest(ForceInit),Animated(ForceInit);
        for(const auto& Section:Model->LODModels[0].Sections)for(const auto& V:Section.SoftVertices)
        {
            Rest+=FVector(V.Position);FVector P(0);
            for(int32 N=0;N<MAX_TOTAL_INFLUENCES;++N)if(V.InfluenceWeights[N])
            {
                const int32 B=Section.BoneMap[V.InfluenceBones[N]];
                const FMatrix M=FMatrix(Mesh->GetRefBasesInvMatrix()[B])*Pose[B].ToMatrixWithScale();
                P+=M.TransformPosition(FVector(V.Position))*(float(V.InfluenceWeights[N])/65535.f);
            }
            Animated+=P;
        }
        Result+=TEXT("Rest ")+Rest.ToString()+TEXT("\nAnimated ")+Animated.ToString()+TEXT("\n");
        TArray<TPair<float,FString>> StretchedEdges;
        const auto& LOD=Model->LODModels[0];
        for(const auto& Section:LOD.Sections)
        {
            TArray<FVector> Skinned;
            for(const auto& V:Section.SoftVertices)
            {
                FVector P(0);
                for(int32 N=0;N<MAX_TOTAL_INFLUENCES;++N)if(V.InfluenceWeights[N])
                {
                    const int32 B=Section.BoneMap[V.InfluenceBones[N]];
                    P+=(FMatrix(Mesh->GetRefBasesInvMatrix()[B])*Pose[B].ToMatrixWithScale()).TransformPosition(FVector(V.Position))*(float(V.InfluenceWeights[N])/65535.f);
                }
                Skinned.Add(P);
            }
            for(int32 T=0;T<Section.NumTriangles;++T)for(int32 E=0;E<3;++E)
            {
                const int32 A=LOD.IndexBuffer[Section.BaseIndex+T*3+E]-Section.BaseVertexIndex;
                const int32 B=LOD.IndexBuffer[Section.BaseIndex+T*3+(E+1)%3]-Section.BaseVertexIndex;
                if(!Skinned.IsValidIndex(A)||!Skinned.IsValidIndex(B))continue;
                const float Before=FVector::Distance(FVector(Section.SoftVertices[A].Position),FVector(Section.SoftVertices[B].Position));
                const float After=FVector::Distance(Skinned[A],Skinned[B]);
                if(Before<.1f || After<Before*2.f || After<8.f)continue;
                FString Info=FString::Printf(TEXT("Stretch %.2f %.2f->%.2f "),After/Before,Before,After);
                for(int32 I:{A,B})
                {
                    const auto& V=Section.SoftVertices[I];Info+=FVector(V.Position).ToString()+TEXT("[");
                    for(int32 N=0;N<MAX_TOTAL_INFLUENCES;++N)if(V.InfluenceWeights[N])
                        Info+=FString::Printf(TEXT("%s=%.3f "),*Mesh->GetRefSkeleton().GetBoneName(Section.BoneMap[V.InfluenceBones[N]]).ToString(),float(V.InfluenceWeights[N])/65535.f);
                    Info+=TEXT("] ");
                }
                StretchedEdges.Emplace(After/Before,Info);
            }
        }
        StretchedEdges.Sort([](const auto& A,const auto& B){return A.Key>B.Key;});
        for(int32 I=0;I<FMath::Min(12,StretchedEdges.Num());++I)Result+=StretchedEdges[I].Value+TEXT("\n");
        for(const FVector3f Point:{FVector3f(-30,8,50),FVector3f(-30,4,15),FVector3f(-10,8,5),FVector3f(-10,-5,3),FVector3f(27,4,5)})
        {
            float Best=MAX_flt;FString Found;
            for(const auto& Section:Model->LODModels[0].Sections)for(const auto& V:Section.SoftVertices)
                if(const float Distance=(V.Position-Point).SizeSquared();Distance<Best)
                {
                    Best=Distance;Found=FVector(V.Position).ToString()+TEXT(" weights ");
                    for(int32 N=0;N<MAX_TOTAL_INFLUENCES;++N)if(V.InfluenceWeights[N])
                        Found+=FString::Printf(TEXT("%s=%.3f "),*Mesh->GetRefSkeleton().GetBoneName(Section.BoneMap[V.InfluenceBones[N]]).ToString(),float(V.InfluenceWeights[N])/65535.f);
                }
            Result+=TEXT("Probe ")+Found+TEXT("\n");
        }

    }
    Component->DestroyComponent();return Result;
}

bool UHumanFishingEditorLibrary::HideLegacyHUD(UBlueprint* Blueprint)
{
    auto* Widget=Cast<UWidgetBlueprint>(Blueprint);
    if(!Widget || !Widget->WidgetTree || !Widget->WidgetTree->RootWidget)return false;
    Widget->WidgetTree->RootWidget->SetVisibility(ESlateVisibility::Collapsed);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);return true;
}

int32 UHumanFishingEditorLibrary::ReplaceTemplateMesh(UBlueprint* Blueprint, USkeletalMesh* Mesh)
{
    if (!Blueprint || !Mesh || !Blueprint->SimpleConstructionScript) return 0;
    int32 Count=0;
    for (auto* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
        if (auto* Component=Cast<USkeletalMeshComponent>(Node->ComponentTemplate))
            if (auto* Existing=Component->GetSkeletalMeshAsset())
                if (Existing->GetPathName().StartsWith(TEXT("/Game/Characters/Mannequins/")))
                { Component->Modify(); Component->SetSkeletalMesh(Mesh); ++Count; }
    if (Count) { FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint); FKismetEditorUtilities::CompileBlueprint(Blueprint); }
    return Count;
}

FString UHumanFishingEditorLibrary::DescribeBlueprint(UBlueprint* Blueprint)
{
    TArray<TSharedPtr<FJsonValue>> GraphValues;
    if (!Blueprint) return TEXT("[]");
    TArray<UEdGraph*> Graphs;
    Blueprint->GetAllGraphs(Graphs);
    for (auto* Graph : Graphs)
    {
        auto G=MakeShared<FJsonObject>(); G->SetStringField(TEXT("graph"),Graph->GetName());
        TArray<TSharedPtr<FJsonValue>> Nodes;
        for (const auto& NodeRef : Graph->Nodes)
        {
            auto* Node = NodeRef.Get();
            auto N=MakeShared<FJsonObject>(); N->SetStringField(TEXT("id"),Node->NodeGuid.ToString());
            N->SetStringField(TEXT("name"),Node->GetName());
            N->SetStringField(TEXT("class"),Node->GetClass()->GetName());
            N->SetStringField(TEXT("title"),Node->GetNodeTitle(ENodeTitleType::ListView).ToString());
            TArray<TSharedPtr<FJsonValue>> Pins;
            for(auto* Pin : Node->Pins)
            {
                auto P=MakeShared<FJsonObject>(); P->SetStringField(TEXT("name"),Pin->PinName.ToString());
                P->SetStringField(TEXT("direction"),Pin->Direction==EGPD_Input ? TEXT("in"):TEXT("out"));
                P->SetStringField(TEXT("type"),Pin->PinType.PinCategory.ToString());
                P->SetStringField(TEXT("default"),Pin->DefaultValue);
                TArray<TSharedPtr<FJsonValue>> Links;
                for(auto* Link : Pin->LinkedTo) Links.Add(MakeShared<FJsonValueString>(Link->GetOwningNode()->GetName()+TEXT(".")+Link->PinName.ToString()));
                P->SetArrayField(TEXT("links"),Links); Pins.Add(MakeShared<FJsonValueObject>(P));
            }
            N->SetArrayField(TEXT("pins"),Pins); Nodes.Add(MakeShared<FJsonValueObject>(N));
        }
        G->SetArrayField(TEXT("nodes"),Nodes); GraphValues.Add(MakeShared<FJsonValueObject>(G));
    }
    FString Result; auto Writer=TJsonWriterFactory<>::Create(&Result); FJsonSerializer::Serialize(GraphValues, Writer); return Result;
}


namespace
{
UEdGraphNode* NamedNode(UEdGraph* Graph,const TCHAR* Name)
{
    for(const auto& Node : Graph->Nodes) if(Node->GetName()==Name) return Node.Get();
    return nullptr;
}
UEdGraph* NamedGraph(UBlueprint* BP,const TCHAR* Name)
{
    for(auto& Graph : BP->FunctionGraphs) if(Graph->GetName()==Name) return Graph.Get();
    for(auto& Graph : BP->UbergraphPages) if(Graph->GetName()==Name) return Graph.Get();
    return nullptr;
}
void Wire(UEdGraphPin* A,UEdGraphPin* B)
{
    check(A && B);check(GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(A,B));
}
UK2Node_CallFunction* NativeCall(UEdGraph* G,const FName Function,int32 X,int32 Y)
{
    auto* N=NewObject<UK2Node_CallFunction>(G);
    G->AddNode(N,false,false);N->CreateNewGuid();N->FunctionReference.SetExternalMember(Function,UHumanFishingBlueprintLibrary::StaticClass());
    N->AllocateDefaultPins();N->NodePosX=X;N->NodePosY=Y;N->NodeComment=TEXT("HF v2 bait transaction");
    if(auto* Context=N->FindPin(TEXT("WorldContextObject")))
    {
        auto* Self=NewObject<UK2Node_Self>(G);G->AddNode(Self,false,false);Self->CreateNewGuid();Self->AllocateDefaultPins();
        Self->NodePosX=X-150;Self->NodePosY=Y+150;Wire(Self->FindPin(UEdGraphSchema_K2::PN_Self),Context);
    }
    return N;
}
void After(UEdGraphPin* Output,UK2Node_CallFunction* Call)
{
    const auto Previous=Output->LinkedTo;Output->BreakAllPinLinks();
    Wire(Output,Call->FindPin(UEdGraphSchema_K2::PN_Execute));
    for(auto* Pin:Previous)Wire(Call->FindPin(UEdGraphSchema_K2::PN_Then),Pin);
}
void Before(UEdGraphNode* Target,UK2Node_CallFunction* Call)
{
    auto* Input=Target->FindPin(UEdGraphSchema_K2::PN_Execute);const auto Previous=Input->LinkedTo;Input->BreakAllPinLinks();
    for(auto* Pin:Previous)Wire(Pin,Call->FindPin(UEdGraphSchema_K2::PN_Execute));
    Wire(Call->FindPin(UEdGraphSchema_K2::PN_Then),Input);
}
void Guard(UEdGraphPin* Output,UK2Node_CallFunction* Predicate,bool bImpure)
{
    const auto Previous=Output->LinkedTo;Output->BreakAllPinLinks();
    auto* Branch=NewObject<UK2Node_IfThenElse>(Output->GetOwningNode()->GetGraph());
    Branch->GetGraph()->AddNode(Branch,false,false);Branch->CreateNewGuid();Branch->AllocateDefaultPins();
    Branch->NodePosX=Predicate->NodePosX+260;Branch->NodePosY=Predicate->NodePosY;
    if(bImpure){ Wire(Output,Predicate->FindPin(UEdGraphSchema_K2::PN_Execute));Wire(Predicate->FindPin(UEdGraphSchema_K2::PN_Then),Branch->GetExecPin()); }
    else Wire(Output,Branch->GetExecPin());
    Wire(Predicate->GetReturnValuePin(),Branch->GetConditionPin());
    for(auto* Pin:Previous)Wire(Branch->GetThenPin(),Pin);
}
}

bool UHumanFishingEditorLibrary::ExtendFishingCastRange(UBlueprint* Blueprint)
{
    if(!Blueprint)return false;
    auto* Graph=NamedGraph(Blueprint,TEXT("UpdateAim"));if(!Graph)return false;
    auto* Minimum=NamedNode(Graph,TEXT("K2Node_CallFunction_1011"));
    auto* Surface=NamedNode(Graph,TEXT("K2Node_CallFunction_1014"));
    if(!Minimum || !Surface)return false;
    auto* A=Minimum->FindPin(TEXT("A"));auto* B=Surface->FindPin(TEXT("B"));
    if(!A || !B || A->LinkedTo.Num() || B->LinkedTo.Num())return false;
    Blueprint->Modify();
    GetDefault<UEdGraphSchema_K2>()->TrySetDefaultValue(*A,TEXT("1800"));
    GetDefault<UEdGraphSchema_K2>()->TrySetDefaultValue(*B,TEXT("1800"));
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);return true;
}

bool UHumanFishingEditorLibrary::PatchFishingBlueprint(UBlueprint* Blueprint)
{
    if(!Blueprint) return false;
    auto* Cast=NamedGraph(Blueprint,TEXT("CastBait"));auto* Hook=NamedGraph(Blueprint,TEXT("HookHuman"));
    auto* Reset=NamedGraph(Blueprint,TEXT("ResetFishing"));auto* Aim=NamedGraph(Blueprint,TEXT("BeginFishingAim"));
    auto* Events=NamedGraph(Blueprint,TEXT("EventGraph"));
    if(!Cast || !Hook || !Reset || !Aim || !Events) return false;
    for(const auto& N:Cast->Nodes) if(N->NodeComment==TEXT("HF v2 bait transaction")) return true;
    // Assert the known anchors before touching any connections. An upstream graph
    // redesign must be inspected rather than silently patched at the wrong place.
    if(!NamedNode(Cast,TEXT("K2Node_IfThenElse_1034")) || !NamedNode(Hook,TEXT("K2Node_CallFunction_1066")) ||
       !NamedNode(Events,TEXT("K2Node_Event_1184"))) return false;
    Blueprint->Modify();
    Guard(NamedNode(Cast,TEXT("K2Node_IfThenElse_1034"))->FindPin(UEdGraphSchema_K2::PN_Then),
        NativeCall(Cast,TEXT("ReserveFishingBait"),-600,-400),true);
    After(NamedNode(Hook,TEXT("K2Node_CallFunction_1066"))->FindPin(UEdGraphSchema_K2::PN_Then),
        NativeCall(Hook,TEXT("HookFishingBait"),-600,-400));
    auto* Finish=NativeCall(Reset,TEXT("FinishFishingBait"),-600,-400);
    Finish->FindPin(TEXT("bRetrieveBeforeHook"))->DefaultValue=TEXT("false");
    After(NamedNode(Reset,TEXT("K2Node_FunctionEntry_0"))->FindPin(UEdGraphSchema_K2::PN_Then),Finish);
    for(const TCHAR* Name : {TEXT("K2Node_CallFunction_1064"),TEXT("K2Node_CallFunction_1104"),TEXT("K2Node_CallFunction_1108")})
    {
        auto* Retrieve=NativeCall(Events,TEXT("FinishFishingBait"),-600,-600);
        Retrieve->FindPin(TEXT("bRetrieveBeforeHook"))->DefaultValue=TEXT("true");
        Before(NamedNode(Events,Name),Retrieve);
    }
    After(NamedNode(Events,TEXT("K2Node_Event_1184"))->FindPin(UEdGraphSchema_K2::PN_Then),
        NativeCall(Events,TEXT("PrepareFishingPause"),-600,-800));
    Guard(NamedNode(Aim,TEXT("K2Node_FunctionEntry_0"))->FindPin(UEdGraphSchema_K2::PN_Then),
        NativeCall(Aim,TEXT("CanUseFishingInput"),-600,-400),false);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FCompilerResultsLog Results;
    FKismetEditorUtilities::CompileBlueprint(Blueprint,EBlueprintCompileOptions::None,&Results);
    return Results.NumErrors==0;
}

bool UHumanFishingEditorLibrary::PatchFishingAudio(UBlueprint* Blueprint)
{
    auto* Graph=Blueprint?NamedGraph(Blueprint,TEXT("EventGraph")):nullptr;
    if(!Graph)return false;
    bool bPatched=false;
    for(const auto& N:Graph->Nodes)if(N->NodeComment==TEXT("HF audio state observer"))bPatched=true;
    UEdGraphNode* Tick=nullptr;
    for(const auto& N:Graph->Nodes)if(N->GetNodeTitle(ENodeTitleType::ListView).ToString()==TEXT("Event Tick")){Tick=N.Get();break;}
    if(!Tick || !Tick->FindPin(UEdGraphSchema_K2::PN_Then))return false;
    Blueprint->Modify();
    if(!bPatched)
    {
    auto* Call=NewObject<UK2Node_CallFunction>(Graph);Graph->AddNode(Call,false,false);Call->CreateNewGuid();
    Call->FunctionReference.SetExternalMember(TEXT("UpdateFishingAudio"),UHumanFishingAudioLibrary::StaticClass());
    Call->AllocateDefaultPins();Call->NodePosX=Tick->NodePosX+240;Call->NodePosY=Tick->NodePosY-180;
    Call->NodeComment=TEXT("HF audio state observer");
    auto* Self=NewObject<UK2Node_Self>(Graph);Graph->AddNode(Self,false,false);Self->CreateNewGuid();Self->AllocateDefaultPins();
    Wire(Self->FindPin(UEdGraphSchema_K2::PN_Self),Call->FindPin(TEXT("WorldContextObject")));
    After(Tick->FindPin(UEdGraphSchema_K2::PN_Then),Call);
    }
    auto* Durability=NamedGraph(Blueprint,TEXT("UpdateDurability"));
    if(!Durability)return false;
    bool bDurabilityPatched=false;
    for(const auto& N:Durability->Nodes)if(N->NodeComment==TEXT("HF audio durability observer"))bDurabilityPatched=true;
    if(!bDurabilityPatched)
    {
        UEdGraphNode* Setter=nullptr;
        for(const auto& N:Durability->Nodes)if(N->GetNodeTitle(ENodeTitleType::ListView).ToString()==TEXT("Set LineDurability")){Setter=N.Get();break;}
        if(!Setter)return false;
        auto* Call=NewObject<UK2Node_CallFunction>(Durability);Durability->AddNode(Call,false,false);Call->CreateNewGuid();
        Call->FunctionReference.SetExternalMember(TEXT("UpdateFishingAudio"),UHumanFishingAudioLibrary::StaticClass());Call->AllocateDefaultPins();
        Call->NodePosX=Setter->NodePosX+240;Call->NodePosY=Setter->NodePosY-180;Call->NodeComment=TEXT("HF audio durability observer");
        auto* Self=NewObject<UK2Node_Self>(Durability);Durability->AddNode(Self,false,false);Self->CreateNewGuid();Self->AllocateDefaultPins();
        Wire(Self->FindPin(UEdGraphSchema_K2::PN_Self),Call->FindPin(TEXT("WorldContextObject")));
        After(Setter->FindPin(UEdGraphSchema_K2::PN_Then),Call);
    }
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
    return Blueprint->Status!=BS_Error;
}

bool UHumanFishingEditorLibrary::PatchFishingScroll(UBlueprint* Blueprint)
{
    auto* Events=Blueprint?NamedGraph(Blueprint,TEXT("EventGraph")):nullptr;if(!Events)return false;
    Blueprint->Modify();
    for(const auto& N:Events->Nodes)
    {
        const FString Title=N->GetNodeTitle(ENodeTitleType::ListView).ToString();
        if(Title==TEXT("Retriggerable Delay") || Title==TEXT("Mouse Wheel Down") || Title==TEXT("Mouse Wheel Up"))
            for(auto* Pin:N->Pins)if(Pin->Direction==EGPD_Output && Pin->PinType.PinCategory==UEdGraphSchema_K2::PC_Exec)Pin->BreakAllPinLinks();
    }
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
    return Blueprint->Status!=BS_Error;
}
