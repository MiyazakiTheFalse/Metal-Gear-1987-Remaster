#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "MGFrontEndRules.h"
namespace CheckpointSlots {
inline const TCHAR* Name(bool practice){return practice?TEXT("GrayFoxPracticeV1"):TEXT("GrayFoxSliceV1");}
inline bool IsPractice(const UWorld* World){return World&&World->URL.HasOption(TEXT("RescuePractice"));}
inline bool TitleWorld(const UWorld* World){
    if(!World)return false;
    const auto& URL=World->URL;
    return FrontEnd::ShowTitle(URL.HasOption(TEXT("Title")),URL.HasOption(TEXT("NewCampaign")),
        URL.HasOption(TEXT("CampaignContinue")),URL.HasOption(TEXT("RescuePractice")),
        URL.HasOption(TEXT("FromOpeningCapture")),URL.HasOption(TEXT("ReturnFrom047")),URL.HasOption(TEXT("CampaignRetry")));
}
}
