#pragma once

#include "CoreMinimal.h"
#include "HanjaMagicBase.h"
#include "HanjaProjectileMagic.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

// 火: 직선으로 날아가 맞은 적에게 피해를 주고 불태우는 발사체. BP 자식에서 모양과 수치를 바꿔 재사용.
UCLASS()
class CHEONJA_MAGIC_API AHanjaProjectileMagic : public AHanjaMagicBase
{
	GENERATED_BODY()

public:
	AHanjaProjectileMagic();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hanja|발사체")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hanja|발사체")
	TObjectPtr<UStaticMeshComponent> Visual;   // 임시 모양(엔진 기본 구). VFX가 생기면 교체

	// 속도는 BP에서 이 컴포넌트의 Initial Speed / Max Speed로 조절.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hanja|발사체")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|발사체")
	float Damage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|발사체")
	float BurnDamagePerSecond = 2.f;   // 0이면 화상 없음

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja|발사체")
	float BurnDuration = 3.f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

	// 맞은 순간의 폭발 VFX·소리용. 직후 액터는 사라진다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Hanja|발사체")
	void OnImpact(const FHitResult& ImpactResult);
};
