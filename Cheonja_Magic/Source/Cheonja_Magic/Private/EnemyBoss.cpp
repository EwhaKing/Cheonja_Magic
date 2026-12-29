#include "EnemyBoss.h"
#include "EnemyProjectile.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/HitResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemyBoss::AEnemyBoss()
{
	MaxHealth = 150.f;   // 임시값
	DetectRange = 1500.f;
	AttackRange = 900.f;
	AttackDamage = 15.f;
	StrongDamageRatio = 0.15f;   // 체력이 많아 일반 몹 기준으로는 Strong!이 안 뜸
	WeakDamageRatio = 0.05f;
	ProjectileClass = AEnemyProjectile::StaticClass();

	WeakPoint = CreateDefaultSubobject<USphereComponent>(TEXT("WeakPoint"));
	WeakPoint->SetupAttachment(RootComponent);
	WeakPoint->InitSphereRadius(35.f);
	WeakPoint->SetRelativeLocation(FVector(0.f, 0.f, 105.f));   // 머리 위로 튀어나오게
	WeakPoint->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	WeakPoint->SetCollisionResponseToAllChannels(ECR_Ignore);
	WeakPoint->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);   // 플레이어 마법 발사체만 막음
}

void AEnemyBoss::BeginWindup()
{
	if (IsPlayerInRange(SlamRadius))
	{
		CurrentAttack = EBossAttack::Slam;
	}
	else if (Phase == EBossPhase::Phase2 && bChargeNext && !HasStatus(EEnemyStatus::Root))
	{
		CurrentAttack = EBossAttack::Charge;
		bChargeNext = false;
	}
	else
	{
		CurrentAttack = EBossAttack::Volley;
		bChargeNext = true;
	}
	OnAttackSelected(CurrentAttack);
}

void AEnemyBoss::PerformAttack()
{
	switch (CurrentAttack)
	{
	case EBossAttack::Slam:
	{
		const float Delay = FMath::Max(SlamHitDelay, 0.01f);
		const float Duration = FMath::Max(SlamDuration, Delay + 0.01f);
		GetWorldTimerManager().SetTimer(SlamHitTimer, this, &AEnemyBoss::DoSlamHit, Delay, false);
		GetWorldTimerManager().SetTimer(SlamEndTimer, this, &AEnemyBoss::FinishAttack, Duration, false);
		break;
	}
	case EBossAttack::Volley:
	{
		const int32 Count = VolleyCount + (Phase == EBossPhase::Phase2 ? 2 : 0);
		for (int32 i = 0; i < Count; ++i)
		{
			FireProjectile(ProjectileClass, 80.f, (i - (Count - 1) * 0.5f) * VolleyAngleStep);
		}
		FinishAttack();
		break;
	}
	case EBossAttack::Charge:
		bHitThisCharge = false;
		ChargeDir = (GetPlayerTargetLocation() - GetActorLocation()).GetSafeNormal2D();   // 방향은 시작 순간 고정
		if (ChargeDir.IsNearlyZero())
		{
			ChargeDir = GetActorForwardVector();
		}
		SetActorRotation(FRotator(0.f, ChargeDir.Rotation().Yaw, 0.f));
		break;
	}
}

void AEnemyBoss::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (State != EEnemyState::Attacking || CurrentAttack != EBossAttack::Charge)
	{
		return;
	}
	FHitResult Hit;
	AddActorWorldOffset(ChargeDir * ChargeSpeed * GetSpeedMultiplier() * DeltaTime, true, &Hit);

	if (!bHitThisCharge && Hit.bBlockingHit && IsValid(PlayerPawn) && Hit.GetActor() == PlayerPawn.Get())
	{
		bHitThisCharge = true;
		UGameplayStatics::ApplyDamage(PlayerPawn, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
	if (Hit.bBlockingHit || StateTime >= ChargeDuration)
	{
		FinishAttack();
	}
}

void AEnemyBoss::DoSlamHit()
{
	if (State == EEnemyState::Attacking && IsPlayerInRange(SlamRadius))
	{
		UGameplayStatics::ApplyDamage(PlayerPawn, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
}

void AEnemyBoss::CancelAttack()
{
	GetWorldTimerManager().ClearTimer(SlamHitTimer);
	GetWorldTimerManager().ClearTimer(SlamEndTimer);
}

float AEnemyBoss::GetDamageMultiplier(FDamageEvent const& DamageEvent) const
{
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamage = static_cast<const FPointDamageEvent&>(DamageEvent);
		if (PointDamage.HitInfo.GetComponent() == WeakPoint.Get())
		{
			return WeakPointMultiplier;
		}
	}
	return 1.f;
}

float AEnemyBoss::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
                             AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (Phase == EBossPhase::Phase1 && Health > 0.f && Health <= MaxHealth * Phase2HealthRatio)
	{
		Phase = EBossPhase::Phase2;
		CooldownMin *= Phase2CooldownScale;
		CooldownMax *= Phase2CooldownScale;
		OnPhaseChanged(Phase);
	}
	return Applied;
}
