#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HanjaData.h"
#include "HanjaMagicData.h"
#include "HanjaInventoryComponent.generated.h"

class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHanjaInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHanjaQuickSlotsChanged);

// 한자 총알 보관함 + 퀵슬롯 3개. 여기 수량은 총에 장전되지 않은 예비 탄환이다.
UCLASS(ClassGroup = (Hanja), meta = (BlueprintSpawnableComponent))
class CHEONJA_MAGIC_API UHanjaInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 NumQuickSlots = 3;
	static constexpr int32 NoHanja = -1;   // 0은 水의 ID라서 "없음"은 -1

	UHanjaInventoryComponent();

	// ================= 설정 값 (BP에서 수정) =================
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja|인벤토리")
	TObjectPtr<UDataTable> MagicTable = nullptr;   // 행 구조체: HanjaMagicData

	// 시작할 때 지급할 총알(한자 ID → 수량). 문자 인식 없이 테스트할 때도 사용.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja|인벤토리")
	TMap<int32, int32> StartingBullets;

	// 인식 점수가 이 값보다 낮으면 총알을 주지 않음(0~100).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|인벤토리")
	float MinRecognitionConfidence = 60.f;

	// 처음 얻은 한자를 빈 퀵슬롯에 자동으로 넣음.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|인벤토리")
	bool bAutoAssignNewHanja = true;

	// ================= 총알 =================
	// 문자 인식 결과를 총알로 바꿔 넣음. 점수가 낮거나 등록되지 않은 한자면 false.
	UFUNCTION(BlueprintCallable, Category = "Hanja|인벤토리")
	bool AddRecognizedHanja(const FHanjaRecognitionResult& Result);

	UFUNCTION(BlueprintCallable, Category = "Hanja|인벤토리")
	bool AddBullets(int32 HanjaID, int32 Count);

	// 최대 Count발을 꺼내고 실제로 꺼낸 수를 반환.
	UFUNCTION(BlueprintCallable, Category = "Hanja|인벤토리")
	int32 TakeBullets(int32 HanjaID, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Hanja|인벤토리")
	int32 GetBulletCount(int32 HanjaID) const;

	// 한 번이라도 얻은 한자 ID 목록(오름차순). 다 써서 0발이어도 포함.
	UFUNCTION(BlueprintPure, Category = "Hanja|인벤토리")
	TArray<int32> GetOwnedHanjaIDs() const;

	UFUNCTION(BlueprintPure, Category = "Hanja|인벤토리")
	bool GetMagicData(int32 HanjaID, FHanjaMagicData& OutData) const;

	// ================= 퀵슬롯 (0, 1, 2) =================
	// 얻은 적 있는 한자만 넣을 수 있음. 이미 다른 슬롯에 있으면 그 슬롯에서 옮겨 옴.
	UFUNCTION(BlueprintCallable, Category = "Hanja|퀵슬롯")
	bool AssignQuickSlot(int32 SlotIndex, int32 HanjaID);

	UFUNCTION(BlueprintCallable, Category = "Hanja|퀵슬롯")
	void ClearQuickSlot(int32 SlotIndex);

	// 비어 있으면 -1.
	UFUNCTION(BlueprintPure, Category = "Hanja|퀵슬롯")
	int32 GetQuickSlotHanja(int32 SlotIndex) const;

	// ================= UI 갱신용 이벤트 =================
	UPROPERTY(BlueprintAssignable, Category = "Hanja|인벤토리")
	FOnHanjaInventoryChanged OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Hanja|퀵슬롯")
	FOnHanjaQuickSlotsChanged OnQuickSlotsChanged;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TMap<int32, int32> Bullets;

	UPROPERTY()
	TArray<int32> QuickSlots;
};
