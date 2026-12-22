#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UI/HudState.h"
#include "UI/TitleState.h"
#include "FrostHUD.generated.h"

class UTexture2D;
class USoundWaveProcedural;
class UAudioComponent;
class AFrostPawn;
struct FCompositeFont;

UCLASS()
class AFrostHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void BuildMasks();
    void DrawTitle(AFrostPawn& Player);
    void PaintTitle();
    void TitleBackground();
    void TitleDossier(float Alpha, float Offset);
    void TitleLabel(const FString& Label, float X, float Y, float Size, FLinearColor Color, bool Heavy = false,
                    bool Digits = false);
    void TitleBox(float X, float Y, float W, float H, FLinearColor Tint);
    void InitTitleAudio();
    void PumpTitleAudio();
    void StopTitleAudio();
    void PlayTitleCue(Winter::Cue Sound);
    void TitleCommand(Winter::Cue Sound, AFrostPawn& Player);
    void TitleInput(APlayerController& PC, AFrostPawn& Player);
    void AdjustOption(int Row, float Amount, AFrostPawn& Player);
#if !UE_BUILD_SHIPPING
    void CheckMenu(AFrostPawn& Player);
    int32 MenuFrame = INDEX_NONE;
#endif
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Checkpoint;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> DossierAtlas;
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> Theme;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> MusicPlayer;
    TArray<uint8> ThemeSamples;
    int32 ThemePosition = 0;
    Winter::TitleState Title;
    float Options[4] = {.65f, .8f, 1.f, 0.f};
    float TitleTime = 0, PageTime = 0, RowPosition = 0, CloseTime = 0;
    float UnitX = 0, UnitY = 0, TitleScale = 1, BackdropX = 0, BackdropY = 0, BackdropW = 0, BackdropH = 0;
    float LastMouseX = -100, LastMouseY = -100;
    bool InitializedTitle = false, Closing = false, Quitting = false, BackHover = false;
    int DragRow = INDEX_NONE;
    int LastDistrictBlock = -2;
    float LocationNotice = 0.f;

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
    TSharedPtr<const FCompositeFont> LogoFont, MenuUIFont, MenuMonoFont;
    Winter::HudExposure Exposure;
    float Unit = 1.f;
    double SampleStart = 0;
    int32 SampleFrames = 0, DisplayedFPS = -1;
};
