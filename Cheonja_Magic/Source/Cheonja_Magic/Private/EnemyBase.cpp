#include "EnemyBase.h"
#include "DamageTextActor.h"
#include "EnemyProjectile.h"
#include "Animation/AnimSequence.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"

AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;  // AI 컨트롤러 자동 빙의(이동 입력에 필요)
	bUseControllerRotationYaw = false;

	Placeholder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Placeholder"));
	Placeholder->SetupAttachment(RootComponent);
	Placeholder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Placeholder->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.7f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylinder.Succeeded())
	{
		Placeholder->SetStaticMesh(Cylinder.Object);
	}
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (PlayerPawn)
	{
		PlayerHead = PlayerPawn->FindComponentByClass<UCameraComponent>();
	}

	Placeholder->SetVisibility(!GetMesh()->GetSkeletalMeshAsset());

	if (const UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		BaseWalkSpeed = Move->MaxWalkSpeed;
		BaseFlySpeed = Move->MaxFlySpeed;
	}

	if (bFlying)
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Flying);
			Move->BrakingDecelerationFlying = 2048.f;  // 0이면 입력이 끊겨도 계속 미끄러짐
		}
	}

	SetState(EEnemyState::Idle);
}

void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (State == EEnemyState::Dead)
	{
		return;
	}

	UpdateStatus(DeltaTime);
	UpdateDamageOverTime(DeltaTime);
	if (State == EEnemyState::Dead || HasStatus(EEnemyStatus::Stop))
	{
		return;   // 지속 피해로 죽었거나 정지 상태
	}
	if (HasStatus(EEnemyStatus::Forget) && State != EEnemyState::Idle && State != EEnemyState::Attacking)
	{
		OnDetectionChanged(false);
		SetState(EEnemyState::Idle);
	}

	StateTime += DeltaTime;

	switch (State)
	{
	case EEnemyState::Idle:
		if (!HasStatus(EEnemyStatus::Forget) && IsPlayerInRange(DetectRange) && CanSeePlayer())
		{
			OnDetectionChanged(true);
			SetState(EEnemyState::Chasing);
		}
		break;

	case EEnemyState::Chasing:
		if (!IsPlayerInRange(DetectRange * 1.2f))  // 경계에서 깜빡임 방지용 여유
		{
			OnDetectionChanged(false);
			SetState(EEnemyState::Idle);
			break;
		}
		MoveTowardPlayer(DeltaTime);
		if (IsPlayerInRange(AttackRange) && CanSeePlayer())
		{
			SetState(EEnemyState::Windup);
			BeginWindup();
			OnWindupStarted();
		}
		break;

	case EEnemyState::Windup:
		FacePlayer(DeltaTime);  // 암시 동안 플레이어 쪽으로 몸을 돌림
		if (StateTime >= WindupTime)
		{
			SetState(EEnemyState::Attacking);
			OnAttackStarted();
			PerformAttack();
		}
		break;

	case EEnemyState::Attacking:
		break;  // 종료는 자식 클래스가 FinishAttack()으로 알려줌

	case EEnemyState::Cooldown:
		if (bApproachDuringCooldown)
		{
			MoveTowardPlayer(DeltaTime);
		}
		else
		{
			FacePlayer(DeltaTime);
		}
		if (StateTime >= CurrentCooldown)
		{
			SetState(EEnemyState::Chasing);
		}
		break;

	default:
		break;
	}
}

void AEnemyBase::PerformAttack()
{
	FinishAttack();  // 기본 구현: 아무것도 안 함
}

void AEnemyBase::FinishAttack()
{
	if (State != EEnemyState::Attacking)
	{
		return;
	}
	CurrentCooldown = FMath::RandRange(CooldownMin, CooldownMax);
	SetState(EEnemyState::Cooldown);
}

void AEnemyBase::SetState(EEnemyState NewState)
{
	State = NewState;
	StateTime = 0.f;
	PlayStateAnimation(NewState);
	OnStateChanged(NewState);
}

