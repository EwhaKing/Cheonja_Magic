#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Templates/SubclassOf.h"
#include "UObject/WeakObjectPtr.h"
#include "EnemyBase.generated.h"

class AEnemyProjectile;
class UAnimSequence;
class USceneComponent;
class UStaticMeshComponent;

// 몬스터 상태. 기획서의 3단계(암시/공격/쿨타임)에 대기·추격·사망을 더한 것.
UENUM(BlueprintType)
enum class EEnemyState : uint8
{
	Idle      UMETA(DisplayName = "대기"),
	Chasing   UMETA(DisplayName = "추격"),
	Windup    UMETA(DisplayName = "공격 암시"),
	Attacking UMETA(DisplayName = "공격"),
	Cooldown  UMETA(DisplayName = "쿨타임"),
	Dead      UMETA(DisplayName = "사망")
};

// 한자마법이 몬스터에게 거는 상태이상.
UENUM(BlueprintType)
enum class EEnemyStatus : uint8
{
	Root   UMETA(DisplayName = "속박(木)"),   // 이동 불가, 공격은 가능
	Stop   UMETA(DisplayName = "정지(止)"),   // 이동·공격 불가
	Slow   UMETA(DisplayName = "둔화(久)"),   // 이동 속도 감소
	Forget UMETA(DisplayName = "망각(忘)")    // 플레이어를 감지하지 못함
};

// 지속 피해 하나(화상, 가시 덩굴 등).
struct FEnemyDamageOverTime
{
	float DamagePerSecond = 0.f;
	float RemainingTime = 0.f;
	TWeakObjectPtr<AController> Source;
};

// 모든 몬스터의 공통 뼈대. 직접 배치 불가(Abstract) — 자식 클래스/BP로만 사용.
UCLASS(Abstract)
class CHEONJA_MAGIC_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyBase();

	virtual void Tick(float DeltaTime) override;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	                         class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Enemy")
	EEnemyState GetState() const { return State; }

	// ================= 한자마법용 =================
	// 상태이상 걸기. 이미 걸려 있으면 더 긴 시간으로 갱신.
	UFUNCTION(BlueprintCallable, Category = "Enemy|상태이상")
	void ApplyStatus(EEnemyStatus Status, float Duration);

	UFUNCTION(BlueprintPure, Category = "Enemy|상태이상")
	bool HasStatus(EEnemyStatus Status) const;

	// 지속 피해(火 화상, 木 덩굴). 여러 개가 걸리면 각각 따로 들어감.
	UFUNCTION(BlueprintCallable, Category = "Enemy|상태이상")
	void ApplyDamageOverTime(float DamagePerSecond, float Duration, AController* Source);

	// 斥: Origin에서 멀어지는 방향으로 밀어냄. Strength는 속도(cm/s).
	UFUNCTION(BlueprintCallable, Category = "Enemy|상태이상")
	void PushFrom(FVector Origin, float Strength);

	// 引: Destination 쪽으로 끌어당김.
	UFUNCTION(BlueprintCallable, Category = "Enemy|상태이상")
	void PullTo(FVector Destination, float Strength);

	// ================= 기획 튜닝 값 (BP에서 수정) =================
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|스탯")
	float MaxHealth = 45.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|스탯")
	float Health = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|감지")
	float DetectRange = 500.f;   // 수평 감지 반경(cm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|감지")
	float DetectHeight = 360.f;  // 수직 감지 범위(cm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|전투")
	float AttackRange = 150.f;   // 이 거리 안이면 공격 암시 시작

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|전투")
	float WindupTime = 1.f;      // 공격 암시 시간(기획서 1초)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|전투")
	float AttackDamage = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|전투")
	float CooldownMin = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|전투")
	float CooldownMax = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|이동")
	bool bApproachDuringCooldown = true;  // 원거리몹은 false

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|이동")
	bool bFlying = false;                 // 가오리·덤보문어: true (중력 없이 떠다님)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|감지")
	bool bRequireLineOfSight = true;      // 벽 너머의 플레이어는 감지·공격하지 않음

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|이동")
	bool bUsePathfinding = true;          // 지상몹만. 맵에 NavMeshBoundsVolume이 없으면 직선으로 이동

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|상태이상")
	float SlowSpeedMultiplier = 0.4f;     // 둔화 중 이동 속도 배율

	// 한 번에 최대 체력의 이 비율 이상 깎이면 Strong!, 아래 비율 이하면 Weak!
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|표시")
	float StrongDamageRatio = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|표시")
	float WeakDamageRatio = 0.1f;

	// 애니메이션 블루프린트 없이 쓰는 간단한 방식. ABP를 쓰면 전부 비워 둘 것.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|애니메이션")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|애니메이션")
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|애니메이션")
	TObjectPtr<UAnimSequence> AttackAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|애니메이션")
	TObjectPtr<UAnimSequence> DeathAnim;

	// 모델이 없을 때만 보이는 임시 원기둥.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|표시")
	TObjectPtr<UStaticMeshComponent> Placeholder;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|이동")
	float TurnSpeed = 5.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|상태")
	EEnemyState State = EEnemyState::Idle;

