
#include "HanjaDataLoader.h"

#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"


bool FHanjaDataLoader::LoadTemplate(
    const FString& FilePath,
    FHanjaTemplate& OutTemplate
)
{
    FString JsonString;

    // 1. JSON 파일 읽기
    if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to load JSON file: %s"),
            *FilePath);

        return false;
    }

    // 2. JSON 파싱
    TSharedPtr<FJsonObject> RootObject;

    TSharedRef<TJsonReader<>> Reader =
        TJsonReaderFactory<>::Create(JsonString);

    if (!FJsonSerializer::Deserialize(Reader, RootObject)
        || !RootObject.IsValid())
    {
        UE_LOG(LogTemp, Error,
            TEXT("Failed to parse JSON"));

        return false;
    }

    FHanjaTemplate LoadedTemplate;

    // 3. 한자 ID
    double CharacterId = 0.0;

    if (!RootObject->TryGetNumberField(
        TEXT("character_id"),
        CharacterId))
    {
        return false;
    }

    LoadedTemplate.CharacterId =
        static_cast<int32>(CharacterId);


    // 4. 한자 이름
    if (!RootObject->TryGetStringField(
        TEXT("character_name"),
        LoadedTemplate.CharacterName))
    {
        return false;
    }


    // 5. 샘플 배열
    const TArray<TSharedPtr<FJsonValue>>* SamplesArray = nullptr;

    if (!RootObject->TryGetArrayField(
        TEXT("samples"),
        SamplesArray))
    {
        return false;
    }


    // 6. 각 샘플 읽기
    for (const TSharedPtr<FJsonValue>& SampleValue : *SamplesArray)
    {
        if (!SampleValue.IsValid() ||
            SampleValue->Type != EJson::Object)
        {
            return false;
        }

        TSharedPtr<FJsonObject> SampleObject =
            SampleValue->AsObject();

        if (!SampleObject.IsValid())
        {
            return false;
        }

        FHanjaSample Sample;


        // 6-1. Sample ID
        double SampleId = 0.0;

        if (!SampleObject->TryGetNumberField(
            TEXT("sample_id"),
            SampleId))
        {
            return false;
        }

        Sample.SampleId = static_cast<int32>(SampleId);


        // 6-2. 획 좌표 배열
        const TArray<TSharedPtr<FJsonValue>>* StrokesArray = nullptr;

        if (!SampleObject->TryGetArrayField(
            TEXT("strokes"),
            StrokesArray))
        {
            return false;
        }


        // 6-3. 획 종류 배열
        const TArray<TSharedPtr<FJsonValue>>* StrokeTypesArray = nullptr;

        if (!SampleObject->TryGetArrayField(
            TEXT("stroke_types"),
            StrokeTypesArray))
        {
            UE_LOG(LogTemp, Error,
                TEXT("Missing stroke_types in sample"));

            return false;
        }

        // 획의 수와 획 종류의 수는 일치해야 함
        if (StrokesArray->Num() != StrokeTypesArray->Num())
        {
            UE_LOG(LogTemp, Error,
                TEXT("Stroke count and stroke type count mismatch"));

            return false;
        }


        // 7. 획 좌표 읽기 (전체 좌표 하나의 배열로 합침)
        for (const TSharedPtr<FJsonValue>& StrokeValue : *StrokesArray)
        {
            const TArray<TSharedPtr<FJsonValue>>* PointsArray = nullptr;

            if (!StrokeValue.IsValid() ||
                !StrokeValue->TryGetArray(PointsArray))
            {
                return false;
            }

            for (const TSharedPtr<FJsonValue>& PointValue : *PointsArray)
            {
                const TArray<TSharedPtr<FJsonValue>>* Coordinates = nullptr;

                if (!PointValue.IsValid() ||
                    !PointValue->TryGetArray(Coordinates) ||
                    Coordinates->Num() != 2)
                {
                    return false;
                }

                if (!(*Coordinates)[0].IsValid() ||
                    !(*Coordinates)[1].IsValid() ||
                    (*Coordinates)[0]->Type != EJson::Number ||
                    (*Coordinates)[1]->Type != EJson::Number)
                {
                    return false;
                }

                Sample.Points.Add(FVector2D(
                    (*Coordinates)[0]->AsNumber(),
                    (*Coordinates)[1]->AsNumber()));
            }
        }

        // 8. 획 종류 읽기 -> StrokeOrder
        for (const TSharedPtr<FJsonValue>& TypeValue : *StrokeTypesArray)
        {
            if (!TypeValue.IsValid() ||
                TypeValue->Type != EJson::Number)
            {
                return false;
            }

            const double TypeNumber = TypeValue->AsNumber();

            if (!FMath::IsNearlyEqual(
                TypeNumber,
                FMath::RoundToDouble(TypeNumber)))
            {
                return false;
            }

            Sample.StrokeOrder.Add(static_cast<int32>(TypeNumber));
        }

        // 9. 샘플 저장
        LoadedTemplate.Samples.Add(MoveTemp(Sample));
    }


    // 10. 샘플이 비어 있는지 확인
    if (LoadedTemplate.Samples.Num() == 0)
    {
        UE_LOG(LogTemp, Error,
            TEXT("JSON contains no samples"));

        return false;
    }


    // 11. 최종 결과 전달
    OutTemplate = MoveTemp(LoadedTemplate);

    UE_LOG(LogTemp, Log,
        TEXT("Loaded Hanja: %s, Samples: %d"),
        *OutTemplate.CharacterName,
        OutTemplate.Samples.Num());

    return true;
}
