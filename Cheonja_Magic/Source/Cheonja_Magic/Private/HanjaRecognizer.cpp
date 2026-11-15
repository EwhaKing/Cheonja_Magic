
#include "HanjaRecognizer.h"

namespace
{
    // 한 번의 획 불일치에 대한 감점
    constexpr float PenaltyPerMismatch = 10.0f;

    // 평균 좌표 거리가 이 값 이상이면
    // 이미지 유사도는 0점에 가까워짐
    constexpr float DistanceScale = 0.35f;
}

//==========================================
//<HanjaRecognizer> 한자 인식 알고리즘
//입력 좌표와 정답 좌표의 크기 및 위치를 정규화한다.
//두 좌표 집합의 거리를 계산해 이미지 유사도를 구한다.
//StrokeOrder를 비교해서 감점한다.
// Chamfer Distance 사용.
// =========================================





// ==========================================
// 1. 좌표 정규화
// ==========================================

TArray<FVector2D> UHanjaRecognizer::NormalizePoints(
    const TArray<FVector2D>& Points
)
{
    TArray<FVector2D> Normalized;

    if (Points.Num() == 0)
    {
        return Normalized;
    }

    FVector2D MinPoint(
        TNumericLimits<double>::Max(),
        TNumericLimits<double>::Max()
    );

    FVector2D MaxPoint(
        TNumericLimits<double>::Lowest(),
        TNumericLimits<double>::Lowest()
    );

    // Bounding Box 계산
    for (const FVector2D& Point : Points)
    {
        MinPoint.X = FMath::Min(MinPoint.X, Point.X);
        MinPoint.Y = FMath::Min(MinPoint.Y, Point.Y);

        MaxPoint.X = FMath::Max(MaxPoint.X, Point.X);
        MaxPoint.Y = FMath::Max(MaxPoint.Y, Point.Y);
    }

    const FVector2D Size = MaxPoint - MinPoint;

    const double MaxDimension = FMath::Max(
        Size.X,
        Size.Y
    );

    // 모든 점이 동일한 위치인 경우
    if (MaxDimension < 0.0001)
    {
        Normalized.Init(
            FVector2D(0.5, 0.5),
            Points.Num()
        );

        return Normalized;
    }

    // 가로세로 비율 유지
    const double Scale = 1.0 / MaxDimension;

    const FVector2D Offset(
        (1.0 - Size.X * Scale) * 0.5,
        (1.0 - Size.Y * Scale) * 0.5
    );

    // 0~1 범위로 변환
    for (const FVector2D& Point : Points)
    {
        const FVector2D Converted(
            Offset.X + (Point.X - MinPoint.X) * Scale,
            Offset.Y + (Point.Y - MinPoint.Y) * Scale
        );

        Normalized.Add(Converted);
    }

    return Normalized;
}


// ==========================================
// 2. 전체 이미지 거리 비교
// ==========================================

float UHanjaRecognizer::CompareImage(
    const TArray<FVector2D>& InputPoints,
    const TArray<FVector2D>& TargetPoints
)
{
    if (InputPoints.Num() == 0 ||
        TargetPoints.Num() == 0)
    {
        return 0.0f;
    }

    // 양쪽 좌표 정규화
    const TArray<FVector2D> A =
        NormalizePoints(InputPoints);

    const TArray<FVector2D> B =
        NormalizePoints(TargetPoints);

    // A -> B 방향의 평균 최소 거리
    double DistanceAB = 0.0;

    for (const FVector2D& PointA : A)
    {
        double MinDistance =
            TNumericLimits<double>::Max();

        for (const FVector2D& PointB : B)
        {
            const double Distance =
                FVector2D::Distance(PointA, PointB);

            MinDistance = FMath::Min(
                MinDistance,
                Distance
            );
        }

        DistanceAB += MinDistance;
    }

    DistanceAB /= A.Num();


    // B -> A 방향의 평균 최소 거리
    double DistanceBA = 0.0;

    for (const FVector2D& PointB : B)
    {
        double MinDistance =
            TNumericLimits<double>::Max();

        for (const FVector2D& PointA : A)
        {
            const double Distance =
                FVector2D::Distance(PointB, PointA);

            MinDistance = FMath::Min(
                MinDistance,
                Distance
            );
        }

        DistanceBA += MinDistance;
    }

    DistanceBA /= B.Num();


    // 양방향 평균 거리
    const double AverageDistance =
        (DistanceAB + DistanceBA) * 0.5;

    // 거리가 작을수록 높은 점수
    const float Similarity = FMath::Clamp(
        1.0f - static_cast<float>(
            AverageDistance / DistanceScale
            ),
        0.0f,
        1.0f
    );

    return Similarity;
}


