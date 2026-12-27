#include "MGScenePresentation.h"
#include "MGPresentationRules.h"
#include "MGPlayerCharacter.h"
#include "Components/PostProcessComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/Parse.h"

AMGScenePresentation::AMGScenePresentation()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickInterval=.10f;
    bReplicates=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Grade=CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grade"));
    Grade->SetupAttachment(RootComponent);
    Grade->bUnbound=true;
    Grade->bEnabled=true;
    Grade->Priority=-10.f; // An authored shot/volume can override our baseline.
    Grade->BlendWeight=1.f;
    FPostProcessSettings& S=Grade->Settings;
    S.bOverride_BloomIntensity=true; S.BloomIntensity=0.f;
    S.bOverride_BloomThreshold=true; S.BloomThreshold=MGPresentation::BloomThreshold;
    S.bOverride_VignetteIntensity=true; S.VignetteIntensity=0.f;
    S.bOverride_ColorSaturation=true;
    S.bOverride_ColorContrast=true;
    S.bOverride_ColorGainShadows=true;
    S.bOverride_ColorGainHighlights=true;
    S.bOverride_ScreenSpaceReflectionIntensity=true; S.ScreenSpaceReflectionIntensity=0.f;
    S.bOverride_ScreenSpaceReflectionQuality=true;
    S.bOverride_ScreenSpaceReflectionMaxRoughness=true; S.ScreenSpaceReflectionMaxRoughness=.60f;
    S.bOverride_MotionBlurAmount=true; S.MotionBlurAmount=0.f;
    S.bOverride_SceneFringeIntensity=true; S.SceneFringeIntensity=0.f;
    S.bOverride_LensFlareIntensity=true; S.LensFlareIntensity=0.f;
    Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Atmosphere"));
    Fog->SetupAttachment(RootComponent);
    Fog->SetFogDensity(0.f);
    Fog->SetFogHeightFalloff(.035f);
    Fog->SetFogMaxOpacity(.06f);
    Fog->SetFogInscatteringColor(FLinearColor(.20f,.24f,.28f));
    Fog->SetVolumetricFogDistance(MGPresentation::FogDistance);
    Fog->SetVolumetricFogExtinctionScale(.32f);
    Fog->SetVolumetricFogScatteringDistribution(.2f);
    Fog->SetVolumetricFog(false);
    Fog->SetVisibility(false);
}

void AMGScenePresentation::Install(UWorld* World)
{
    if (!World || !FApp::CanEverRender() || World->GetNetMode()==NM_DedicatedServer ||
        FParse::Param(FCommandLine::Get(),TEXT("MGNoScenePresentation"))) return;
    for (TActorIterator<AMGScenePresentation> It(World); It; ++It) return;
    if (World->SpawnActor<AMGScenePresentation>(FVector::ZeroVector,FRotator::ZeroRotator))
        UE_LOG(LogTemp,Display,TEXT("MG_PRESENTATION installed grade and bounded atmosphere controller"));
}

void AMGScenePresentation::RegisterPractical(UPointLightComponent* Light)
{
    if (!Light) return;
    Light->SetVolumetricScatteringIntensity(MGPresentation::PracticalScattering);
    // Unshadowed scattering only. Keep original surface shadows untouched.
    Light->SetCastVolumetricShadow(false);
    if (UWorld* World=Light->GetWorld())
        for (TActorIterator<AMGScenePresentation> It(World); It; ++It)
        {
            It->Practicals.AddUnique(TWeakObjectPtr<UPointLightComponent>(Light));
            break;
        }
}

void AMGScenePresentation::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
    const APawn* Pawn=PC && PC->IsLocalController()?PC->GetPawn():nullptr;
    const auto* Player=Cast<AMGPlayerCharacter>(Pawn);
    // The optional mode/non-player view gets a clear baseline: no atmosphere,
    // and no reliance on guessed combat state.
    const bool bClarity=!Player || Player->WantsClearPresentation();
    UGameUserSettings* Settings=GEngine?GEngine->GetGameUserSettings():nullptr;
    const int Post=Settings?Settings->GetPostProcessingQuality():0;
    const int Reflections=Settings?Settings->GetReflectionQuality():0;
    const int Shadows=Settings?Settings->GetShadowQuality():0;
    const int Effects=Settings?Settings->GetVisualEffectQuality():0;
    bool bNear=false, bOpen=false;
    if (!bClarity && Pawn && Shadows>=2 && Effects>=2)
    {
        // Weak list contains only authored stationary practical lights; no
        // world/actor scan on every frame and no location-specific gameplay logic.
        Practicals.RemoveAllSwap([](const TWeakObjectPtr<UPointLightComponent>& L){return !L.IsValid();});
        const FVector At=Pawn->GetActorLocation();
        for (const auto& Weak : Practicals)
            if (auto* Light=Weak.Get(); Light && Light->IsRegistered() && Light->IsVisible() &&
                FVector::DistSquared(At,Light->GetComponentLocation()) <=
                    FMath::Square(double(MGPresentation::PracticalRange)))
            { bNear=true; break; }
        if (bNear)
        {
            // Presentation-only ceiling probe from the pawn and actual view.
            // A covered/uncertain view does not acquire fog.
            FVector Eye; FRotator Rotation;
            PC->GetPlayerViewPoint(Eye,Rotation);
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(MGPresentationCeiling),false,Pawn);
            const FVector Up(0,0,1500);
            bOpen=!GetWorld()->LineTraceTestByChannel(At,At+Up,ECC_Visibility,Query) &&
                  !GetWorld()->LineTraceTestByChannel(Eye,Eye+Up,ECC_Visibility,Query);
        }
    }
    const auto Style=MGPresentation::Evaluate(Post,Reflections,Shadows,Effects,bNear,bOpen,bClarity);
    FPostProcessSettings& S=Grade->Settings;
    S.BloomIntensity=Style.Bloom;
    S.VignetteIntensity=Style.Vignette;
    S.ColorSaturation=FVector4(1,1,1,Style.Saturation);
    S.ColorContrast=FVector4(1,1,1,Style.Contrast);
    S.ColorGainShadows=FVector4(Style.ShadowWarmth,1.f,Style.ShadowCoolness,1.f);
    S.ColorGainHighlights=bClarity?FVector4(1,1,1,1):FVector4(1.025f,1.f,.97f,1.f);
    S.ScreenSpaceReflectionIntensity=Style.ReflectionIntensity;
    S.ScreenSpaceReflectionQuality=Style.ReflectionQuality;
    S.ScreenSpaceReflectionMaxRoughness=Style.ReflectionMaxRoughness;
    // Clear immediately when a threat, interior, unsupported quality or no
    // approved light is observed. Re-introduce the effect gradually.
    const float Next=Style.FogDensity>0.f
        ? FMath::FInterpTo(CurrentDensity,Style.FogDensity,DeltaSeconds,2.f):0.f;
    const bool bShow=Next>0.f;
    if (bShow!=bFogVisible)
    {
        Fog->SetVolumetricFog(bShow);
        Fog->SetVisibility(bShow);
        bFogVisible=bShow;
    }
    if (FMath::Abs(Next-CurrentDensity)>.00002f || (!bShow && CurrentDensity!=0.f))
    {
        Fog->SetFogDensity(Next);
        CurrentDensity=Next;
    }
}
