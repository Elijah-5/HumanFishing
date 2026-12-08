#include "HumanFishingInventory.h"
#include "HumanFishingTutorial.h"
#include "Engine/GameInstance.h"
#include "HumanFishingSave.h"

namespace
{
bool CanPlaceCatch(const TArray<FHumanFishingCatch>& Catches, FIntPoint Cell, FIntPoint Size, int32 IgnoreId, int32 Columns,int32 Rows)
{
    if (Size.X < 1 || Size.X > Columns || Size.Y < 1 || Size.Y > Rows ||
        Cell.X < 0 || Cell.X > Columns - Size.X ||
        Cell.Y < 0 || Cell.Y > Rows - Size.Y)
    {
        return false;
    }

    return !Catches.ContainsByPredicate([=](const FHumanFishingCatch& Other)
    {
        return Other.Id != IgnoreId &&
            Cell.X < Other.Cell.X + Other.Size.X && Other.Cell.X < Cell.X + Size.X &&
            Cell.Y < Other.Cell.Y + Other.Size.Y && Other.Cell.Y < Cell.Y + Size.Y;
    });
}
}

FIntPoint UHumanFishingInventory::GridForTier(int32 Tier)
{
    static const FIntPoint Sizes[]={{4,4},{5,4},{5,5},{6,5},{6,6}};
    return Sizes[FMath::Clamp(Tier,0,MaxBackpackTier)];
}
int32 FHumanFishingProgress::GetBackpackTier() const
{return BackpackTier==0 && bHasBackpackUpgrade?1:BackpackTier;}
int32 FHumanFishingProgress::GetLineTier() const
{return LineTier==0 && bHasBraidedLine?1:LineTier;}
int32 UHumanFishingInventory::LineCapacityForTier(int32 Tier)
{
    static const int32 Capacities[]={60,75,90,110,135,165,185,210};
    return Capacities[FMath::Clamp(Tier,0,MaxLineTier)];
}
int32 FHumanFishingProgress::GetColumns() const {return UHumanFishingInventory::GridForTier(GetBackpackTier()).X;}
int32 FHumanFishingProgress::GetRows() const {return UHumanFishingInventory::GridForTier(GetBackpackTier()).Y;}

bool FHumanFishingProgress::IsValid() const
{
    auto AppearanceValid=[](const FHumanFishingCatch& C){return C.Appearance==EHumanFishingCatchAppearance::Original || (C.Type==TEXT("Elijah") && C.Appearance==EHumanFishingCatchAppearance::Ragged);};
    if (NextId < 0 || Seaweed < 0 || FlashBaitCount < 0 || HundredDollarBillCount < 0 || JellyshockCount < 0 || VioletJellyshockCount < 0 || !FMath::IsFinite(Health) || Health < 0 || Health > UHumanFishingInventory::MaxHealth ||
        CaughtTypes.Contains(NAME_None) || CaughtTypes.Num() > NextId ||
        !OceanThreat.IsValid() || BackpackTier<0 || BackpackTier>UHumanFishingInventory::MaxBackpackTier ||
        LineTier<0 || LineTier>UHumanFishingInventory::MaxLineTier || Catches.Num() > GetRows() * GetColumns() ||
        ExhibitCapacity<0 || ExhibitCapacity>UHumanFishingInventory::MaxExhibitCapacity || Exhibits.Num()>ExhibitCapacity ||
        Achievements.Contains(NAME_None) || !FMath::IsFinite(PlaySeconds) || PlaySeconds<0. || SeaweedEarned<0)
    {
        return false;
    }
    TSet<int32> Ids;
    // Check bounds before the overlap test uses any of the saved coordinates.
    const TArray<FHumanFishingCatch> Empty;
    for (const FHumanFishingCatch& Item : Catches)
    {
        if (!AppearanceValid(Item) || Item.Id < 0 || Item.Id >= NextId || Ids.Contains(Item.Id) || !CaughtTypes.Contains(Item.Type) ||
            !CanPlaceCatch(Empty, Item.Cell, Item.Size, INDEX_NONE, GetColumns(),GetRows()))
        {
            return false;
        }
        Ids.Add(Item.Id);
    }
    TSet<int32> Slots;
    for(const auto& E:Exhibits)
    {
        const auto& C=E.Catch;
        if(!AppearanceValid(C) || E.Slot<0 || E.Slot>=ExhibitCapacity || Slots.Contains(E.Slot) || Ids.Contains(C.Id) ||
           C.Id<0 || C.Id>=NextId || !CaughtTypes.Contains(C.Type) || C.Size.X<1 || C.Size.Y<1 ||
           C.Size.X>UHumanFishingInventory::MaxColumns || C.Size.Y>UHumanFishingInventory::MaxRows)return false;
        Slots.Add(E.Slot);Ids.Add(C.Id);
    }
    return !Catches.ContainsByPredicate([this](const FHumanFishingCatch& Item)
    {
        return !CanPlaceCatch(Catches, Item.Cell, Item.Size, Item.Id, GetColumns(),GetRows());
    });
}