FVector AEnemyBase::GetPlayerTargetLocation() const
{
	if (IsValid(PlayerHead))
	{
		return PlayerHead->GetComponentLocation();
	}
	if (IsValid(PlayerPawn))
	{
		return PlayerPawn->GetActorLocation();
	}
	return GetActorLocation();
}

bool AEnemyBase::IsPlayerInRange(float Range) const
{
	if (!IsValid(PlayerPawn))
	{
		return false;
	}
	const FVector Mine = GetActorLocation();
	const FVector Theirs = GetPlayerTargetLocation();

	if (FMath::Abs(Theirs.Z - Mine.Z) > DetectHeight)
	{
		return false;
	}
	return FVector::DistSquaredXY(Mine, Theirs) <= FMath::Square(Range);  // 제곱근 생략(성능)
}

void AEnemyBase::MoveTowardPlayer(float DeltaTime)
{
	if (!IsValid(PlayerPawn))
	{
		return;
	}
	FVector ToPlayer = GetMoveGoal() - GetActorLocation();
	if (!bFlying)
	{
		ToPlayer.Z = 0.f;  // 지상몹은 수평으로만
	}
	if (ToPlayer.IsNearlyZero())
	{
		return;
	}
	if (!HasStatus(EEnemyStatus::Root))
	{
		AddMovementInput(ToPlayer.GetSafeNormal());
	}
	FacePlayer(DeltaTime);
}

void AEnemyBase::FacePlayer(float DeltaTime)
{
	if (!IsValid(PlayerPawn))
	{
		return;
	}
	const FVector ToPlayer = GetPlayerTargetLocation() - GetActorLocation();
	if (ToPlayer.IsNearlyZero())
	{
		return;
	}
	const FRotator Target(0.f, ToPlayer.Rotation().Yaw, 0.f);  // 좌우(Yaw)만 회전
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Target, DeltaTime, TurnSpeed));
}

float AEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
                             AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount * GetDamageMultiplier(DamageEvent), DamageEvent, EventInstigator, DamageCauser);

	if (State == EEnemyState::Dead || Applied <= 0.f)
	{
		return Applied;
	}

	Health = FMath::Max(Health - Applied, 0.f);
	if (!bApplyingDamageOverTime)
	{
		ShowDamageText(Applied);
	}
	OnDamaged(Applied, Health);

	if (Health <= 0.f)
	{
		CancelAttack();
		GetMesh()->bPauseAnims = false;   // 정지 상태로 죽어도 사망 동작은 재생
		SetState(EEnemyState::Dead);
		OnDeath();
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->StopMovementImmediately();
		}
		SetActorEnableCollision(false);
		SetLifeSpan(2.f);
	}
	return Applied;
}

// ================= 시야·이동 =================

bool AEnemyBase::CanSeePlayer() const
{
	if (!bRequireLineOfSight)
	{
		return true;
	}
	if (!IsValid(PlayerPawn))
	{
		return false;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(FName(TEXT("EnemySight")), false, this);
	Params.AddIgnoredActor(PlayerPawn.Get());
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), GetPlayerTargetLocation(), ECC_Visibility, Params);
}

FVector AEnemyBase::GetMoveGoal()
{
	const FVector PlayerLocation = GetPlayerTargetLocation();
	if (bFlying || !bUsePathfinding)
	{
		return PlayerLocation;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const bool bReached = bHasPathPoint && FVector::DistSquaredXY(GetActorLocation(), PathPoint) < FMath::Square(40.f);
	if (Now >= NextPathTime || bReached)
	{
		NextPathTime = Now + 0.3;   // 매 프레임 길을 찾지 않도록(성능)
		bHasPathPoint = false;
		if (const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, GetActorLocation(), PlayerLocation, this))
		{
			// 0번은 현재 위치. 이미 도착한 지점은 건너뜀.
			for (int32 i = 1; i < Path->PathPoints.Num(); ++i)
			{
				if (FVector::DistSquaredXY(GetActorLocation(), Path->PathPoints[i]) >= FMath::Square(40.f))
				{
					PathPoint = Path->PathPoints[i];
					bHasPathPoint = true;
					break;
				}
			}
		}
	}
	return bHasPathPoint ? PathPoint : PlayerLocation;
}

