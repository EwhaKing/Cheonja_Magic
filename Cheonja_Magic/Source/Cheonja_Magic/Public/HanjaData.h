
#pragma once

#include "CoreMinimal.h"
#include "HanjaData.generated.h"

// 획 종류
// 숫자는 StrokeOrder에 저장되는 실제 Index
UENUM(BlueprintType)
enum class ERecognizedStrokeType : uint8
{
    // 8방향
    HorizontalRight = 0,       // 오른쪽
    DiagonalDownRight = 1,     // 오른쪽 아래
    VerticalDown = 2,          // 아래
    DiagonalDownLeft = 3,      // 왼쪽 아래
    HorizontalLeft = 4,        // 왼쪽
    DiagonalUpLeft = 5,        // 왼쪽 위
    VerticalUp = 6,            // 위
    DiagonalUpRight = 7,       // 오른쪽 위

    // 특수 형태
    Corner = 8,
    Closed = 9,
    Unknown = 10
};


// LineRecognizer 결과
USTRUCT(BlueprintType)
struct FLineRecognitionResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    ERecognizedStrokeType StrokeType = ERecognizedStrokeType::Unknown;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    int32 StrokeIndex = 7;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    FVector2D StartPoint = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    FVector2D EndPoint = FVector2D::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    float Length = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    float Confidence = 0.0f;
};


// 한자 샘플 하나
USTRUCT(BlueprintType)
struct FHanjaSample   //JSON샘플도 이 구조체에 맞춰서 저장됨
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    int32 SampleId = 0;

    // 한자 전체 좌표
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    TArray<FVector2D> Points;

    // 해당 샘플의 정답 획 순서
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    TArray<int32> StrokeOrder;
};


// 한자 템플릿
USTRUCT(BlueprintType)
struct FHanjaTemplate
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    int32 CharacterId = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    FString CharacterName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hanja")
    TArray<FHanjaSample> Samples;
};


// 한자 인식 결과
USTRUCT(BlueprintType)
struct FHanjaRecognitionResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    int32 CharacterId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    FString CharacterName;

    // 최종 점수 (0~100)
    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    float Confidence = 0.0f;

    // 이미지 유사도 점수 (0~100)
    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    float ImageSimilarity = 0.0f;

    // 획 불일치로 인한 감점
    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    float Penalty = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hanja")
    bool bRecognized = false;
};
