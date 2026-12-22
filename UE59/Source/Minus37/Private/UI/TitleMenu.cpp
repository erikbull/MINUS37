#include "Frost.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Fonts/CompositeFont.h"

using Winter::Cue;
using Winter::Page;

void AFrostHUD::DrawTitle(AFrostPawn& Player)
{
    auto* PC = GetOwningPlayerController();
    if (!PC)
        return;
    if (!InitializedTitle)
    {
        InitializedTitle = true;
        Title.CoopEnabled = !FParse::Param(FCommandLine::Get(), TEXT("M37MenuCheck"));
        Title.CanResume = Title.CoopEnabled && Player.HasSession();
        const FString ResourcePath = FPaths::ProjectContentDir() / TEXT("Runtime/Menu");
        Checkpoint = FImageUtils::ImportFileAsTexture2D(ResourcePath / TEXT("Checkpoint.png"));
        const FString DossierPath = ResourcePath / TEXT("DossierAtlas.jpg");
        if (FPaths::FileExists(DossierPath))
            DossierAtlas = FImageUtils::ImportFileAsTexture2D(DossierPath);

        auto LoadTitleFont = [&](const TCHAR* Name, TSharedPtr<const FCompositeFont>& Out)
        {
            const FString Path = ResourcePath / Name;
            if (FPaths::FileExists(Path))
                Out = MakeShared<FStandaloneCompositeFont>(FName(TEXT("Regular")), Path,
                    EFontHinting::AutoLight, EFontLoadingPolicy::LazyLoad);
        };
        LoadTitleFont(TEXT("RussoOne-Regular.ttf"), LogoFont);
        LoadTitleFont(TEXT("GolosText.ttf"), MenuUIFont);
        LoadTitleFont(TEXT("IBMPlexMono-Regular.ttf"), MenuMonoFont);
        Options[0] = Player.GetVolume();
        GConfig->GetFloat(TEXT("Minus37"), TEXT("TitleMusic"), Options[1], GGameUserSettingsIni);
        Options[1] = FMath::Clamp(Options[1], 0.f, 1.f);
        Options[2] = Player.GetSensitivity();
        Options[3] = Player.GetTapeMix();
        InitTitleAudio();
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(
            EMouseLockMode::DoNotLock));
        PC->bShowMouseCursor = true;
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(), TEXT("M37MenuCheck")))
            MenuFrame = 0;
#endif
    }
    TitleScale = FMath::Min(Canvas->SizeX / 1920.f, Canvas->SizeY / 1080.f);
    UnitX = (Canvas->SizeX - 1920 * TitleScale) * .5f;
    UnitY = (Canvas->SizeY - 1080 * TitleScale) * .5f;
    float D = FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.f, .1f);
#if !UE_BUILD_SHIPPING
    if (MenuFrame >= 0)
    {
        D = .05f;
        CheckMenu(Player);
    }
    else
