#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "HanjaMagicData.h"
#include "HanjaWeaponComponent.generated.h"

class AHanjaMagicBase;
class UHanjaInventoryComponent;
class USceneComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHanjaAmmoChanged, int32, HanjaID, int32, LoadedRounds, int32, ReserveRounds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHanjaSlotSelected, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHanjaReloadStarted, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHanjaReloadEnded, bool, bCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHanjaFired, int32, HanjaID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHanjaDryFire);

// 6연발 한자 총. 같은 액터의 HanjaInventoryComponent에서 총알을 꺼내 장전하고 발사한다.
// 실린더는 하나뿐이라, 슬롯을 바꾸면 남은 총알은 인벤토리로 돌아가고 새 한자로 다시 장전된다.
UCLASS(ClassGroup = (Hanja), meta = (BlueprintSpawnableComponent))
class CHEONJA_MAGIC_API UHanjaWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHanjaWeaponComponent();

	// ================= 튜닝 값 (BP에서 수정) =================
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja|총", meta = (ClampMin = "1"))
	int32 MaxRounds = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|총")
	float ReloadTime = 1.2f;      // 재장전 애니메이션 길이에 맞출 것

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|총")
	float FireInterval = 0.25f;   // 연사 간격(초)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|총")
	float MaxAimDistance = 10000.f;   // cm

	// ================= 조작 =================
	// 좌클릭. 발사했으면 true.
	UFUNCTION(BlueprintCallable, Category = "Hanja|총")
	bool Fire();

	// 재장전 키. 장전을 시작했으면 true.
	UFUNCTION(BlueprintCallable, Category = "Hanja|총")
	bool Reload();

	// 퀵슬롯 전환(0, 1, 2).
	UFUNCTION(BlueprintCallable, Category = "Hanja|총")
	void SelectSlot(int32 SlotIndex);

	// 총구 위치로 쓸 컴포넌트. 지정하지 않으면 카메라 앞에서 발사.
	UFUNCTION(BlueprintCallable, Category = "Hanja|총")
	void SetMuzzle(USceneComponent* InMuzzle);

	// 한자 ID에 맞는 마법 블루프린트를 생성하고 ActivateMagic을 호출.
	UFUNCTION(BlueprintCallable, Category = "Hanja|총")
	AHanjaMagicBase* MakeHanja(int32 HanjaID, const FMagicContext& Context);

	// ================= UI 표시용 =================
	UFUNCTION(BlueprintPure, Category = "Hanja|총")
	int32 GetLoadedRounds() const { return LoadedRounds; }

	UFUNCTION(BlueprintPure, Category = "Hanja|총")
	int32 GetLoadedHanjaID() const { return LoadedHanjaID; }   // 없으면 -1

	UFUNCTION(BlueprintPure, Category = "Hanja|총")
	int32 GetCurrentSlot() const { return CurrentSlot; }

	UFUNCTION(BlueprintPure, Category = "Hanja|총")
	bool IsReloading() const { return bReloading; }

	// 장전된 총알 + 예비 탄환. 퀵슬롯의 남은 총알 수 표시에 사용.
	UFUNCTION(BlueprintPure, Category = "Hanja|총")
	int32 GetTotalRounds(int32 HanjaID) const;

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaAmmoChanged OnAmmoChanged;

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaSlotSelected OnSlotSelected;

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaReloadStarted OnReloadStarted;   // 여기서 재장전 애니메이션 재생

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaReloadEnded OnReloadEnded;       // 도중에 슬롯을 바꿔 취소되면 false

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaFired OnFired;

	UPROPERTY(BlueprintAssignable, Category = "Hanja|총")
	FOnHanjaDryFire OnDryFire;               // 빈 총을 쐈을 때

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleQuickSlotsChanged();

	UFUNCTION()
	void HandleInventoryChanged();

	void EquipCurrentSlot();
	void CancelReload();
	void FinishReload();
	void BroadcastAmmo();
	FMagicContext BuildContext() const;

	UPROPERTY()
	TObjectPtr<UHanjaInventoryComponent> Inventory;

	UPROPERTY()
	TObjectPtr<USceneComponent> Muzzle;

	int32 CurrentSlot = 0;
	int32 LoadedHanjaID = -1;
	int32 LoadedRounds = 0;
	bool bReloading = false;
	double LastFireTime = -1000.0;
	FTimerHandle ReloadTimer;
};
