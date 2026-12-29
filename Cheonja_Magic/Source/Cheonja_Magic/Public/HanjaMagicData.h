#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Templates/SubclassOf.h"
#include "HanjaMagicData.generated.h"

class AActor;
class AHanjaMagicBase;
class UTexture2D;

// 한자마법 데이터 테이블의 한 줄. 행 이름(Row Name)이 곧 한자 ID다. 예: 火 = "1"
USTRUCT(BlueprintType)
struct CHEONJA_MAGIC_API FHanjaMagicData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja")
	FText Character;      // 火

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja")
	FText Reading;        // 불 화

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja")
	FText MagicType;      // 공격 · 발사체

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja", meta = (MultiLine = true))
	FText Description;    // 인벤토리 우측 상단 설명

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja")
	TObjectPtr<UTexture2D> Icon = nullptr;

	// 발사할 때 생성할 마법 블루프린트(BP_Fire 등).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja")
	TSubclassOf<AHanjaMagicBase> MagicClass;

	// 한 번 그리는 데 성공했을 때 얻는 총알 수.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanja", meta = (ClampMin = "1"))
	int32 BulletsPerDraw = 6;
};

// 마법을 발동할 때 넘겨주는 상황 정보.
USTRUCT(BlueprintType)
struct CHEONJA_MAGIC_API FMagicContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Hanja")
	TObjectPtr<AActor> Caster = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Hanja")
	FVector SpawnLocation = FVector::ZeroVector;    // 총구 위치

	UPROPERTY(BlueprintReadWrite, Category = "Hanja")
	FVector AimDirection = FVector::ForwardVector;  // 총구에서 조준점을 향하는 방향

	UPROPERTY(BlueprintReadWrite, Category = "Hanja")
	FVector TargetLocation = FVector::ZeroVector;   // 조준점(아무것도 안 맞으면 최대 사거리 지점)

	UPROPERTY(BlueprintReadWrite, Category = "Hanja")
	TObjectPtr<AActor> TargetActor = nullptr;       // 조준점에 있는 액터(없을 수 있음)
};
