#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerHealthComponent.generated.h"

class AController;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerHealthChanged, float, Health, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);

// 플레이어 체력. 플레이어 폰에 붙이면 몬스터의 데미지를 자동으로 받는다.
UCLASS(ClassGroup = (Hanja), meta = (BlueprintSpawnableComponent))
class CHEONJA_MAGIC_API UPlayerHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlayerHealthComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Player|체력")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|체력")
	float Health = 0.f;

	// 血, 生 마법에서 호출. 죽은 뒤에는 회복되지 않음.
	UFUNCTION(BlueprintCallable, Category = "Player|체력")
	void Heal(float Amount);

	// 부활·재시작용.
	UFUNCTION(BlueprintCallable, Category = "Player|체력")
	void ResetHealth();

	UFUNCTION(BlueprintPure, Category = "Player|체력")
	bool IsDead() const { return Health <= 0.f; }

	UPROPERTY(BlueprintAssignable, Category = "Player|체력")
	FOnPlayerHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Player|체력")
	FOnPlayerDied OnDied;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	                  AController* InstigatedBy, AActor* DamageCauser);
};