FHumanFishingBaitDefinition UHumanFishingCatalog::GetBaitDefinition(EHumanFishingBait Bait) const
{
    switch (Bait)
    {
    case EHumanFishingBait::Net:
        return {NSLOCTEXT("HumanFishingHUD", "Net", "Net"), NetMesh.Get(), NetPortrait.Get()};
    case EHumanFishingBait::Flash:
        return {NSLOCTEXT("HumanFishingHUD", "FlashBaitName", "Flash Bait"),
            FlashBaitMesh ? FlashBaitMesh.Get() : DollarBaitMesh.Get(), FlashBaitPortrait.Get(), 2., 4., true};
    case EHumanFishingBait::HundredDollarBill:
        return {NSLOCTEXT("HumanFishingHUD", "HundredDollarBillName", "$100 Bill"),
            HundredDollarBillMesh ? HundredDollarBillMesh.Get() : DollarBaitMesh.Get(), HundredDollarBillPortrait.Get()};
    default:
        return {NSLOCTEXT("HumanFishingHUD", "DollarBaitName", "Dollar Bait"),
            DollarBaitMesh.Get(), DollarBaitPortrait.Get()};
    }
}

const FHumanFishingRarityRules& UHumanFishingCatalog::GetRarityRules(EHumanFishingRarity Rarity)
{
    static const FHumanFishingRarityRules Rules[] = {
        {52, {90, 120}, 2, FLinearColor(.39f, .44f, .49f)},
        {21, {80, 105}, 3, FLinearColor(.08f, .34f, .18f)},
        {12, {70, 95}, 5, FLinearColor(.08f, .26f, .53f)},
        {8, {60, 85}, 8, FLinearColor(.30f, .14f, .45f)},
        {5, {50, 75}, 15, FLinearColor(.55f, .35f, .07f)},
        {0, {45, 60}, 40, FLinearColor(.51f, .11f, .13f)},
    };
    static_assert(UE_ARRAY_COUNT(Rules) == static_cast<int32>(EHumanFishingRarity::Count));
    const int32 Index = static_cast<int32>(Rarity);
    return Rules[Index < UE_ARRAY_COUNT(Rules) ? Index : 0];
}

int32 UHumanFishingCatalog::GetCatchSeaweedValue(const FHumanFishingCatch& Item) const
{
    const FHumanFishingCatchType* Profile = Types.Find(Item.Type);
    if (!Profile || Item.Size.X < 1 || Item.Size.Y < 1 ||
        Item.Size.X > UHumanFishingInventory::MaxColumns || Item.Size.Y > UHumanFishingInventory::MaxRows)
    {
        return 0;
    }
    const int32 PerCell = Profile->SeaweedPerCellOverride > 0 ? Profile->SeaweedPerCellOverride
        : GetRarityRules(Profile->Rarity).SeaweedPerCell;
    return Item.Size.X * Item.Size.Y * PerCell;
}

