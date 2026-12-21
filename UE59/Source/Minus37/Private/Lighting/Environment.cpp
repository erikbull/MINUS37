#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"

void AFrostPawn::SetupLighting()
{
    Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetupAttachment(WorldRoot);
    Sun->SetWorldRotation(FRotator(-22, -51, 0));
    Sun->RegisterComponent();
    Sun->SetAtmosphereSunLight(true);
    auto* Sky = NewObject<USkyAtmosphereComponent>(this);
    Sky->SetupAttachment(WorldRoot);
    Sky->RegisterComponent();
    auto* Bounce = NewObject<USkyLightComponent>(this);
    Bounce->SetupAttachment(WorldRoot);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->RegisterComponent();
    Bounce->SetIntensity(2.35f);
    Bounce->RecaptureSky();
    auto* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetupAttachment(WorldRoot);
    Fog->SetFogDensity(.32f);
    Fog->SetFogHeightFalloff(.19f);
    Fog->RegisterComponent();
}

void AFrostPawn::UpdateLighting()
{
    Sun->SetIntensity(.32f + Game.Day() * 3.5f);
    Sun->SetWorldRotation({-4. - Game.Day() * 19, -51, 0});
}

void AFrostPawn::UpdatePostProcess()
{
    auto& PP = Eye->PostProcessSettings;
    PP.bOverride_VignetteIntensity = PP.bOverride_FilmGrainIntensity = PP.bOverride_SceneFringeIntensity =
        PP.bOverride_ColorSaturation = PP.bOverride_MotionBlurAmount = true;
    PP.bOverride_ColorContrast = true;
    PP.ColorContrast = FVector4(1, 1, 1, 1.035);
    PP.bOverride_ColorGain = true;
    PP.ColorGain = FVector4(1.04, 1.025, .99, 1.04);
    PP.VignetteIntensity = .29f;
    PP.FilmGrainIntensity = .12f * VHS;
    PP.SceneFringeIntensity = .22f * VHS;
    PP.bOverride_BloomIntensity = true;
    PP.BloomIntensity = .24f;
    PP.ColorSaturation = FVector4(1, 1, 1, .68 - .06 * VHS);
    PP.MotionBlurAmount = 0;
}
