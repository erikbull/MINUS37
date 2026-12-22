#include "Frost.h"
#include "UI/MenuPresentation.h"
#include "FrostlineWidget.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

void AFrostHUD::BeginPlay() {
    Super::BeginPlay();

    const FString Dir = FPaths::ProjectContentDir() / TEXT("Runtime/HUD");
    for (const TCHAR* Name : {TEXT("Cold"), TEXT("Health_fill"), TEXT("Health_track"),
                              TEXT("Health_low"), TEXT("Round_full"), TEXT("Round_empty")}) {
        const FString Path = Dir / (FString(Name) + TEXT(".png"));
        HudIcons.Add(FName(Name), FImageUtils::ImportFileAsTexture2D(Path));
    }
    const FString FontPath = Dir / TEXT("Gauge.ttf");
    if (FPaths::FileExists(FontPath)) {
        Gauge = MakeShared<FStandaloneCompositeFont>(FName(TEXT("Regular")), FontPath,
                                                     EFontHinting::AutoLight, EFontLoadingPolicy::LazyLoad);
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("M37HudShots")) && FApp::IsGame())
        CaptureIndex = 0;
#endif
    BuildMasks();
}

void AFrostHUD::DrawHUD() {
    Super::DrawHUD();
    auto* Player = Cast<AFrostPawn>(GetOwningPawn());
    if (Overlay && (!Player || !Canvas || !Player->UseFrostline || Player->Menu || Player->Game.Bag || Player->Game.Hp <= 0)) Overlay->SetVisibility(ESlateVisibility::Collapsed);
    if (!Player || !Canvas) return;

    if(Player->AtTitle){DrawTitle(*Player);return;}
    if(Player->Coop && !Player->WorldRoot)return;
    Unit = FMath::Max(.5f, FMath::Min(Canvas->SizeX / 1920.f, Canvas->SizeY / 1080.f));
#if !UE_BUILD_SHIPPING
    if (CaptureIndex >= 0 && DrawCapture()) return;
#endif
    const auto& Game = Player->Game;
    DrawAtmosphere(*Player);
    if (Player->Menu || Game.Hp <= 0) {
        DrawMenu(*Player);
    } else if (Game.Bag) {
        DrawInventory(Game);
    } else {
        const Winter::HudState State(Game);
        DrawExposure(State, Player->Hit, GetWorld()->GetDeltaSeconds());
        if (Player->UseFrostline && !Overlay) {
            Overlay = CreateWidget<UFrostlineWidget>(GetOwningPlayerController());
            if (Overlay) Overlay->AddToViewport();
        }
        if (Player->UseFrostline && Overlay) {
            Overlay->Present(*Player);
        } else {
            Unit *= Player->HudScale;
            DrawVitals(State);
            DrawRounds(State);
            Unit /= Player->HudScale;
        }
        if (Player->WatchBlend > .35f) Dial(Player, Canvas->SizeX);
        DrawPrompts(*Player);
    }
    if (!Player->Menu && !Game.Bag && Game.Hp > 0) {
        const FVector P = Player->GetActorLocation();
        const int Block = Winter::DistrictBlock(P.X, P.Y);
        if (Block != LastDistrictBlock) {
            LastDistrictBlock = Block;
            LocationNotice = 4;
        }
        if (LocationNotice > 0) {
            const FString Zone = Block < 0 ? FString(TEXT("ВНЕШНИЙ ПЕРИМЕТР"))
                : FString::Printf(TEXT("СЕВЕРНЫЙ РАЙОН / КВАРТАЛ %02d"), Block + 1);
            const float Alpha = FMath::Clamp(LocationNotice / .6f, 0.f, 1.f);
            TextAt(Zone, 64 * Unit, 64 * Unit, 15, FLinearColor(1.f,.55f,.22f,Alpha));
            TextAt(FString::Printf(TEXT("ГЛАВА %02d / ДО ОТБОЯ"), Player->Session.Chapter), 64 * Unit, 100 * Unit, 25, FLinearColor(1,1,1,Alpha));
            LocationNotice -= GetWorld()->GetDeltaSeconds();
        }
    }
    if (Player->Coop && Player->NoticeTime>0 && (Player->Menu || Game.Bag || Player->UseFrostline))
        TextAt(Player->Notice, Canvas->SizeX*.5f, Canvas->SizeY*.85f, 16, FLinearColor(1,.76f,.45f),true);
    DrawFrameRate(Player->ShowFPS);
}