UTexture2D* UHumanFishingCatalog::GetCatchPortrait(const FHumanFishingCatch& Item) const
{
    const auto* P=Types.Find(Item.Type);return P?(Item.Appearance==EHumanFishingCatchAppearance::Ragged && P->PhaseTwoPortrait?P->PhaseTwoPortrait.Get():P->Portrait.Get()):nullptr;
}
USkeletalMesh* UHumanFishingCatalog::GetCatchMesh(const FHumanFishingCatch& Item) const
{
    const auto* P=Types.Find(Item.Type);return P?(Item.Appearance==EHumanFishingCatchAppearance::Ragged && P->PhaseTwoMesh?P->PhaseTwoMesh.Get():P->BeachMesh.Get()):nullptr;
}
const FHumanFishingCatch* UHumanFishingInventory::FindCatch(int32 Id) const
{
    return Progress.Catches.FindByPredicate([Id](const FHumanFishingCatch& Catch) { return Catch.Id == Id; });
}

bool UHumanFishingInventory::CanPlace(FIntPoint Cell, FIntPoint Size, int32 IgnoreId) const
{
    return CanPlaceCatch(Progress.Catches, Cell, Size, IgnoreId, GetColumns(),GetRows());
}

bool UHumanFishingInventory::TryAddCatch(FName Type, FIntPoint Size)
{
    return TryAddCatchWithAppearance(Type,Size,EHumanFishingCatchAppearance::Original);
}
bool UHumanFishingInventory::TryAddCatchWithAppearance(FName Type,FIntPoint Size,EHumanFishingCatchAppearance Appearance)
{
    if(Appearance!=EHumanFishingCatchAppearance::Original && (Type!=TEXT("Elijah") || Appearance!=EHumanFishingCatchAppearance::Ragged))return false;
    if (Type.IsNone() || Size.X < 1 || Size.X > GetColumns() || Size.Y < 1 || Size.Y > GetRows() ||
        Progress.NextId == MAX_int32)
    {
        return false;
    }

    for (int32 Row = 0; Row <= GetRows() - Size.Y; ++Row)
    {
        for (int32 Column = 0; Column <= GetColumns() - Size.X; ++Column)
        {
            const FIntPoint Cell(Column, Row);
            if (CanPlace(Cell, Size))
            {
                FHumanFishingCatch& Catch = Progress.Catches.AddDefaulted_GetRef();
                Catch.Id = Progress.NextId++;
                Catch.Type = Type;
                Catch.Appearance = Appearance;
                Catch.Cell = Cell;
                Catch.Size = Size;
                Progress.CaughtTypes.Add(Type);
                NotifyChange();
                return true;
            }
        }
    }
    return false;
}

bool UHumanFishingInventory::TryMoveCatch(int32 Id, FIntPoint Cell)
{
    FHumanFishingCatch* Catch = Progress.Catches.FindByPredicate(
        [Id](const FHumanFishingCatch& Entry) { return Entry.Id == Id; });
    if (!Catch || !CanPlace(Cell, Catch->Size, Id))
    {
        return false;
    }
    if (Catch->Cell != Cell)
    {
        Catch->Cell = Cell;
        NotifyChange();
    }
    return true;
}

bool UHumanFishingInventory::TryDiscardCatch(int32 Id)
{
    const bool bRemoved = Progress.Catches.RemoveAll([Id](const FHumanFishingCatch& Item) { return Item.Id == Id; }) > 0;
    if (bRemoved)
    {
        NotifyChange();
    }
    return bRemoved;
}

void UHumanFishingInventory::ChangeHealth(float Amount)
{
    const float Updated = FMath::Clamp(Progress.Health + Amount, 0.f, MaxHealth);
    if (Updated != Progress.Health)
    {
        Progress.Health = Updated;
        NotifyChange(false);
    }
}

void UHumanFishingInventory::SetSeaweed(int32 Amount)
{
    Amount = FMath::Max(Amount, 0);
    if (Progress.Seaweed != Amount)
    {
        Progress.Seaweed = Amount;
        NotifyChange();
    }
}

void UHumanFishingInventory::NotifyChange(bool bImmediate)
{
    if (auto* Save = GetGameInstance()->GetSubsystem<UHumanFishingSaveSubsystem>())
    {
        Save->ProgressChanged(bImmediate);
    }
}

