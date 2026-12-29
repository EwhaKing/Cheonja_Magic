#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyProjectile.generated.h"

class USphereComponent;
class UPrimitiveComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;

// 몬스터 투사체. 직선 비행, 플레이어 머리 근처를 지나면 피격, 벽에 닿으면 소멸.
// 反 마법으로 반사되면 플레이어 대신 몬스터를 맞힌다.
UCLASS()
class CHEONJA_MAGIC_API AEnemyProjectile : public AActor
{
	GENERATED_BODY()

public:
	AEnemyProjectile();

	virtual void Tick(float DeltaTime) override;

	void InitProjectile(float InDamage, AActor* InTargetActor, USceneComponent* InTargetPoint);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Visual;   // 임시 모양(엔진 기본 구). 모델이 생기면 교체

	// 속도는 BP에서 이 컴포넌트의 Initial Speed / Max Speed로 조절.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	// 反: 쏜 몬스터에게 되돌려 보냄(몬스터가 이미 죽었으면 온 방향으로). 이미 반사된 투사체면 false.
	UFUNCTION(BlueprintCallable, Category = "Projectile")
	bool Reflect(APawn* Reflector);

	UFUNCTION(BlueprintPure, Category = "Projectile")
	bool IsReflected() const { return bReflected; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	float HitRadius = 40.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	float Damage = 10.f;   // 쏜 몬스터의 AttackDamage가 들어옴

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	                   int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool bReflected = false;

	UPROPERTY()
	TObjectPtr<AActor> TargetActor;

	UPROPERTY()
	TObjectPtr<USceneComponent> TargetPoint;
};