void AFrostHUD::TextAt(const FString& Value, float X, float Y, float Points,
                       FLinearColor Color, bool Center, bool Condensed) {
    if (Value.IsEmpty()) return;
    const auto Face = Condensed ? TEXT("BoldCondensed") : TEXT("Regular");
    const auto Font = FCoreStyle::GetDefaultFontStyle(Face, FMath::Max(9.f, Points * Unit));
    FCanvasTextItem Item(FVector2D(X,Y), FText::FromString(Value), Font, Color);
    // UE 5.9 checks the UFont cache before resolving the Slate face.
    // Standalone composite fonts have no FontObject of their own.
    Item.Font = UEngine::GetMediumFont();
    Item.bCentreX = Center;
    Item.bCentreY = true;
    Item.EnableShadow(FLinearColor(0,0,0,.8f), FVector2D(1,1));
    Canvas->DrawItem(Item);
}

void AFrostHUD::Icon(FName Name, float X, float Y, float W, float H,
                     FLinearColor Tint, float Fill) {
    if (Fill <= 0) return;
    if (UTexture2D* Tex = HudIcons.FindRef(Name).Get()) {
        DrawTexture(Tex, X+Unit, Y+Unit, W*Fill, H, 0,0,Fill,1, FLinearColor(0,0,0,Tint.A*.9f));
        DrawTexture(Tex, X, Y, W*Fill, H, 0,0,Fill,1, Tint);
    } else {
        DrawRect(Tint, X, Y, W*Fill, H);
    }
}

void AFrostHUD::DrawVitals(const Winter::HudState& State) {
    const float U = Unit;
    const float X = 64*U, Y = Canvas->SizeY - 70*U;
    const float Danger = Winter::Ramp(State.Health, .63f, .22f);
    const float Opacity = .72f + .28f*Danger;
    const float Height = FMath::Max(2.f, (4.f + 2.f*Danger)*U);
    const float Top = Y - Height*.5f;
    const FLinearColor Ink(.008f,.016f,.020f,.68f);
    const FLinearColor Alert(1.f,.17f,.13f);
    const FLinearColor Sign = FMath::Lerp(FLinearColor(.85f,.91f,.92f,Opacity), Alert, Danger);
    // Offset shadow keeps the unboxed instrument readable against sunlit snow.
    auto Cross = [&](float Offset, FLinearColor Color) {
        DrawRect(Color, X+Offset, Y-2.5f*U+Offset, 19*U, 5*U);
        DrawRect(Color, X+7*U+Offset, Y-9.5f*U+Offset, 5*U, 19*U);
    };
    Cross(U, Ink);
    Cross(0, Sign);
    const float Bar = X + 32*U, Width = 136*U;
    DrawRect(Ink, Bar-U, Top-U, Width+2*U, Height+2*U);
    Icon(TEXT("Health_track"), Bar, Top, Width, Height);
    const bool Low = State.Health <= .25f;
    const auto Tint = Low ? FLinearColor(1,.54f,.52f,1) : Sign;
    Icon(Low ? TEXT("Health_low") : TEXT("Health_fill"), Bar, Top, Width, Height,
         Tint, FMath::Max(.012f, State.Health));
    for (int I=1; I<4; ++I)
        DrawRect(Ink, Bar+Width*I*.25f, Top, FMath::Max(1.f,1.5f*U), Height);

    // Heat loss lights the snowflake first. Three rising marks remain legible
    // without relying on colour when a severe freeze also coincides with injury.
    if (State.Chill > .005f) {
        const float A = Winter::Ramp(State.Chill, 0.f, .45f);
        const float Size = (25 + 6*State.Chill)*U;
        const float Start = X+194*U;
        Icon(TEXT("Cold"), Start-Size*.5f, Y-Size*.5f, Size, Size, FLinearColor(.76f,.96f,1,A));
        for (int I=0; I<3; ++I) {
            const float Strength = Winter::Ramp(State.Chill, I*.30f, I*.30f + .29f);
            const float Tick = (8+I*5)*U, L = Start+(22+I*6)*U;
            DrawRect(FLinearColor(0,0,0,.48f*A), L+U, Y-Tick*.5f+U, 3*U, Tick);
            DrawRect(FLinearColor(.56f,.87f,1,A*(.22f+.78f*Strength)), L, Y-Tick*.5f, 3*U, Tick);
        }
    }
}