int32 UHumanFishingInventory::GetRedemptionValue(const UHumanFishingCatalog* Catalog) const
{
    if (!Catalog || Progress.Catches.IsEmpty())
    {
        return 0;
    }
    int32 Total = 0;
    for (const FHumanFishingCatch& Catch : Progress.Catches)
    {
        const int32 Value = Catalog->GetCatchSeaweedValue(Catch);
        if (Value <= 0)
        {
            return 0;
        }
        Total += Value;
    }
    return Total;
}

float UHumanFishingInventory::GetLoadFraction() const
{
    int32 Used = 0;
    for (const FHumanFishingCatch& Catch : Progress.Catches)
    {
        Used += Catch.Size.X * Catch.Size.Y;
    }
    return FMath::Clamp(static_cast<float>(Used) / GetCapacity(), 0.f, 1.f);
}

bool UHumanFishingInventory::StealMostValuableCatch(const UHumanFishingCatalog* Catalog, FHumanFishingCatch& OutStolen)
{
    int32 Best = INDEX_NONE;
    int32 BestScore = -1;
    for (int32 Index = 0; Index < Progress.Catches.Num(); ++Index)
    {
        const FHumanFishingCatch& Catch = Progress.Catches[Index];
        const int32 Score = Catalog ? Catalog->GetCatchSeaweedValue(Catch) : Catch.Size.X * Catch.Size.Y;
        if (Score > BestScore)
        {
            Best = Index;
            BestScore = Score;
        }
    }
    if (Best == INDEX_NONE)
    {
        return false;
    }
    OutStolen = Progress.Catches[Best];
    Progress.Catches.RemoveAt(Best);
    NotifyChange();
    return true;
}

int32 UHumanFishingInventory::RedeemCatches(const UHumanFishingCatalog* Catalog)
{
    const int32 Value = GetRedemptionValue(Catalog);
    if (Value <= 0 || Progress.Seaweed > MAX_int32 - Value) return 0;
    Progress.Catches.Reset();
    Progress.Seaweed += Value;
    Progress.SeaweedEarned = static_cast<int32>(FMath::Min<int64>(MAX_int32, static_cast<int64>(Progress.SeaweedEarned) + Value));
    NotifyChange();
    UHumanFishingTutorial::Notify(this,TEXT("Sold"));
    return Value;
}

int32 UHumanFishingInventory::RedeemCatch(const UHumanFishingCatalog* Catalog,int32 CatchId)
{
    const auto* Catch=FindCatch(CatchId);
    const int32 Value=Catch && Catalog?Catalog->GetCatchSeaweedValue(*Catch):0;
    if(Value<=0 || Progress.Seaweed>MAX_int32-Value)return 0;
    Progress.Catches.RemoveAll([CatchId](const FHumanFishingCatch& C){return C.Id==CatchId;});
    Progress.Seaweed+=Value;Progress.SeaweedEarned=static_cast<int32>(FMath::Min<int64>(MAX_int32,static_cast<int64>(Progress.SeaweedEarned)+Value));
    NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Sold"));return Value;
}

void UHumanFishingInventory::MarkEndingSeen()
{if(!Progress.bEndingSeen){Progress.bEndingSeen=true;NotifyChange();}}

bool UHumanFishingInventory::UnlockAchievement(FName Id)
{
    if(Id.IsNone() || Progress.Achievements.Contains(Id))return false;
    Progress.Achievements.Add(Id);NotifyChange();return true;
}

void UHumanFishingInventory::ToggleBait()
{
    if (bBaitReserved) return;
    switch (SelectedBait)
    {
    case EHumanFishingBait::Dollar: SelectedBait = EHumanFishingBait::HundredDollarBill; break;
    case EHumanFishingBait::HundredDollarBill: SelectedBait = EHumanFishingBait::Flash; break;
    case EHumanFishingBait::Flash: SelectedBait = HasNet() ? EHumanFishingBait::Net : EHumanFishingBait::Dollar; break;
    default: SelectedBait = EHumanFishingBait::Dollar; break;
    }
}

