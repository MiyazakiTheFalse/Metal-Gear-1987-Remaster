#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MGPrototypeHUD.generated.h"

class UTexture2D;

UCLASS()
class MGREMASTER_API AMGPrototypeHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TitleHero;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TitleWordmark;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TitleCoastDepth;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TitleFortressDepth;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> TitleSnakeDepth;
    bool bTitleTexturesChecked=false;
};
