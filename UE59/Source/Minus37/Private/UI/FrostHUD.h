#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UI/HudState.h"
#include "FrostHUD.generated.h"

class UTexture2D;
class AFrostPawn;
struct FCompositeFont;

UCLASS()
class AFrostHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

private:
    void BuildMasks();
    void DrawAtmosphere(const AFrostPawn& Player);
    void DrawExposure(const Winter::HudState& State, float HitFlash, float Seconds);
    void DrawVitals(const Winter::HudState& State);
    void DrawRounds(const Winter::HudState& State);
    void DrawPrompts(const AFrostPawn& Player);
    void DrawInventory(const FWinterRules& Game);
    void DrawMenu(const AFrostPawn& Player);
    void DrawFrameRate(bool Visible);
    void TextAt(const FString& Value, float X, float Y, float Points, FLinearColor Color, bool Center = false,
                bool Condensed = false);
    void Icon(FName Name, float X, float Y, float W, float H, FLinearColor Tint = FLinearColor::White,
              float Fill = 1.f);
#if !UE_BUILD_SHIPPING
    bool DrawCapture();
    int32 CaptureIndex = INDEX_NONE;
#endif

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UTexture2D>> HudIcons;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Vapor;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> IceMask;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> InjuryMask;
    TSharedPtr<const FCompositeFont> Gauge;
    Winter::HudExposure Exposure;
    float Unit = 1.f;
    double SampleStart = 0;
    int32 SampleFrames = 0, DisplayedFPS = -1;
};
