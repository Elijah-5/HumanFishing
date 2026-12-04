#include "HumanFishingInventory.h"
#include "HumanFishingTutorial.h"

int32 UHumanFishingInventory::GetExhibitUpgradeCost() const
{const int32 N=GetExhibitCapacity();return IsExhibitMaxed()?0:20+5*N*N;}

bool UHumanFishingInventory::BuyExhibitSlot()
{
    const int32 Cost=GetExhibitUpgradeCost();
    if(Cost<=0 || Progress.Seaweed<Cost)return false;
    Progress.Seaweed-=Cost;++Progress.ExhibitCapacity;NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Purchased"));UHumanFishingTutorial::Notify(this,TEXT("Gallery"));return true;
}

bool UHumanFishingInventory::DepositExhibit(int32 CatchId,int32 Slot)
{
    if(Slot<0 || Slot>=GetExhibitCapacity() || Progress.Exhibits.ContainsByPredicate([=](const auto& E){return E.Slot==Slot;}))return false;
    const auto* Item=FindCatch(CatchId);if(!Item)return false;
    FHumanFishingExhibit Entry;Entry.Slot=Slot;Entry.Catch=*Item;
    Progress.Exhibits.Add(Entry);Progress.Catches.RemoveAll([=](const auto& C){return C.Id==CatchId;});NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Deposited"));return true;
}

bool UHumanFishingInventory::WithdrawExhibit(int32 Slot)
{
    const int32 Index=Progress.Exhibits.IndexOfByPredicate([=](const auto& E){return E.Slot==Slot;});
    if(Index==INDEX_NONE)return false;
    auto Catch=Progress.Exhibits[Index].Catch;
    for(int32 Y=0;Y<=GetRows()-Catch.Size.Y;++Y)for(int32 X=0;X<=GetColumns()-Catch.Size.X;++X)
        if(CanPlace(FIntPoint(X,Y),Catch.Size))
        {Catch.Cell=FIntPoint(X,Y);Progress.Catches.Add(Catch);Progress.Exhibits.RemoveAt(Index);NotifyChange();return true;}
    return false;
}

bool UHumanFishingInventory::WithdrawExhibitToCell(int32 Slot,FIntPoint Cell)
{
    const int32 Index=Progress.Exhibits.IndexOfByPredicate([=](const auto& E){return E.Slot==Slot;});
    if(Index==INDEX_NONE)return false;
    auto Catch=Progress.Exhibits[Index].Catch;if(!CanPlace(Cell,Catch.Size))return false;
    Catch.Cell=Cell;Progress.Catches.Add(Catch);Progress.Exhibits.RemoveAt(Index);NotifyChange();return true;
}

bool UHumanFishingInventory::MoveExhibit(int32 FromSlot,int32 ToSlot)
{
    if(FromSlot==ToSlot || ToSlot<0 || ToSlot>=GetExhibitCapacity())return false;
    auto* From=Progress.Exhibits.FindByPredicate([=](const auto& E){return E.Slot==FromSlot;});if(!From)return false;
    auto* To=Progress.Exhibits.FindByPredicate([=](const auto& E){return E.Slot==ToSlot;});
    From->Slot=ToSlot;if(To)To->Slot=FromSlot;NotifyChange();return true;
}
