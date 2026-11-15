
#pragma once

#include "CoreMinimal.h"
#include "HanjaData.h"

class FHanjaDataLoader
{
public:

    // JSON 파일을 읽어 한자 템플릿으로 변환
    static bool LoadTemplate(
        const FString& FilePath,
        FHanjaTemplate& OutTemplate
    );
};