protected:
	virtual void BeginPlay() override;

	// 자식 클래스가 재정의하는 실제 공격. 끝나면 반드시 FinishAttack() 호출.
	virtual void PerformAttack();

	// 공격 암시가 시작될 때 호출(보스가 패턴을 고르는 시점).
	virtual void BeginWindup() {}

	// 정지에 걸려 공격이 끊길 때 호출. 자식 클래스는 예약한 타이머를 여기서 정리.
	virtual void CancelAttack() {}

	// 맞은 부위에 따른 피해 배율(보스 약점용).
	virtual float GetDamageMultiplier(struct FDamageEvent const& DamageEvent) const { return 1.f; }

	UFUNCTION(BlueprintCallable, Category = "Enemy")
	void FinishAttack();

	// ============ BP 연출 훅 (구현은 BP에서, 안 해도 됨) ============
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnStateChanged(EEnemyState NewState);   // 애니메이션 전환용

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnDetectionChanged(bool bDetected);     // 감지 색 파랑↔빨강

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnWindupStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnAttackStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnDeath();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnDamaged(float Damage, float RemainingHealth);   // 체력바·피격 연출용(지속 피해 포함)

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnStatusChanged(EEnemyStatus Status, bool bActive);   // 덩굴·얼음 등 VFX용

	// ============ 내부 도우미 ============
	void SetState(EEnemyState NewState);
	FVector GetPlayerTargetLocation() const;   // VR 머리(HMD) 위치
	bool IsPlayerInRange(float Range) const;
	bool CanSeePlayer() const;
	float GetSpeedMultiplier() const;          // 속박이면 0, 둔화면 SlowSpeedMultiplier
	AEnemyProjectile* FireProjectile(TSubclassOf<AEnemyProjectile> InClass, float ForwardOffset, float YawOffset = 0.f);
	void MoveTowardPlayer(float DeltaTime);
	void FacePlayer(float DeltaTime);

	void UpdateStatus(float DeltaTime);
	void UpdateDamageOverTime(float DeltaTime);
	void Launch(const FVector& LaunchVelocity);
	void PlayStateAnimation(EEnemyState NewState);
	void ShowDamageText(float Damage);
	FVector GetMoveGoal();                     // 길찾기의 다음 지점(길이 없으면 플레이어 위치)

	static constexpr int32 NumStatuses = 4;
	float StatusTime[NumStatuses] = {};        // EEnemyStatus 순서대로 남은 시간
	TArray<FEnemyDamageOverTime> DamageOverTimes;
	float DamageOverTimeTimer = 0.f;
	bool bApplyingDamageOverTime = false;
	float BaseWalkSpeed = 0.f;
	float BaseFlySpeed = 0.f;
	FVector PathPoint = FVector::ZeroVector;
	bool bHasPathPoint = false;
	double NextPathTime = 0.0;

	float StateTime = 0.f;
	float CurrentCooldown = 4.f;

	UPROPERTY()
	TObjectPtr<APawn> PlayerPawn;

	// VR 폰의 원점은 플레이 공간 바닥 중심이라 실제 플레이어 위치와 다름 → 카메라를 조준점으로.
	UPROPERTY()
	TObjectPtr<USceneComponent> PlayerHead;
};
