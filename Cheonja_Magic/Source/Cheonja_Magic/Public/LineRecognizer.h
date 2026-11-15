
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HanjaData.h"
#include "LineRecognizer.generated.h"

//입력: StrokePoints: 획 단위 좌표.
//출력: StrokeType: 획 종류, StrokeIndex: 획 종류에 따른 Index,


UCLASS()
class CHEONJA_MAGIC_API ULineRecognizer : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    // 하나의 획을 입력받아 종류를 판별
    UFUNCTION(BlueprintCallable, Category = "Hanja")
    static FLineRecognitionResult Recognize(
        const TArray<FVector2D>& StrokePoints,
        float DotLengthThreshold = 10.0f
    );
};
