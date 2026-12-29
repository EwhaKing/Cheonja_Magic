#include "PlayerHealthComponent.h"
#include "GameFramework/Actor.h"

UPlayerHealthComponent::UPlayerHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPlayerHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetHealth();
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UPlayerHealthComponent::HandleDamage);
}

void UPlayerHealthComponent::HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
                                          AController* InstigatedBy, AActor* DamageCauser)
{
	if (IsDead() || Damage <= 0.f)
	{
		return;
	}
	Health = FMath::Max(Health - Damage, 0.f);
	OnHealthChanged.Broadcast(Health, MaxHealth);
	if (IsDead())
	{
		OnDied.Broadcast();
	}
}

void UPlayerHealthComponent::Heal(float Amount)
{
	if (IsDead() || Amount <= 0.f)
	{
		return;
	}
	Health = FMath::Min(Health + Amount, MaxHealth);
	OnHealthChanged.Broadcast(Health, MaxHealth);
}

void UPlayerHealthComponent::ResetHealth()
{
	Health = MaxHealth;
	OnHealthChanged.Broadcast(Health, MaxHealth);
}
