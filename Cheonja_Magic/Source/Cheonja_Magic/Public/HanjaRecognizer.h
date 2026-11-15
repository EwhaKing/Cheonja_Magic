
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HanjaData.h"
#include "HanjaRecognizer.generated.h"

//입력: TotalStrokePoints: 한자 전체 좌표, StrokeOrder: 사용자가 그린 획의 종류와 순서

UCLASS()
class CHEONJA_MAGIC_API UHanjaRecognizer : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, Category = "Hanja")
    static FHanjaRecognitionResult RecognizeHanja(
        const TArray<FVector2D>& TotalStrokePoints,
        const TArray<int32>& StrokeOrder,
        const TArray<FHanjaTemplate>& Templates
    );

private:

    // 전체 이미지 좌표 비교
    static float CompareImage(
        const TArray<FVector2D>& InputPoints,
        const TArray<FVector2D>& TargetPoints
    );

    // 좌표 정규화
    static TArray<FVector2D> NormalizePoints(
        const TArray<FVector2D>& Points
    );

    // 획 종류 및 순서 불일치 감점
    static float CalculatePenalty(
        const TArray<int32>& InputOrder,
        const TArray<int32>& TargetOrder
    );
};
