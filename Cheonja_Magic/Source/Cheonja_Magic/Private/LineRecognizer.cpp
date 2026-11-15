
#include "LineRecognizer.h"

// 중요!
// 초기 실험용 알고리즘.
// 실제 입력 데이터를 바탕으로 임계값을 조정할 필요가 있음.
//
// 주요 기능
// 1. 실제 이동 거리 계산
// 2. Closed 판별
// 3. 방향 변화 분석
// 4. Corner 판별
// 5. 8방향 분류
//
// 화면 좌표계 기준:
// X 증가 = 오른쪽
// Y 증가 = 아래쪽
//
// 따라서 각도는 다음과 같음.
//   0도   : 오른쪽
//  45도   : 오른쪽 아래
//  90도   : 아래
// 135도   : 왼쪽 아래
// 180도   : 왼쪽
// 225도   : 왼쪽 위
// 270도   : 위
// 315도   : 오른쪽 위

FLineRecognitionResult ULineRecognizer::Recognize(
    const TArray<FVector2D>& StrokePoints,
    float DotLengthThreshold
)
{
    FLineRecognitionResult Result;

    // DotLengthThreshold는 기존 함수 인터페이스 호환을 위해 유지.
    // 현재 알고리즘에서는 사용하지 않음.
    static_cast<void>(DotLengthThreshold);

    // --------------------------------------------------
    // 0. 입력 확인
    // --------------------------------------------------

    if (StrokePoints.Num() == 0)
    {
        return Result;
    }

    Result.StartPoint = StrokePoints[0];
    Result.EndPoint = StrokePoints.Last();

    // 좌표가 하나만 입력된 경우
    if (StrokePoints.Num() == 1)
    {
        Result.StrokeType = ERecognizedStrokeType::Unknown;
        Result.StrokeIndex = static_cast<int32>(Result.StrokeType);
        Result.Confidence = 0.0f;

        return Result;
    }

    // --------------------------------------------------
    // 1. 실제 이동 거리 계산
    // --------------------------------------------------

    double Length = 0.0;

    for (int32 i = 1; i < StrokePoints.Num(); i++)
    {
        Length += FVector2D::Distance(
            StrokePoints[i - 1],
            StrokePoints[i]
        );
    }

    Result.Length = static_cast<float>(Length);

    if (Result.Length < 0.001f)
    {
        Result.StrokeType = ERecognizedStrokeType::Unknown;
        Result.StrokeIndex = static_cast<int32>(Result.StrokeType);
        Result.Confidence = 0.0f;

        return Result;
    }

    // --------------------------------------------------
    // 2. 전체 진행 방향 계산
    // --------------------------------------------------

    const FVector2D Direction =
        Result.EndPoint - Result.StartPoint;

    const double DirectDistance = Direction.Size();

    // --------------------------------------------------
    // 3. Closed 판별
    // --------------------------------------------------

    if (DirectDistance < Result.Length * 0.15)
    {
        Result.StrokeType = ERecognizedStrokeType::Closed;
        Result.StrokeIndex = static_cast<int32>(Result.StrokeType);
        Result.Confidence = 0.8f;

        return Result;
    }

    // --------------------------------------------------
    // 4. 방향 변화 분석
    // --------------------------------------------------

    double MaxTurnAngle = 0.0;
    double MaxTurnPosition = 0.0;

    for (int32 i = 1; i < StrokePoints.Num() - 1; i++)
    {
        const FVector2D A =
            StrokePoints[i] - StrokePoints[i - 1];

        const FVector2D B =
            StrokePoints[i + 1] - StrokePoints[i];

        // 너무 짧은 구간은 노이즈로 간주
        if (A.Size() < 0.001 || B.Size() < 0.001)
        {
            continue;
        }

        const double Dot = FVector2D::DotProduct(
            A.GetSafeNormal(),
            B.GetSafeNormal()
        );

        const double ClampedDot = FMath::Clamp(
            Dot,
            -1.0,
            1.0
        );

        const double TurnAngle = FMath::RadiansToDegrees(
            FMath::Acos(ClampedDot)
        );

        if (TurnAngle > MaxTurnAngle)
        {
            MaxTurnAngle = TurnAngle;

            MaxTurnPosition =
                static_cast<double>(i) /
                static_cast<double>(StrokePoints.Num() - 1);
        }
    }

    // --------------------------------------------------
    // 5. Corner 판별
    // --------------------------------------------------

   // Corner = HorizontalRight + DiagonalDownLeft
    //
    // 첫 번째 구간 : 오른쪽 방향
    // 두 번째 구간 : 왼쪽 아래 방향

    bool bIsCorner = false;

    if (MaxTurnAngle > 45.0 && StrokePoints.Num() >= 3)
    {
        int32 TurnIndex = 1;
        double CurrentMaxTurn = 0.0;

        // 가장 크게 꺾이는 지점 찾기
        for (int32 i = 1; i < StrokePoints.Num() - 1; i++)
        {
            const FVector2D A =
                StrokePoints[i] - StrokePoints[i - 1];

            const FVector2D B =
                StrokePoints[i + 1] - StrokePoints[i];

            if (A.Size() < 0.001 || B.Size() < 0.001)
            {
                continue;
            }

            const double Dot = FVector2D::DotProduct(
                A.GetSafeNormal(),
                B.GetSafeNormal()
            );

            const double TurnAngle = FMath::RadiansToDegrees(
                FMath::Acos(FMath::Clamp(Dot, -1.0, 1.0))
            );

            if (TurnAngle > CurrentMaxTurn)
            {
                CurrentMaxTurn = TurnAngle;
                TurnIndex = i;
            }
        }

        // 꺾임 전후 방향 계산
        const FVector2D BeforeDirection =
            StrokePoints[TurnIndex] - StrokePoints[0];

        const FVector2D AfterDirection =
            StrokePoints.Last() - StrokePoints[TurnIndex];

        const double BeforeAngle = FMath::RadiansToDegrees(
            FMath::Atan2(
                BeforeDirection.Y,
                BeforeDirection.X
            )
        );

        double AfterAngle = FMath::RadiansToDegrees(
            FMath::Atan2(
                AfterDirection.Y,
                AfterDirection.X
            )
        );

        if (AfterAngle < 0.0)
        {
            AfterAngle += 360.0;
        }

        // 첫 구간은 오른쪽 방향에 가까워야 함
        const bool bHorizontalRight =
            FMath::Abs(BeforeAngle) < 22.5;

        // 두 번째 구간은 왼쪽 아래(135도)에 가까워야 함
        const bool bDiagonalDownLeft =
            FMath::Abs(AfterAngle - 135.0) < 22.5;

        bIsCorner =
            bHorizontalRight &&
            bDiagonalDownLeft;
    }

    if (bIsCorner)
    {
        Result.StrokeType = ERecognizedStrokeType::Corner;
        Result.StrokeIndex =
            static_cast<int32>(Result.StrokeType);
        Result.Confidence = 0.9f;

        return Result;
    }

    // --------------------------------------------------
    // 6. 8방향 각도 계산
    // --------------------------------------------------

    // atan2 결과는 -180 ~ 180도이므로
    // 0 ~ 360도 범위로 변환.

    double Angle = FMath::RadiansToDegrees(
        FMath::Atan2(
            Direction.Y,
            Direction.X
        )
    );

    if (Angle < 0.0)
    {
        Angle += 360.0;
    }

    // --------------------------------------------------
    // 7. 가장 가까운 45도 방향 선택
    // --------------------------------------------------

    // 각 방향의 중심 각도에서 ±22.5도 범위로 분류.
    //
    // 0 : 오른쪽
    // 1 : 오른쪽 아래
    // 2 : 아래
    // 3 : 왼쪽 아래
    // 4 : 왼쪽
    // 5 : 왼쪽 위
    // 6 : 위
    // 7 : 오른쪽 위

    const int32 DirectionIndex =
        static_cast<int32>(
            FMath::FloorToDouble((Angle + 22.5) / 45.0)
            ) % 8;

    // --------------------------------------------------
    // 8. 방향 인덱스를 획 종류로 변환
    // --------------------------------------------------

    switch (DirectionIndex)
    {
    case 0:
        Result.StrokeType =
            ERecognizedStrokeType::HorizontalRight;
        break;

    case 1:
        Result.StrokeType =
            ERecognizedStrokeType::DiagonalDownRight;
        break;

    case 2:
        Result.StrokeType =
            ERecognizedStrokeType::VerticalDown;
        break;

    case 3:
        Result.StrokeType =
            ERecognizedStrokeType::DiagonalDownLeft;
        break;

    case 4:
        Result.StrokeType =
            ERecognizedStrokeType::HorizontalLeft;
        break;

    case 5:
        Result.StrokeType =
            ERecognizedStrokeType::DiagonalUpLeft;
        break;

    case 6:
        Result.StrokeType =
            ERecognizedStrokeType::VerticalUp;
        break;

    case 7:
        Result.StrokeType =
            ERecognizedStrokeType::DiagonalUpRight;
        break;

    default:
        Result.StrokeType =
            ERecognizedStrokeType::Unknown;
        break;
    }

    // --------------------------------------------------
    // 9. Confidence 계산
    // --------------------------------------------------

    // 선택된 방향의 중심 각도와 실제 각도 차이를 계산.
    // 중심에 가까울수록 Confidence가 높음.

    const double TargetAngle = DirectionIndex * 45.0;

    double AngleDifference =
        FMath::Abs(Angle - TargetAngle);

    AngleDifference = FMath::Min(
        AngleDifference,
        360.0 - AngleDifference
    );

    Result.Confidence = static_cast<float>(
        0.9 - (AngleDifference / 22.5) * 0.2
        );

    // --------------------------------------------------
    // 10. 최종 Index 설정
    // --------------------------------------------------

    Result.StrokeIndex =
        static_cast<int32>(Result.StrokeType);

    return Result;
}
