#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DamageTextActor.generated.h"

class UTextRenderComponent;

// 맞은 몬스터 위에 떠오르는 Strong! / Weak! 글자. 1초 뒤 사라진다.
UCLASS()
class CHEONJA_MAGIC_API ADamageTextActor : public AActor
{
	GENERATED_BODY()

public:
	ADamageTextActor();

	virtual void Tick(float DeltaTime) override;

	void SetMessage(const FText& Message, const FColor& Color);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UTextRenderComponent> Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	float RiseSpeed = 60.f;   // cm/s
};
