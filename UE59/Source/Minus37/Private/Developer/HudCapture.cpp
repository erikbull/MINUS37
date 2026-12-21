#include "UI/FrostHUD.h"
#if !UE_BUILD_SHIPPING
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "UnrealClient.h"

// Development only: -game -M37HudShots. Feed the HUD an isolated sample,
// never write to the pawn, inventory or save data. 20 fps at fixed HUD time.
bool AFrostHUD::DrawCapture()
{
    if (GetWorld()->GetTimeSeconds() < 3.f || FScreenshotRequest::IsScreenshotRequested())
        return true;

    constexpr int Rate = 20;
    const float T = float(CaptureIndex) / Rate;
    if (T >= 28)
    {
        CaptureIndex = INDEX_NONE;
        FPlatformMisc::RequestExit(false);
        return true;
    }

    FWinterRules Sample;
    Sample.Heat = 98.f - 96.f * (Winter::Ramp(T, 1, 4) - Winter::Ramp(T, 10, 12) + Winter::Ramp(T, 17, 19) -
                                 Winter::Ramp(T, 23, 25));
    Sample.Hp = 94.f - 83.f * (Winter::Ramp(T, 10, 13) - Winter::Ramp(T, 23, 25));
    Sample.Weapons.Barrel[0] = T >= 3 && T < 20 ? 2 : 1;
    Sample.Weapons.Barrel[1] = T >= 13 && T < 20 ? 2 : 1;
    Sample.Weapons.Ammo = T < 20 ? 24 : 22;

    // First frame is a clean plate for the interactive preview.
    if (CaptureIndex > 0)
    {
        const Winter::HudState State(Sample);
        DrawExposure(State, 0, 1.f / Rate);
        DrawVitals(State);
        DrawRounds(State);
        DrawRect(FLinearColor::White, Canvas->SizeX * .5f - 2, Canvas->SizeY * .5f - 2, 4, 4);
    }
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("M37HUD_%04d.png"), CaptureIndex++), false, false);
    return true;
}
#endif