AEnemyProjectile* AEnemyBase::FireProjectile(TSubclassOf<AEnemyProjectile> InClass, float ForwardOffset, float YawOffset)
{
	if (!InClass || !IsValid(PlayerPawn))
	{
		return nullptr;
	}
	const FVector Muzzle = GetActorLocation() + GetActorForwardVector() * ForwardOffset;
	FRotator Aim = (GetPlayerTargetLocation() - Muzzle).Rotation();
	Aim.Yaw += YawOffset;

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AEnemyProjectile* Projectile = GetWorld()->SpawnActor<AEnemyProjectile>(InClass, Muzzle, Aim, Params);
	if (Projectile)
	{
		USceneComponent* TargetPoint = IsValid(PlayerHead) ? PlayerHead.Get() : PlayerPawn->GetRootComponent();
		Projectile->InitProjectile(AttackDamage, PlayerPawn, TargetPoint);
	}
	return Projectile;
}

// ================= 상태이상 =================

void AEnemyBase::ApplyStatus(EEnemyStatus Status, float Duration)
{
	if (State == EEnemyState::Dead || Duration <= 0.f)
	{
		return;
	}
	const bool bWasActive = HasStatus(Status);
	float& Remaining = StatusTime[static_cast<int32>(Status)];
	Remaining = FMath::Max(Remaining, Duration);
	if (bWasActive)
	{
		return;
	}

	if (Status == EEnemyStatus::Stop)
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->StopMovementImmediately();
		}
		if (State == EEnemyState::Windup || State == EEnemyState::Attacking)
		{
			CancelAttack();
			CurrentCooldown = CooldownMin;
			SetState(EEnemyState::Cooldown);   // 준비하던 공격은 취소
		}
		GetMesh()->bPauseAnims = true;
	}
	OnStatusChanged(Status, true);
}

bool AEnemyBase::HasStatus(EEnemyStatus Status) const
{
	return StatusTime[static_cast<int32>(Status)] > 0.f;
}

float AEnemyBase::GetSpeedMultiplier() const
{
	if (HasStatus(EEnemyStatus::Root))
	{
		return 0.f;
	}
	return HasStatus(EEnemyStatus::Slow) ? SlowSpeedMultiplier : 1.f;
}

void AEnemyBase::UpdateStatus(float DeltaTime)
{
	for (int32 i = 0; i < NumStatuses; ++i)
	{
		if (StatusTime[i] <= 0.f)
		{
			continue;
		}
		StatusTime[i] -= DeltaTime;
		if (StatusTime[i] <= 0.f)
		{
			const EEnemyStatus Ended = static_cast<EEnemyStatus>(i);
			if (Ended == EEnemyStatus::Stop)
			{
				GetMesh()->bPauseAnims = false;
			}
			OnStatusChanged(Ended, false);
		}
	}

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		const float Multiplier = HasStatus(EEnemyStatus::Slow) ? SlowSpeedMultiplier : 1.f;
		Move->MaxWalkSpeed = BaseWalkSpeed * Multiplier;
		Move->MaxFlySpeed = BaseFlySpeed * Multiplier;
	}
}

void AEnemyBase::ApplyDamageOverTime(float DamagePerSecond, float Duration, AController* Source)
{
	if (State == EEnemyState::Dead || DamagePerSecond <= 0.f || Duration <= 0.f)
	{
		return;
	}
	FEnemyDamageOverTime Effect;
	Effect.DamagePerSecond = DamagePerSecond;
	Effect.RemainingTime = Duration;
	Effect.Source = Source;
	DamageOverTimes.Add(Effect);
}