int32 UHumanFishingInventory::GetBaitPrice(EHumanFishingBait Bait)
{
    return Bait == EHumanFishingBait::Flash ? FlashBaitCost :
        Bait == EHumanFishingBait::HundredDollarBill ? HundredDollarBillCost : 0;
}

int32 UHumanFishingInventory::GetBaitCount(EHumanFishingBait Bait) const
{
    if (Bait == EHumanFishingBait::Net) return HasNet() ? INDEX_NONE : 0;
    if (Bait == EHumanFishingBait::Dollar) return INDEX_NONE; // Unlimited.
    const int32 Count = Bait == EHumanFishingBait::Flash ? Progress.FlashBaitCount :
        Bait == EHumanFishingBait::HundredDollarBill ? Progress.HundredDollarBillCount : 0;
    return FMath::Max(0, Count - (bBaitReserved && !bBaitCommitted && ReservedBait == Bait ? 1 : 0));
}

bool UHumanFishingInventory::CanCastSelectedBait() const
{
    return !bBaitReserved && GetBaitCount(SelectedBait) != 0;
}

bool UHumanFishingInventory::BuyBait(EHumanFishingBait Bait, int32 Quantity)
{
    const int32 Price = GetBaitPrice(Bait);
    if (Price <= 0 || Quantity <= 0 || Quantity > Progress.Seaweed / Price) return false;
    int32& Count = Bait == EHumanFishingBait::Flash ? Progress.FlashBaitCount : Progress.HundredDollarBillCount;
    if (Count > MAX_int32 - Quantity) return false;
    Progress.Seaweed -= Price * Quantity;
    Count += Quantity;
    NotifyChange();
    UHumanFishingTutorial::Notify(this,TEXT("Purchased"));UHumanFishingTutorial::Notify(this,TEXT("Bait"));return true;
}

bool UHumanFishingInventory::ReserveSelectedBait()
{
    if (!CanCastSelectedBait()) return false;
    ReservedBait = SelectedBait;
    bBaitReserved = true;
    bBaitCommitted = false;
    return true;
}

void UHumanFishingInventory::CommitHookedBait()
{
    if (!bBaitReserved || bBaitCommitted) return;
    bBaitCommitted = true;
    if (GetBaitCount(ReservedBait) == INDEX_NONE) return;
    int32& Count = ReservedBait == EHumanFishingBait::Flash ? Progress.FlashBaitCount : Progress.HundredDollarBillCount;
    Count = FMath::Max(0, Count - 1);
    NotifyChange();
}

void UHumanFishingInventory::FinishBaitUse(bool bRetrieveBeforeHook)
{
    if (!bBaitReserved) return;
    if (!bRetrieveBeforeHook) CommitHookedBait();
    bBaitReserved = bBaitCommitted = false;
}

bool UHumanFishingInventory::BuyNet()
{
    if(!BuyUpgrade(NetCost, Progress.bHasNet))return false;
    UHumanFishingTutorial::Notify(this,TEXT("Net"));return true;
}

bool UHumanFishingInventory::BuyCoveKey()
{
    if(!BuyUpgrade(CoveKeyCost, Progress.bHasCoveKey))return false;UHumanFishingTutorial::Notify(this,TEXT("KeyCove"));return true;
}

bool UHumanFishingInventory::BuyMoonlitRuinsKey()
{
    if(!BuyUpgrade(MoonlitRuinsKeyCost, Progress.bHasMoonlitRuinsKey))return false;UHumanFishingTutorial::Notify(this,TEXT("KeyMoon"));return true;
}

bool UHumanFishingInventory::BuyBackpackUpgrade()
{
    const int32 Cost=GetBackpackUpgradeCost();
    if(Cost<=0 || Progress.Seaweed<Cost)return false;
    Progress.Seaweed-=Cost;Progress.BackpackTier=GetBackpackTier()+1;
    Progress.bHasBackpackUpgrade=true;NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Purchased"));return true;
}
int32 UHumanFishingInventory::GetBackpackUpgradeCost() const
{
    static constexpr int32 Costs[]={50,80,120,180};
    return IsBackpackMaxed()?0:Costs[GetBackpackTier()];
}

