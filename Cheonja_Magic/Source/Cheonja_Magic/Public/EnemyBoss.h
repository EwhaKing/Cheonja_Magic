#pragma once

#include "CoreMinimal.h"
#include "EnemyBase.h"
#include "EnemyBoss.generated.h"

class AEnemyProjectile;
class USphereComponent;

UENUM(BlueprintType)
enum class EBossPhase : uint8
{
	Phase1 UMETA(DisplayName = "1페이즈"),
	Phase2 UMETA(DisplayName = "2페이즈")
};

UENUM(BlueprintType)
enum class EBossAttack : uint8
{
	Slam   UMETA(DisplayName = "내려찍기"),   // 가까이 있으면: 주변 원형 범위
	Volley UMETA(DisplayName = "부채꼴 탄막"), // 멀리 있으면: 투사체 여러 발
	Charge UMETA(DisplayName = "돌진")        // 멀리 있으면(2페이즈부터 탄막과 번갈아)
};

// 보스. 기획안에 패턴 내용이 없어 공격 3종과 약점은 임시안이다. 확정되면 수치·구성을 바꿀 것.
UCLASS()
class CHEONJA_MAGIC_API AEnemyBoss : public AEnemyBase
{
	GENERATED_BODY()

public:
	AEnemyBoss();

	virtual void Tick(float DeltaTime) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	                         class AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스")
	float Phase2HealthRatio = 0.5f;   // 체력이 이 비율 이하가 되면 2페이즈

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스")
	float Phase2CooldownScale = 0.6f; // 2페이즈 쿨타임 배율

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|보스")
	EBossPhase Phase = EBossPhase::Phase1;

	// 약점 히트박스. 위치·크기는 BP에서 모델에 맞출 것. 몸통 캡슐 밖으로 나와 있어야 맞는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|보스")
	TObjectPtr<USphereComponent> WeakPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스")
	float WeakPointMultiplier = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|내려찍기")
	float SlamRadius = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|내려찍기")
	float SlamHitDelay = 0.3f;        // 공격 시작 → 실제 판정

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|내려찍기")
	float SlamDuration = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|탄막")
	TSubclassOf<AEnemyProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|탄막")
	int32 VolleyCount = 3;            // 2페이즈에는 +2발

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|탄막")
	float VolleyAngleStep = 12.f;     // 투사체 사이 각도

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|돌진")
	float ChargeSpeed = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|보스|돌진")
	float ChargeDuration = 0.8f;

protected:
	virtual void BeginWindup() override;
	virtual void PerformAttack() override;
	virtual void CancelAttack() override;
	virtual float GetDamageMultiplier(struct FDamageEvent const& DamageEvent) const override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|보스")
	void OnPhaseChanged(EBossPhase NewPhase);

	// 공격 암시가 시작될 때 어떤 패턴인지 알려줌(패턴별 예고 연출용).
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|보스")
	void OnAttackSelected(EBossAttack Attack);

	void DoSlamHit();

	EBossAttack CurrentAttack = EBossAttack::Slam;
	bool bChargeNext = true;
	bool bHitThisCharge = false;
	FVector ChargeDir = FVector::ForwardVector;
	FTimerHandle SlamHitTimer;
	FTimerHandle SlamEndTimer;
};
