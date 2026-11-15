
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HanjaData.h"
#include "HanjaDataLoaderLibrary.generated.h"

UCLASS()
class CHEONJA_MAGIC_API UHanjaDataLoaderLibrary
    : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    // 여러 JSON 파일을 읽어 한자 템플릿 배열로 반환
    UFUNCTION(BlueprintCallable, Category = "Hanja|Data")
    static bool LoadHanjaTemplates(
        const TArray<FString>& FilePaths,
        TArray<FHanjaTemplate>& OutTemplates
    );
};