void AEnemyBase::UpdateDamageOverTime(float DeltaTime)
{
	if (DamageOverTimes.Num() == 0)
	{
		DamageOverTimeTimer = 0.f;
		return;
	}
	const float Interval = 0.5f;   // 0.5초마다 한 번씩 피해
	DamageOverTimeTimer += DeltaTime;
	if (DamageOverTimeTimer < Interval)
	{
		return;
	}
	DamageOverTimeTimer -= Interval;

	bApplyingDamageOverTime = true;
	for (int32 i = DamageOverTimes.Num() - 1; i >= 0 && State != EEnemyState::Dead; --i)
	{
		const FEnemyDamageOverTime Effect = DamageOverTimes[i];   // 피해 처리 중 배열이 바뀌어도 안전하도록 복사
		if (Effect.RemainingTime <= Interval)
		{
			DamageOverTimes.RemoveAt(i);
		}
		else
		{
			DamageOverTimes[i].RemainingTime -= Interval;
		}
		const float Damage = Effect.DamagePerSecond * FMath::Min(Interval, Effect.RemainingTime);
		UGameplayStatics::ApplyDamage(this, Damage, Effect.Source.Get(), nullptr, UDamageType::StaticClass());
	}
	bApplyingDamageOverTime = false;
}

void AEnemyBase::PushFrom(FVector Origin, float Strength)
{
	Launch((GetActorLocation() - Origin).GetSafeNormal2D() * Strength);
}

void AEnemyBase::PullTo(FVector Destination, float Strength)
{
	Launch((Destination - GetActorLocation()).GetSafeNormal2D() * Strength);
}

void AEnemyBase::Launch(const FVector& LaunchVelocity)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (State == EEnemyState::Dead || !Move)
	{
		return;
	}
	if (bFlying)
	{
		Move->Velocity = LaunchVelocity;   // LaunchCharacter는 낙하 상태로 바꿔서 비행 몹이 떨어짐
	}
	else
	{
		LaunchCharacter(LaunchVelocity + FVector(0.f, 0.f, 200.f), true, true);   // 살짝 띄워 바닥 마찰을 피함
	}
}

// ================= 표시 =================

void AEnemyBase::PlayStateAnimation(EEnemyState NewState)
{
	UAnimSequence* Anim = IdleAnim;
	bool bLoop = true;
	switch (NewState)
	{
	case EEnemyState::Chasing:
		Anim = WalkAnim;
		break;
	case EEnemyState::Cooldown:
		Anim = bApproachDuringCooldown ? WalkAnim : IdleAnim;
		break;
	case EEnemyState::Attacking:
		Anim = AttackAnim;
		bLoop = false;
		break;
	case EEnemyState::Dead:
		Anim = DeathAnim;
		bLoop = false;
		break;
	default:
		break;
	}
	if (!Anim && NewState != EEnemyState::Dead)
	{
		Anim = IdleAnim;   // 아직 없는 동작은 대기 동작으로 대신함
		bLoop = true;
	}
	if (Anim)
	{
		GetMesh()->PlayAnimation(Anim, bLoop);
	}
}

void AEnemyBase::ShowDamageText(float Damage)
{
	const bool bStrong = Damage >= MaxHealth * StrongDamageRatio;
	if (!bStrong && Damage > MaxHealth * WeakDamageRatio)
	{
		return;
	}
	const FVector Location = GetActorLocation() + FVector(0.f, 0.f, 110.f);
	if (ADamageTextActor* Popup = GetWorld()->SpawnActor<ADamageTextActor>(ADamageTextActor::StaticClass(), Location, FRotator::ZeroRotator))
	{
		Popup->SetMessage(FText::FromString(bStrong ? TEXT("Strong!") : TEXT("Weak!")), bStrong ? FColor::Red : FColor::Silver);
	}
}