// ==========================================
// 3. 획 종류 비교
// ==========================================

float UHanjaRecognizer::CalculatePenalty(
    const TArray<int32>& InputTypes,
    const TArray<int32>& TargetTypes
)
{
    TMap<int32, int32> InputCounts;
    TMap<int32, int32> TargetCounts;

    // 입력 획 종류별 개수 계산
    for (int32 Type : InputTypes)
    {
        InputCounts.FindOrAdd(Type)++;
    }

    // 정답 획 종류별 개수 계산
    for (int32 Type : TargetTypes)
    {
        TargetCounts.FindOrAdd(Type)++;
    }

    // 종류별로 일치하는 획 개수 계산
    int32 MatchedCount = 0;

    for (const auto& Pair : TargetCounts)
    {
        const int32* InputCount = InputCounts.Find(Pair.Key);

        if (InputCount)
        {
            MatchedCount += FMath::Min(*InputCount, Pair.Value);
        }
    }

    // 일치하지 않는 획의 수
    const int32 MismatchCount =
        FMath::Max(InputTypes.Num(), TargetTypes.Num())
        - MatchedCount;

    return MismatchCount * 10.0f;
}


// ==========================================
// 4. 최종 한자 인식
// ==========================================

FHanjaRecognitionResult UHanjaRecognizer::RecognizeHanja
(
    const TArray<FVector2D>& TotalStrokePoints,
    const TArray<int32>& StrokeOrder,
    const TArray<FHanjaTemplate>& Templates
)
{
    //DEBUG용
    UE_LOG(LogTemp, Warning, TEXT("[Recognize v2] Points=%d Order=%d Templates=%d"),
        TotalStrokePoints.Num(), StrokeOrder.Num(), Templates.Num());


    FHanjaRecognitionResult BestResult;

    if (TotalStrokePoints.Num() == 0 ||
        Templates.Num() == 0)
    {
        return BestResult;
    }

    float BestScore = -1.0f;

    // 모든 한자 템플릿 비교
    for (const FHanjaTemplate& Template : Templates)
    {
        // 해당 한자의 모든 샘플 비교
        for (const FHanjaSample& Sample : Template.Samples)
        {
            if (Sample.Points.Num() == 0)
            {
                continue;
            }

            // 1. 전체 이미지 유사도
            const float ImageScore = CompareImage(
                TotalStrokePoints,
                Sample.Points
            );

            // 2. 획 정보 불일치 감점
            const float Penalty = CalculatePenalty(
                StrokeOrder,
                Sample.StrokeOrder
            );

            // 3. 최종 점수 계산
            const float FinalScore = FMath::Clamp(
                ImageScore * 100.0f - Penalty,
                0.0f,
                100.0f
            );

            // 4. 최고 점수 갱신
            if (FinalScore > BestScore)
            {
                BestScore = FinalScore;

                BestResult.CharacterId =
                    Template.CharacterId;

                BestResult.CharacterName =
                    Template.CharacterName;

                BestResult.ImageSimilarity =
                    ImageScore * 100.0f;

                BestResult.Penalty =
                    Penalty;

                BestResult.Confidence =
                    FinalScore;

                BestResult.bRecognized = true;
            }
        }
    }
    //debug 용
    UE_LOG(LogTemp, Warning, TEXT("[Recognize v2] Result Id=%d Conf=%.1f Img=%.1f Pen=%.1f"),
        BestResult.CharacterId, BestResult.Confidence,
        BestResult.ImageSimilarity, BestResult.Penalty);

    return BestResult;
}
