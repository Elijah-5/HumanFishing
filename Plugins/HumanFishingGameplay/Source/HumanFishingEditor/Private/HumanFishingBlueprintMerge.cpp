#include "HumanFishingEditorLibrary.h"
#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_EditablePinBase.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Variable.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/CompilerResultsLog.h"

namespace
{
using FNodes=TMap<FGuid,UEdGraphNode*>;
FNodes Index(UEdGraph* Graph)
{
    FNodes Result;for(auto& Node:Graph->Nodes)Result.Add(Node->NodeGuid,Node);return Result;
}
FString PinKey(const UEdGraphPin* Pin)
{
    return Pin->GetOwningNode()->NodeGuid.ToString()+TEXT("/")+Pin->PinName.ToString()+FString::FromInt(Pin->Direction);
}
struct FEdge { const UEdGraphPin* A;const UEdGraphPin* B; };
TMap<FString,FEdge> Edges(UEdGraph* Graph)
{
    TMap<FString,FEdge> Result;
    for(auto& Node:Graph->Nodes)for(auto* Pin:Node->Pins)if(Pin->Direction==EGPD_Output)
        for(auto* Other:Pin->LinkedTo)Result.Add(PinKey(Pin)+TEXT("->")+PinKey(Other),{Pin,Other});
    return Result;
}
UEdGraphPin* Resolve(const FNodes& Nodes,const UEdGraphPin* Source)
{
    auto* const* Node=Nodes.Find(Source->GetOwningNode()->NodeGuid);
    return Node?(*Node)->FindPin(Source->PinName,Source->Direction):nullptr;
}
}

