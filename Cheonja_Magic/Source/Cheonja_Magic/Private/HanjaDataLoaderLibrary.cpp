
#include "HanjaDataLoaderLibrary.h"
#include "HanjaDataLoader.h"

bool UHanjaDataLoaderLibrary::LoadHanjaTemplates(
    const TArray<FString>& FilePaths,
    TArray<FHanjaTemplate>& OutTemplates
)
{
    // 이전 데이터 초기화
    OutTemplates.Empty();

    // 파일 경로가 비어 있는 경우
    if (FilePaths.Num() == 0)
    {
        UE_LOG(LogTemp, Error,
            TEXT("No JSON file paths provided"));

        return false;
    }

    // 각 JSON 파일을 차례대로 읽기
    for (const FString& FilePath : FilePaths)
    {
        FHanjaTemplate LoadedTemplate;

        // 기존 DataLoader 함수 재사용
        if (!FHanjaDataLoader::LoadTemplate(
            FilePath,
            LoadedTemplate))
        {
            UE_LOG(LogTemp, Error,
                TEXT("Failed to load template: %s"),
                *FilePath);

            // 하나라도 실패하면 전체 결과 초기화
            OutTemplates.Empty();

            return false;
        }

        // 읽은 한자를 배열에 추가
        OutTemplates.Add(MoveTemp(LoadedTemplate));
    }

    UE_LOG(LogTemp, Log,
        TEXT("Successfully loaded %d Hanja templates"),
        OutTemplates.Num());

    return true;
}