#endif
    {
        if (!Closing) TitleInput(*PC, Player);
    }
    TitleTime += D;
    PageTime += D;
    RowPosition = FMath::Lerp(RowPosition, float(Title.Selection), 1 - FMath::Exp(-D * 16));
    PumpTitleAudio();
    if (Closing)
        CloseTime += D;
    PaintTitle();
    if (Closing && CloseTime >= .75f)
    {
        StopTitleAudio();
        Checkpoint = nullptr;
        DossierAtlas = nullptr;
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        PC->FlushPressedKeys();
        if (Quitting)
            UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        else if (Title.Selection < Title.ExtraRows())
            Player.StartCoop(Title.CanResume && Title.Selection == 0);
        else
            Player.RequestNewGame();
    }
}
void AFrostHUD::TitleCommand(Cue Sound, AFrostPawn& Player)
{
    if (Sound == Cue::None)
        return;
    PlayTitleCue(Sound);
    if (Sound == Cue::Open || Sound == Cue::Back)
    {
        RowPosition = Title.Selection;
        PageTime = 0;
        DragRow = INDEX_NONE;
        BackHover = false;
#if !UE_BUILD_SHIPPING
        if (MenuFrame >= 0)
            return;
#endif
        if (Sound == Cue::Back && Title.Selection == 2 + Title.ExtraRows())
        {
            GConfig->SetFloat(TEXT("Minus37"), TEXT("TitleMusic"), Options[1], GGameUserSettingsIni);
            Player.ApplyPreferences(Options[0], Options[2], Options[3]);
        }
    }
    if (Sound == Cue::Start || Sound == Cue::Quit)
    {
        Closing = true;
        Quitting = Sound == Cue::Quit;
        if (IsValid(MusicPlayer))
            MusicPlayer->FadeOut(.65f, 0.f);
    }
}
void AFrostHUD::AdjustOption(int Row, float Amount, AFrostPawn& Player)
{
    float& V = Options[Row];
    V = FMath::Clamp(V + Amount, Row == 2 ? .15f : 0.f, Row == 2 ? 2.f : 1.f);
    if (IsValid(MusicPlayer))
        MusicPlayer->SetVolumeMultiplier(Options[0] * Options[1]);
}
void AFrostHUD::TitleInput(APlayerController& PC, AFrostPawn& Player)
{
    auto Tap = [&](FKey Key) { return PC.WasInputKeyJustPressed(Key); };
    if (Tap(EKeys::Escape) || Tap(EKeys::BackSpace) || Tap(EKeys::RightMouseButton))
    {
        TitleCommand(Title.Back(), Player);
        return;
    }
    const bool Settings = Title.Screen == Page::Settings;
    float X = 0, Y = 0;
    if (PC.GetMousePosition(X, Y))
    {
        X = (X - UnitX) / TitleScale;
        Y = (Y - UnitY) / TitleScale;
        const bool Click = Tap(EKeys::LeftMouseButton);
        const bool Moved = FMath::Abs(X - LastMouseX) + FMath::Abs(Y - LastMouseY) > .5f;
        LastMouseX = X;
        LastMouseY = Y;
        BackHover = Title.Screen != Page::Home && X >= 114 && X <= 390 && Y > 942 && Y < 1045;
        if (Click && BackHover)
        {
            TitleCommand(Title.Back(), Player);
            return;
        }
        const int Row = FMath::FloorToInt((Y - 492) / 76);
        const bool Inside = X >= 128 && X <= (Settings ? 1010 : 672) && Row >= 0 && Row < Title.Count();
        if (!PC.IsInputKeyDown(EKeys::LeftMouseButton))
            DragRow = INDEX_NONE;
        if (Settings && Inside && Click && X >= 618)
            DragRow = Row;
        if (DragRow >= 0)
        {
            Title.Select(DragRow);
            float Value = FMath::Clamp((X - 630) / 270.f, 0.f, 1.f);
            if (DragRow == 2)
                Value = .15f + 1.85f * Value;
            AdjustOption(DragRow, Value - Options[DragRow], Player);
            if (Click)
                PlayTitleCue(Cue::Focus);
            return;
        }
        if (Inside && (Moved || Click))
        {
            Title.Select(Row);
            if (Click)
            {
                if (Title.Screen == Page::Dossier || Settings)
                    PlayTitleCue(Cue::Focus);
                else
                    TitleCommand(Title.Accept(), Player);
                return;
            }
        }
    }
    if (Tap(EKeys::Down) || Tap(EKeys::S) || Tap(EKeys::MouseScrollDown))
        Title.Move(1);
    if (Tap(EKeys::Up) || Tap(EKeys::W) || Tap(EKeys::MouseScrollUp))
        Title.Move(-1);
    const bool Accept = Tap(EKeys::Enter) || Tap(EKeys::SpaceBar);
    if (Settings)
    {
        const int Offset = int(Tap(EKeys::Right) || Tap(EKeys::D) || Accept) - int(Tap(EKeys::Left) || Tap(EKeys::A));
        if (Offset)
        {
            AdjustOption(Title.Selection, Offset * .05f, Player);
            PlayTitleCue(Cue::Focus);
        }
    }
    else if (Accept)
        TitleCommand(Title.Accept(), Player);
}
