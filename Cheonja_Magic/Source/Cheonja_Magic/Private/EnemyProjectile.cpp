#include "EnemyProjectile.h"
#include "EnemyBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "UObject/ConstructorHelpers.h"

AEnemyProjectile::AEnemyProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(15.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));          // 벽에 막힘
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);      // 몬스터 몸은 통과
	Collision->SetGenerateOverlapEvents(true);                           // 반사된 뒤 몬스터 판정용
	RootComponent = Collision;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRelativeScale3D(FVector(0.3f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sphere.Succeeded())
	{
		Visual->SetStaticMesh(Sphere.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 1200.f;
	Movement->MaxSpeed = 1200.f;
	Movement->ProjectileGravityScale = 0.f;   // 직선 비행
	Movement->bRotationFollowsVelocity = true;

	InitialLifeSpan = 5.f;  // 아무것도 못 맞혀도 5초 뒤 소멸
}

void AEnemyProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* MyOwner = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(MyOwner, true);
	}
	Movement->OnProjectileStop.AddDynamic(this, &AEnemyProjectile::HandleStop);
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AEnemyProjectile::HandleOverlap);
}

void AEnemyProjectile::InitProjectile(float InDamage, AActor* InTargetActor, USceneComponent* InTargetPoint)
{
	Damage = InDamage;
	TargetActor = InTargetActor;
	TargetPoint = InTargetPoint;
}

void AEnemyProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bReflected || !IsValid(TargetActor) || !IsValid(TargetPoint))
	{
		return;
	}
	// VR 폰은 충돌체가 없는 경우가 많아, 충돌 대신 머리와의 거리로 판정.
	if (FVector::DistSquared(GetActorLocation(), TargetPoint->GetComponentLocation()) <= FMath::Square(HitRadius))
	{
		UGameplayStatics::ApplyDamage(TargetActor, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
		Destroy();
	}
}

bool AEnemyProjectile::Reflect(APawn* Reflector)
{
	if (bReflected)
	{
		return false;
	}
	bReflected = true;

	AActor* Shooter = GetOwner();
	const float Speed = Movement->Velocity.Size();
	FVector Direction = -Movement->Velocity.GetSafeNormal();
	if (IsValid(Shooter))
	{
		Collision->IgnoreActorWhenMoving(Shooter, false);   // 이제 쏜 몬스터도 맞을 수 있게
		Direction = (Shooter->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	}
	SetOwner(Reflector);
	SetInstigator(Reflector);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Movement->Velocity = Direction * Speed;
	SetLifeSpan(5.f);
	return true;
}

void AEnemyProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                     int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AEnemyBase* Enemy = Cast<AEnemyBase>(OtherActor);
	if (!bReflected || !Enemy || IsActorBeingDestroyed())
	{
		return;
	}
	UGameplayStatics::ApplyDamage(Enemy, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
	Destroy();
}

void AEnemyProjectile::HandleStop(const FHitResult& ImpactResult)
{
	Destroy();
}