// Apply only incoming graph changes relative to the common ancestor. Node GUIDs
// avoid collisions between independently added nodes with the same object name.
FString UHumanFishingEditorLibrary::MergeFishingBlueprintDelta(UBlueprint* Target,UBlueprint* Base,UBlueprint* Incoming)
{
    if(!Target || !Base || !Incoming || Target==Incoming)return TEXT("ERROR: invalid Blueprint inputs");
    TArray<UEdGraph*> LocalGraphs,BaseGraphs,RemoteGraphs;
    Target->GetAllGraphs(LocalGraphs);Base->GetAllGraphs(BaseGraphs);Incoming->GetAllGraphs(RemoteGraphs);
    int32 Added=0,Removed=0,Connected=0,Disconnected=0;
    Target->Modify();
    for(auto* Remote:RemoteGraphs)
    {
        auto FindGraph=[](const TArray<UEdGraph*>& Graphs,FName Name)->UEdGraph*
        { for(auto* Graph:Graphs)if(Graph->GetFName()==Name)return Graph;return nullptr; };
        auto* Ancestor=FindGraph(BaseGraphs,Remote->GetFName());auto* Local=FindGraph(LocalGraphs,Remote->GetFName());
        if(!Ancestor || !Local)return TEXT("ERROR: unexpected graph ")+Remote->GetName();
        auto Old=Index(Ancestor),New=Index(Remote),Current=Index(Local);
        auto OldEdges=Edges(Ancestor),NewEdges=Edges(Remote);
        for(auto& Pair:New)if(!Old.Contains(Pair.Key) && !Current.Contains(Pair.Key))
        {
            auto* Copy=DuplicateObject<UEdGraphNode>(Pair.Value,Local,MakeUniqueObjectName(Local,Pair.Value->GetClass(),Pair.Value->GetFName()));
            // DuplicateObject preserves external pin references; never break links
            // on a clone until they have been detached from the source graph.
            for(auto* Pin:Copy->Pins)
            {
                Pin->LinkedTo.Reset();
                if(Pin->PinType.PinSubCategoryObject.Get()==Incoming->GeneratedClass.Get() || Pin->PinType.PinSubCategoryObject.Get()==Incoming->SkeletonGeneratedClass.Get())
                    Pin->PinType.PinSubCategoryObject=Target->GeneratedClass.Get();
            }
            if(auto* Call=Cast<UK2Node_CallFunction>(Copy))
            {
                auto* Parent=Call->FunctionReference.GetMemberParentClass(Incoming->GeneratedClass);
                if(Parent==Incoming->GeneratedClass || Parent==Incoming->SkeletonGeneratedClass)
                    Call->FunctionReference.SetSelfMember(Call->FunctionReference.GetMemberName());
            }
            if(auto* Variable=Cast<UK2Node_Variable>(Copy))
            {
                auto* Parent=Variable->VariableReference.GetMemberParentClass(Incoming->GeneratedClass);
                if(Parent==Incoming->GeneratedClass || Parent==Incoming->SkeletonGeneratedClass)
                    Variable->VariableReference.SetSelfMember(Variable->VariableReference.GetMemberName());
            }
            Local->AddNode(Copy,false,false);Current.Add(Pair.Key,Copy);++Added;
        }
        for(auto& Pair:New)if(Old.Contains(Pair.Key))
        {
            auto* LocalNode=Current.FindRef(Pair.Key);if(!LocalNode)return TEXT("ERROR: locally removed changed node");
            auto* OldNode=Old.FindRef(Pair.Key);
            for(auto* Pin:Pair.Value->Pins)
            {
                auto* OldPin=OldNode->FindPin(Pin->PinName,Pin->Direction);
                auto* LocalPin=LocalNode->FindPin(Pin->PinName,Pin->Direction);
                if(!OldPin && !LocalPin)
                {
                    if(auto* Editable=Cast<UK2Node_EditablePinBase>(LocalNode))
                        LocalPin=Editable->CreateUserDefinedPin(Pin->PinName,Pin->PinType,Pin->Direction,false);
                    else LocalPin=LocalNode->CreatePin(Pin->Direction,Pin->PinType,Pin->PinName);
                    if(!LocalPin)return TEXT("ERROR: could not add function pin");
                    LocalPin->DefaultValue=Pin->DefaultValue;
                }
                else if(OldPin && LocalPin && OldPin->DefaultValue!=Pin->DefaultValue)
                {
                    if(LocalPin->DefaultValue!=OldPin->DefaultValue && LocalPin->DefaultValue!=Pin->DefaultValue)
                        return TEXT("ERROR: conflicting pin default ")+Local->GetName()+TEXT(".")+Pin->PinName.ToString();
                    LocalPin->DefaultValue=Pin->DefaultValue;
                }
            }
        }
        for(auto& Pair:OldEdges)if(!NewEdges.Contains(Pair.Key))
        {
            auto* A=Resolve(Current,Pair.Value.A);auto* B=Resolve(Current,Pair.Value.B);
            if(A && B && A->LinkedTo.Contains(B)){A->BreakLinkTo(B);++Disconnected;}
        }
        for(auto& Pair:Old)if(!New.Contains(Pair.Key))
        {
            if(auto* Node=Current.FindRef(Pair.Key)){Node->BreakAllNodeLinks();Local->RemoveNode(Node);Current.Remove(Pair.Key);++Removed;}
        }
        for(auto& Pair:NewEdges)if(!OldEdges.Contains(Pair.Key))
        {
            auto* A=Resolve(Current,Pair.Value.A);auto* B=Resolve(Current,Pair.Value.B);
            if(!A || !B)return TEXT("ERROR: unresolved edge ")+Pair.Key;
            if(!A->LinkedTo.Contains(B))
            {
                // Never silently replace an independently changed local edge.
                const bool bExec=A->PinType.PinCategory==UEdGraphSchema_K2::PC_Exec;
                if((bExec && !A->LinkedTo.IsEmpty()) || (!bExec && !B->LinkedTo.IsEmpty()))
                    return TEXT("ERROR: conflicting connection ")+Local->GetName()+TEXT(" ")+Pair.Key;
                if(!GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(A,B))return TEXT("ERROR: invalid edge ")+Pair.Key;
                ++Connected;
            }
        }
    }
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Target);
    FCompilerResultsLog Results;FKismetEditorUtilities::CompileBlueprint(Target,EBlueprintCompileOptions::None,&Results);
    if(Results.NumErrors)return FString::Printf(TEXT("ERROR: %d compiler errors"),Results.NumErrors);
    Target->MarkPackageDirty();
    return FString::Printf(TEXT("OK: added=%d removed=%d connected=%d disconnected=%d warnings=%d"),Added,Removed,Connected,Disconnected,Results.NumWarnings);
}
