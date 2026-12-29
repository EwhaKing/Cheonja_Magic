#include "EnemyRanged.h"
#include "EnemyProjectile.h"

AEnemyRanged::AEnemyRanged()
{
	MaxHealth = 15.f;
	DetectRange = 750.f;               // 기획서: 다른 몹의 1.5배
	AttackRange = 700.f;               // 멀리서 멈춰서 쏨
	AttackDamage = 10.f;
	bFlying = true;
	bApproachDuringCooldown = false;
	ProjectileClass = AEnemyProjectile::StaticClass();   // BP에서 교체 가능
}

void AEnemyRanged::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (State == EEnemyState::Dead || HasStatus(EEnemyStatus::Stop) || BobAmplitude <= 0.f)
	{
		return;
	}
	// 사인파 위치의 "이번 프레임 변화량"만큼만 이동 → 누적 오차 없이 둥둥.
	const float W = UE_TWO_PI * BobFrequency;
	const float Prev = FMath::Sin(BobTime * W);
	BobTime += DeltaTime;
	const float Now = FMath::Sin(BobTime * W);
	AddActorWorldOffset(FVector(0.f, 0.f, BobAmplitude * (Now - Prev)));
}

void AEnemyRanged::PerformAttack()
{
	FireProjectile(ProjectileClass, MuzzleForwardOffset);
	FinishAttack();  // 발사는 즉발
}
