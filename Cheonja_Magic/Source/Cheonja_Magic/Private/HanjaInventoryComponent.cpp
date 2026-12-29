#include "HanjaInventoryComponent.h"
#include "Engine/DataTable.h"

UHanjaInventoryComponent::UHanjaInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	QuickSlots.Init(NoHanja, NumQuickSlots);
}

void UHanjaInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!MagicTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("HanjaInventory: MagicTable이 지정되지 않았습니다."));
	}
	for (const TPair<int32, int32>& Pair : StartingBullets)
	{
		AddBullets(Pair.Key, Pair.Value);
	}
}

bool UHanjaInventoryComponent::AddRecognizedHanja(const FHanjaRecognitionResult& Result)
{
	// 인식기는 점수가 아무리 낮아도 bRecognized를 true로 주므로 점수를 여기서 확인.
	if (!Result.bRecognized || Result.Confidence < MinRecognitionConfidence)
	{
		return false;
	}
	FHanjaMagicData Data;
	if (!GetMagicData(Result.CharacterId, Data))
	{
		UE_LOG(LogTemp, Warning, TEXT("HanjaInventory: 한자 ID %d가 MagicTable에 없습니다."), Result.CharacterId);
		return false;
	}
	return AddBullets(Result.CharacterId, Data.BulletsPerDraw);
}

bool UHanjaInventoryComponent::AddBullets(int32 HanjaID, int32 Count)
{
	if (HanjaID < 0 || Count <= 0)
	{
		return false;
	}
	const bool bNewHanja = !Bullets.Contains(HanjaID);
	Bullets.FindOrAdd(HanjaID) += Count;
	OnInventoryChanged.Broadcast();

	if (bNewHanja && bAutoAssignNewHanja && !QuickSlots.Contains(HanjaID))
	{
		const int32 EmptySlot = QuickSlots.Find(NoHanja);
		if (EmptySlot != INDEX_NONE)
		{
			AssignQuickSlot(EmptySlot, HanjaID);
		}
	}
	return true;
}

int32 UHanjaInventoryComponent::TakeBullets(int32 HanjaID, int32 Count)
{
	int32* Owned = Bullets.Find(HanjaID);
	if (!Owned || Count <= 0)
	{
		return 0;
	}
	const int32 Taken = FMath::Min(*Owned, Count);
	if (Taken > 0)
	{
		*Owned -= Taken;
		OnInventoryChanged.Broadcast();
	}
	return Taken;
}

int32 UHanjaInventoryComponent::GetBulletCount(int32 HanjaID) const
{
	const int32* Owned = Bullets.Find(HanjaID);
	return Owned ? *Owned : 0;
}

TArray<int32> UHanjaInventoryComponent::GetOwnedHanjaIDs() const
{
	TArray<int32> IDs;
	Bullets.GetKeys(IDs);
	IDs.Sort();
	return IDs;
}

bool UHanjaInventoryComponent::GetMagicData(int32 HanjaID, FHanjaMagicData& OutData) const
{
	if (!MagicTable || HanjaID < 0)
	{
		return false;
	}
	const FName RowName(*FString::FromInt(HanjaID));
	const FHanjaMagicData* Row = MagicTable->FindRow<FHanjaMagicData>(RowName, TEXT("HanjaInventory"), false);
	if (!Row)
	{
		return false;
	}
	OutData = *Row;
	return true;
}

bool UHanjaInventoryComponent::AssignQuickSlot(int32 SlotIndex, int32 HanjaID)
{
	if (!QuickSlots.IsValidIndex(SlotIndex) || !Bullets.Contains(HanjaID))
	{
		return false;
	}
	if (QuickSlots[SlotIndex] == HanjaID)
	{
		return true;
	}
	const int32 OldSlot = QuickSlots.Find(HanjaID);
	if (OldSlot != INDEX_NONE)
	{
		QuickSlots[OldSlot] = NoHanja;
	}
	QuickSlots[SlotIndex] = HanjaID;
	OnQuickSlotsChanged.Broadcast();
	return true;
}

void UHanjaInventoryComponent::ClearQuickSlot(int32 SlotIndex)
{
	if (QuickSlots.IsValidIndex(SlotIndex) && QuickSlots[SlotIndex] != NoHanja)
	{
		QuickSlots[SlotIndex] = NoHanja;
		OnQuickSlotsChanged.Broadcast();
	}
}

int32 UHanjaInventoryComponent::GetQuickSlotHanja(int32 SlotIndex) const
{
	return QuickSlots.IsValidIndex(SlotIndex) ? QuickSlots[SlotIndex] : NoHanja;
}
