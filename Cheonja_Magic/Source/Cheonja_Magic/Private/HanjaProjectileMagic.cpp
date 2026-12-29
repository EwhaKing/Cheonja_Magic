#include "HanjaProjectileMagic.h"
#include "EnemyBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AHanjaProjectileMagic::AHanjaProjectileMagic()
{
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = Collision;

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetRelativeScale3D(FVector(0.24f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sphere.Succeeded())
	{
		Visual->SetStaticMesh(Sphere.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 3000.f;
	Movement->MaxSpeed = 3000.f;
	Movement->ProjectileGravityScale = 0.f;

	InitialLifeSpan = 5.f;
}

void AHanjaProjectileMagic::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Caster = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(Caster, true);
	}
	Movement->OnProjectileStop.AddDynamic(this, &AHanjaProjectileMagic::HandleStop);
}

void AHanjaProjectileMagic::HandleStop(const FHitResult& ImpactResult)
{
	OnImpact(ImpactResult);
	if (AActor* HitActor = ImpactResult.GetActor())
	{
		// 맞은 부위(보스 약점 등)를 전달하기 위해 PointDamage 사용.
		UGameplayStatics::ApplyPointDamage(HitActor, Damage, GetActorForwardVector(), ImpactResult,
			GetInstigatorController(), this, UDamageType::StaticClass());
		if (AEnemyBase* Enemy = Cast<AEnemyBase>(HitActor))
		{
			Enemy->ApplyDamageOverTime(BurnDamagePerSecond, BurnDuration, GetInstigatorController());
		}
	}
	Destroy();
}
