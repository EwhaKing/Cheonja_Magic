#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HanjaMagicData.h"
#include "HanjaMagicBase.generated.h"

// 모든 한자마법 블루프린트의 부모. 자식 BP에서 ActivateMagic을 재정의한다.
// 마법이 끝나면 자식 BP가 스스로 Destroy 하거나 Initial Life Span을 지정해야 한다.
UCLASS(Abstract, Blueprintable)
class CHEONJA_MAGIC_API AHanjaMagicBase : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Hanja")
	void ActivateMagic(int32 HanjaID, const FMagicContext& Context);
};
