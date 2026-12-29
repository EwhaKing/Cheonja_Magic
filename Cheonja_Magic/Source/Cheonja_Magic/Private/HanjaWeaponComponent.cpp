#include "HanjaWeaponComponent.h"
#include "HanjaInventoryComponent.h"
#include "HanjaMagicBase.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

UHanjaWeaponComponent::UHanjaWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHanjaWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	Inventory = GetOwner()->FindComponentByClass<UHanjaInventoryComponent>();
	if (!Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("HanjaWeapon: 같은 액터에 HanjaInventoryComponent가 필요합니다."));
		return;
	}
	Inventory->OnQuickSlotsChanged.AddDynamic(this, &UHanjaWeaponComponent::HandleQuickSlotsChanged);
	Inventory->OnInventoryChanged.AddDynamic(this, &UHanjaWeaponComponent::HandleInventoryChanged);
	EquipCurrentSlot();   // 인벤토리가 먼저 시작돼 슬롯이 이미 채워진 경우
}

bool UHanjaWeaponComponent::Fire()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Inventory || bReloading || Now - LastFireTime < FireInterval)
	{
		return false;
	}
	LastFireTime = Now;

	if (LoadedRounds <= 0)
	{
		OnDryFire.Broadcast();
		return false;
	}

	const int32 FiredHanjaID = LoadedHanjaID;   // 마법 BP가 슬롯을 바꾸더라도 안전하도록 보관
	--LoadedRounds;
	MakeHanja(FiredHanjaID, BuildContext());
	OnFired.Broadcast(FiredHanjaID);
	BroadcastAmmo();
	return true;
}

bool UHanjaWeaponComponent::Reload()
{
	if (!Inventory || bReloading || LoadedRounds >= MaxRounds || Inventory->GetBulletCount(LoadedHanjaID) <= 0)
	{
		return false;
	}
	bReloading = true;
	// SetTimer는 시간이 0 이하면 타이머를 걸지 않으므로 최솟값 보정.
	const float Duration = FMath::Max(ReloadTime, 0.01f);
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &UHanjaWeaponComponent::FinishReload, Duration, false);
	OnReloadStarted.Broadcast(Duration);
	return true;
}

void UHanjaWeaponComponent::FinishReload()
{
	bReloading = false;
	LoadedRounds += Inventory->TakeBullets(LoadedHanjaID, MaxRounds - LoadedRounds);
	BroadcastAmmo();
	OnReloadEnded.Broadcast(true);
}

void UHanjaWeaponComponent::CancelReload()
{
	if (!bReloading)
	{
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	bReloading = false;
	OnReloadEnded.Broadcast(false);
}

void UHanjaWeaponComponent::SelectSlot(int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= UHanjaInventoryComponent::NumQuickSlots || SlotIndex == CurrentSlot)
	{
		return;
	}
	CurrentSlot = SlotIndex;
	OnSlotSelected.Broadcast(CurrentSlot);
	EquipCurrentSlot();
}

void UHanjaWeaponComponent::EquipCurrentSlot()
{
	if (!Inventory)
	{
		return;
	}
	const int32 NewHanjaID = Inventory->GetQuickSlotHanja(CurrentSlot);
	if (NewHanjaID == LoadedHanjaID)
	{
		return;
	}
	CancelReload();

	const int32 OldHanjaID = LoadedHanjaID;
	const int32 OldRounds = LoadedRounds;
	LoadedHanjaID = NewHanjaID;
	LoadedRounds = 0;
	Inventory->AddBullets(OldHanjaID, OldRounds);   // 남은 총알 반환(0발이면 무시됨)

	BroadcastAmmo();
	Reload();
}

void UHanjaWeaponComponent::HandleQuickSlotsChanged()
{
	EquipCurrentSlot();
}

void UHanjaWeaponComponent::HandleInventoryChanged()
{
	BroadcastAmmo();   // 예비 탄환 수가 바뀌었으므로 HUD 갱신
}

void UHanjaWeaponComponent::BroadcastAmmo()
{
	OnAmmoChanged.Broadcast(LoadedHanjaID, LoadedRounds, Inventory ? Inventory->GetBulletCount(LoadedHanjaID) : 0);
}

int32 UHanjaWeaponComponent::GetTotalRounds(int32 HanjaID) const
{
	const int32 Reserve = Inventory ? Inventory->GetBulletCount(HanjaID) : 0;
	return Reserve + (HanjaID == LoadedHanjaID ? LoadedRounds : 0);
}

void UHanjaWeaponComponent::SetMuzzle(USceneComponent* InMuzzle)
{
	Muzzle = InMuzzle;
}

FMagicContext UHanjaWeaponComponent::BuildContext() const
{
	AActor* Owner = GetOwner();
	FVector ViewLocation = Owner->GetActorLocation();
	FVector ViewDirection = Owner->GetActorForwardVector();

	const APawn* Pawn = Cast<APawn>(Owner);
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC)
	{
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		ViewDirection = ViewRotation.Vector();

		// 커서가 보이면 커서 위치로, 숨겨져 있으면 화면 중앙으로 조준.
		FVector MouseLocation;
		FVector MouseDirection;
		if (PC->bShowMouseCursor && PC->DeprojectMousePositionToWorld(MouseLocation, MouseDirection))
		{
			ViewLocation = MouseLocation;
			ViewDirection = MouseDirection;
		}
	}

	FMagicContext Context;
	Context.Caster = Owner;
	Context.TargetLocation = ViewLocation + ViewDirection * MaxAimDistance;

	FHitResult Hit;
	FCollisionQueryParams Params(FName(TEXT("HanjaAim")), false, Owner);
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, Context.TargetLocation, ECC_Visibility, Params))
	{
		Context.TargetLocation = Hit.ImpactPoint;
		Context.TargetActor = Hit.GetActor();
	}

	Context.SpawnLocation = IsValid(Muzzle) ? Muzzle->GetComponentLocation() : ViewLocation + ViewDirection * 50.f;
	Context.AimDirection = (Context.TargetLocation - Context.SpawnLocation).GetSafeNormal();
	if (FVector::DotProduct(Context.AimDirection, ViewDirection) <= 0.f)
	{
		Context.AimDirection = ViewDirection;   // 벽에 바짝 붙어 조준점이 총구 뒤에 있는 경우
	}
	return Context;
}

AHanjaMagicBase* UHanjaWeaponComponent::MakeHanja(int32 HanjaID, const FMagicContext& Context)
{
	FHanjaMagicData Data;
	if (!Inventory || !Inventory->GetMagicData(HanjaID, Data) || !Data.MagicClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("HanjaWeapon: 한자 ID %d의 MagicClass가 비어 있어 마법이 나가지 않습니다."), HanjaID);
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.Instigator = Cast<APawn>(GetOwner());
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AHanjaMagicBase* Magic = GetWorld()->SpawnActor<AHanjaMagicBase>(
		Data.MagicClass, Context.SpawnLocation, Context.AimDirection.Rotation(), Params);
	if (Magic)
	{
		Magic->ActivateMagic(HanjaID, Context);
	}
	return Magic;
}
