#include "HumanFishingAchievements.h"
#include "HumanFishingAudio.h"
#include "HumanFishingInventory.h"
#include "HumanFishingPlayerUI.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "HumanFishingAchievements"

namespace
{
const FHumanFishingAchievementInfo& Info(int32 Index)
{
    static const FHumanFishingAchievementInfo Table[]={
        {TEXT("FieldGuide"),LOCTEXT("FieldGuideName","Field Biologist"),LOCTEXT("FieldGuideDesc","Complete the Field Guide by catching every kind of visitor.")},
        {TEXT("Overfishing"),LOCTEXT("OverfishingName","Overfishing"),FText::Format(LOCTEXT("OverfishingDesc","Catch {0} humans in total."),HumanFishingAchievements::OverfishingCaptures)},
        {TEXT("NetHaul"),LOCTEXT("NetHaulName","Two for One"),LOCTEXT("NetHaulDesc","Land two or more humans in a single net haul.")},
        {TEXT("PerfectClam"),LOCTEXT("PerfectClamName","Pearl Timing"),LOCTEXT("PerfectClamDesc","Make a Perfect grab from a giant clam.")},
        {TEXT("SharkSlayer"),LOCTEXT("SharkSlayerName","Apex Predator"),LOCTEXT("SharkSlayerDesc","Defeat a shark with a Violet Jellyshock.")},
        {TEXT("Doctor"),LOCTEXT("DoctorName","Doctor's Orders"),LOCTEXT("DoctorDesc","Catch The Doctor.")},
    };
    static_assert(UE_ARRAY_COUNT(Table)==static_cast<int32>(EHumanFishingAchievement::Count));
    return Table[FMath::Clamp(Index,0,static_cast<int32>(UE_ARRAY_COUNT(Table))-1)];
}

UHumanFishingPlayerUI* LocalUI(const UObject* Context)
{
    const APawn* Fish=Context?UGameplayStatics::GetPlayerPawn(Context,0):nullptr;
    return Fish?Fish->FindComponentByClass<UHumanFishingPlayerUI>():nullptr;
}

UHumanFishingInventory* ProgressInventory(const UObject* Context)
{
    const UGameInstance* Game=Context?UGameplayStatics::GetGameInstance(Context):nullptr;
    return Game?Game->GetSubsystem<UHumanFishingInventory>():nullptr;
}

bool Grant(const UObject* Context,UHumanFishingInventory& Inventory,EHumanFishingAchievement Achievement,bool bAnnounce)
{
    const auto& A=HumanFishingAchievements::Get(Achievement);
    if(!Inventory.UnlockAchievement(A.Id))return false;
    if(bAnnounce)if(auto* UI=LocalUI(Context))
    {UI->ShowAchievement(A.Id);HumanFishingAudio::Play(UI,EHumanFishingSFX::UIUpgrade);}
    return true;
}
}

const FHumanFishingAchievementInfo& HumanFishingAchievements::Get(EHumanFishingAchievement Achievement)
{return Info(static_cast<int32>(Achievement));}

const FHumanFishingAchievementInfo* HumanFishingAchievements::Find(FName Id)
{
    for(int32 Index=0;Index<static_cast<int32>(EHumanFishingAchievement::Count);++Index)
        if(Info(Index).Id==Id)return &Info(Index);
    return nullptr;
}

int32 HumanFishingAchievements::CountUnlocked(const UHumanFishingInventory& Inventory)
{
    int32 Count=0;
    for(int32 Index=0;Index<static_cast<int32>(EHumanFishingAchievement::Count);++Index)Count+=Inventory.HasAchievement(Info(Index).Id)?1:0;
    return Count;
}

bool HumanFishingAchievements::IsGuideComplete(const UHumanFishingInventory& Inventory,const UHumanFishingCatalog& Catalog)
{
    if(Catalog.Types.IsEmpty())return false;
    for(const auto& Pair:Catalog.Types)if(!Inventory.HasCaughtType(Pair.Key))return false;
    return true;
}

TArray<EHumanFishingAchievement> HumanFishingAchievements::EarnedFromProgress(const UHumanFishingInventory& Inventory,const UHumanFishingCatalog* Catalog)
{
    TArray<EHumanFishingAchievement> Earned;
    if(Catalog && IsGuideComplete(Inventory,*Catalog))Earned.Add(EHumanFishingAchievement::FieldGuide);
    if(Inventory.GetLifetimeCatchCount()>=OverfishingCaptures)Earned.Add(EHumanFishingAchievement::Overfishing);
    if(Inventory.HasCaughtType(TEXT("Elijah")))Earned.Add(EHumanFishingAchievement::Doctor);
    return Earned;
}

bool HumanFishingAchievements::Unlock(const UObject* Context,EHumanFishingAchievement Achievement)
{
    auto* Inventory=ProgressInventory(Context);
    return Inventory && Grant(Context,*Inventory,Achievement,true);
}

void HumanFishingAchievements::Evaluate(const UObject* Context,bool bAnnounce)
{
    auto* Inventory=ProgressInventory(Context);const auto* UI=LocalUI(Context);
    if(!Inventory)return;
    for(const auto Achievement:EarnedFromProgress(*Inventory,UI?UI->GetCatalog():nullptr))Grant(Context,*Inventory,Achievement,bAnnounce);
}

#undef LOCTEXT_NAMESPACE