void AFrostHUD::DrawRounds(const Winter::HudState& State) {
    const float U = Unit, Right = Canvas->SizeX - 64*U, Mid = Canvas->SizeY - 70*U;
    const FString Number = FString::Printf(TEXT("%02d"), State.Reserve);
    const float NumberWidth = 19*U*Number.Len();
    const float Divider = Right - NumberWidth - 16*U;
    for (int I=0; I<State.Capacity; ++I) {
        const float X = Divider - (27 + 18*(State.Capacity-1-I))*U;
        Icon(State.Loaded[I] ? TEXT("Round_full") : TEXT("Round_empty"), X, Mid-16.5f*U, 11*U, 33*U);
    }
    DrawRect(FLinearColor(.88f,.93f,1,.48f), Divider, Mid-12*U, FMath::Max(1.f,1.5f*U), 24*U);
    const auto Font = Gauge ? FSlateFontInfo(Gauge, 26.f*U)
                            : FCoreStyle::GetDefaultFontStyle(TEXT("BoldCondensed"), 26.f*U);
    const FLinearColor Color = State.Reserve ? FLinearColor(.94f,.95f,.89f) : FLinearColor(1,.33f,.21f);
    FCanvasTextItem Count(FVector2D(Right-NumberWidth*.5f, Mid), FText::FromString(Number), Font, Color);
    Count.Font = UEngine::GetMediumFont();
    Count.bCentreX = Count.bCentreY = true;
    Count.EnableShadow(FLinearColor(0,0,0,.88f), FVector2D(U,1.5f*U));
    Canvas->DrawItem(Count);
}

void AFrostHUD::DrawPrompts(const AFrostPawn& Player) {
    const auto& Game = Player.Game;
    const float X = Canvas->SizeX*.5f, H = Canvas->SizeY;
    const FLinearColor Paper(.91f,.92f,.89f), Amber(1,.76f,.45f);
    const float Dot = FMath::Max(3.f,4*Unit);
    DrawRect(FLinearColor(0,0,0,.45f), X-Dot*.5f-1, H*.5f-Dot*.5f-1, Dot+2, Dot+2);
    DrawRect(Paper, X-Dot*.5f, H*.5f-Dot*.5f, Dot, Dot);
    TextAt(Player.Hint, X, H*.56f, 16, Paper, true, true);
    if (Player.Low) TextAt(TEXT("Тихий шаг"), X, H*.61f, 14, Paper, true);
    if (Player.NoticeTime > 0) TextAt(Player.Notice, X, H*.69f, 16, Amber, true);
    if (Game.Reload > 0) TextAt(TEXT("Перезарядка…"), X, H-70*Unit, 15, Paper, true);

    if (Player.UseFrostline) return;
    float Y = H-117*Unit;
    auto Warn = [&](const FString& Value, FLinearColor Color) {
        TextAt(Value, 64*Unit, Y, 15, Color, false, true);
        Y -= 30*Unit;
    };
    if (Game.Full <= 20) Warn(TEXT("Голод"), Amber);
    if (Game.Virus > 0)
        Warn(FString::Printf(TEXT("Вирус %.0f%%"), FMath::CeilToFloat(Game.Virus)), FLinearColor(1,.33f,.27f));
    if (Game.Withdrawal) Warn(TEXT("Ломка • раздражение"), Amber);
    else if (Game.Urge > 0) Warn(TEXT("Тяга"), Amber);
}