bool UHumanFishingInventory::BuyJellyshock(int32 Quantity)
{
    if (Quantity <= 0 || Quantity > Progress.Seaweed / JellyshockCost ||
        Progress.JellyshockCount > MAX_int32 - Quantity) return false;
    Progress.Seaweed -= Quantity * JellyshockCost;
    Progress.JellyshockCount += Quantity;
    NotifyChange();
    UHumanFishingTutorial::Notify(this,TEXT("Purchased"));UHumanFishingTutorial::Notify(this,TEXT("Blue"));return true;
}

bool UHumanFishingInventory::ConsumeJellyshock()
{
    if (Progress.JellyshockCount <= 0) return false;
    --Progress.JellyshockCount;
    NotifyChange();
    return true;
}

bool UHumanFishingInventory::BuyVioletJellyshock(int32 Quantity)
{
    if(Quantity<=0 || Quantity>Progress.Seaweed/VioletJellyshockCost || Progress.VioletJellyshockCount>MAX_int32-Quantity)return false;
    Progress.Seaweed-=Quantity*VioletJellyshockCost;Progress.VioletJellyshockCount+=Quantity;NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Purchased"));UHumanFishingTutorial::Notify(this,TEXT("Violet"));return true;
}
bool UHumanFishingInventory::ConsumeVioletJellyshock()
{
    if(Progress.VioletJellyshockCount<=0)return false;
    --Progress.VioletJellyshockCount;NotifyChange();return true;
}

bool UHumanFishingInventory::BuyTidalFins()
{
    if(!BuyUpgrade(TidalFinsCost, Progress.bHasTidalFins))return false;UHumanFishingTutorial::Notify(this,TEXT("Fins"));return true;
}

bool UHumanFishingInventory::BuyMudskipper()
{
    return BuyUpgrade(MudskipperCost, Progress.bHasMudskipper);
}

bool UHumanFishingInventory::BuyBraidedLine()
{
    const int32 Cost=GetLineUpgradeCost();
    if(Cost<=0 || Progress.Seaweed<Cost)return false;
    Progress.Seaweed-=Cost;Progress.LineTier=GetLineTier()+1;
    Progress.bHasBraidedLine=true;NotifyChange();UHumanFishingTutorial::Notify(this,TEXT("Purchased"));return true;
}

int32 UHumanFishingInventory::GetLineUpgradeCost() const
{
    static const int32 Prices[]={BraidedLineCost,30,60,100,160,240,360};
    const int32 Tier=GetLineTier();
    return Tier>=0 && Tier<MaxLineTier?Prices[Tier]:0;
}

bool UHumanFishingInventory::BuyHundredDollarBill()
{
    return BuyBait(EHumanFishingBait::HundredDollarBill, 1);
}

bool UHumanFishingInventory::BuyUpgrade(int32 Cost, bool& bOwned)
{
    if (bOwned || Progress.Seaweed < Cost)
    {
        return false;
    }
    Progress.Seaweed -= Cost;
    bOwned = true;
    NotifyChange();
    UHumanFishingTutorial::Notify(this,TEXT("Purchased"));return true;
}

void UHumanFishingInventory::SetTutorialEnabled(bool Enabled,bool Reset)
{Progress.bTutorialEnabled=Enabled;if(Reset){Progress.TutorialSeen.Reset();Progress.TutorialSteps.Reset();}NotifyChange();}
void UHumanFishingInventory::MarkTutorialTip(FName Id)
{if(!Id.IsNone() && !Progress.TutorialSeen.Contains(Id)){Progress.TutorialSeen.Add(Id);NotifyChange();}}
void UHumanFishingInventory::MarkTutorialStep(FName Id)
{if(!Id.IsNone() && !Progress.TutorialSteps.Contains(Id)){Progress.TutorialSteps.Add(Id);NotifyChange();}}
