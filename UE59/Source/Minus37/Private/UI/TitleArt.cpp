#include "Frost.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"

namespace
{
const FLinearColor SnowInk(.95f, .945f, .865f);
const FLinearColor Ember(1.f, .473f, .123f);
const FLinearColor Pale(.57f, .68f, .75f);
const FLinearColor Carbon(.015f, .019f, .019f);
FLinearColor Fade(FLinearColor Color, float Alpha)
{
    Color.A *= FMath::Clamp(Alpha, 0.f, 1.f);
    return Color;
}
} // namespace

void AFrostHUD::TitleBox(float X, float Y, float W, float H, FLinearColor Tint)
{
    DrawRect(Tint, UnitX + X * TitleScale, UnitY + Y * TitleScale, W * TitleScale, H * TitleScale);
}

void AFrostHUD::TitleLabel(const FString& Label, float X, float Y, float Size, FLinearColor Color, bool Heavy,
                           bool Digits)
{
    const float Points = Size * TitleScale;
    const bool IsLogo = Label == TEXT("MINUS 37");
    FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(
        Heavy ? TEXT("BoldCondensed") : TEXT("Regular"), Points);
    if (IsLogo && LogoFont)
        Font = FSlateFontInfo(LogoFont, Points);
    else if (Digits && Gauge)
        Font = FSlateFontInfo(Gauge, Points);
    else if (Size <= 16.f && MenuMonoFont)
        Font = FSlateFontInfo(MenuMonoFont, Points);
    else if (MenuUIFont)
        Font = FSlateFontInfo(MenuUIFont, Points);
    FCanvasTextItem Text(FVector2D(UnitX + X * TitleScale, UnitY + Y * TitleScale), FText::FromString(Label), Font,
                         Color);
    Text.Font = UEngine::GetMediumFont();
    Text.bCentreY = true;
    if (IsLogo)
        Text.EnableShadow(FLinearColor(0, 0, 0, .7f * Color.A), FVector2D(3, 5) * TitleScale);
    Canvas->DrawItem(Text);
}

void AFrostHUD::TitleBackground()
{
    const float W = Canvas->SizeX, H = Canvas->SizeY, T = TitleTime;
    const float Cover = FMath::Max(W / 1672.f, H / 941.f);
    BackdropW = 1672 * Cover;
    BackdropH = 941 * Cover;
    BackdropX = (W - BackdropW) * .5f;
    BackdropY = (H - BackdropH) * .5f;
    DrawRect(FLinearColor(.006f, .012f, .02f), 0, 0, W, H);
    if (Checkpoint)
        DrawTexture(Checkpoint, BackdropX, BackdropY, BackdropW, BackdropH, 0, 0, 1, 1);
    auto Glow = [&](float X, float Y, float Width, float Height, FLinearColor Color)
    {
        if (Vapor)
            DrawTexture(Vapor, BackdropX + (X - Width * .5f) * Cover, BackdropY + (Y - Height * .5f) * Cover,
                        Width * Cover, Height * Cover, 0, 0, 1, 1, Color, BLEND_Translucent);
    };
    const float Beacon = FMath::Pow(FMath::Max(0.f, FMath::Cos(T * 2.35f)), 10.f);
    Glow(1142, 235, 68, 68, {1, .035f, .002f, .65f * Beacon});
    Glow(1324, 682, 208, 148, {1, .033f, .006f, .21f + .045f * FMath::Sin(T * 2)});
    for (float X : {758.f, 926.f})
        Glow(X, 458, 132, 132, {1, .44f, .13f, .19f + .017f * FMath::Sin(T * 1.52f + X)});
    // Advect separate wisps of chimney smoke and low fog at independent speeds.
    for (int I = 0; I < 24; ++I)
    {
        const float U = FMath::Frac(T * .062f + I / 24.f);
        const float X = (I % 2 ? 931 : 976) + U * 208 + 8 * FMath::Sin(U * 17 + I);
        const float Y = (I % 2 ? 217 : 238) - U * 121;
        const float R = 20 + U * 135;
        if (Vapor)
            DrawTexture(Vapor, BackdropX + (X - R) * Cover, BackdropY + (Y - R * .62f) * Cover, R * 2 * Cover,
                        R * 1.24f * Cover, 0, 0, 1, 1, FLinearColor(.022f, .036f, .065f, .32f * FMath::Sin(U * PI)));
    }
    for (int I = 0; I < 10; ++I)
    {
        float U = FMath::Frac(T * .025f + I * .1f);
        Glow(280 + U * 1180, 435 + I % 3 * 70 + 15 * FMath::Sin(T * .37f + I), 650, 85,
             {.31f, .45f, .68f, .082f * FMath::Sin(PI * U)});
    }
    // A deterministic field with three depths, wind drift and individual phases.
    FRandomStream Snow(3701);
    for (int I = 0; I < 355; ++I)
    {
        float Z = Snow.FRand();
        Z = Z * Z;
        float Y = FMath::Frac(Snow.FRand() + T * (.021f + .075f * Z));
        float X = FMath::Frac(2 + Snow.FRand() + T * (.008f + .026f * Z) + .017f * FMath::Sin(T * .7f + I) +
                              .009f * FMath::Cos(Y * 10 + I));
        float R = Cover * (.75f + Z * 2.6f);
        float A = (.19f + .43f * Z) * FMath::Min(1.f, 4 * X + .12f);
        if (I % 9 == 0 && Vapor)
            DrawTexture(Vapor, X * W, Y * H, 4 * R, 4 * R, 0, 0, 1, 1, FLinearColor(.84f, .92f, 1, A * .65f));
        else
            DrawRect(FLinearColor(.84f, .92f, 1, A), X * W, Y * H, R, R * 1.28f);
    }
    const float Dimming = Title.Screen == Winter::Page::Home ? .11f : .60f;
    DrawRect(FLinearColor(.002f, .006f, .01f, Dimming), 0, 0, W, H);
    for (int I = 0; I < 100; ++I)
    {
        const float U = I * .01f;
        DrawRect(FLinearColor(.001f, .004f, .007f, .68f * (1 - U) * (1 - U)), W * .006f * I, 0, W * .006f, H);
        DrawRect(FLinearColor(0, 0, .002f, .72f * U * U), 0, H * (.72f + .0028f * I), W, H * .0028f);
    }
}

void AFrostHUD::TitleDossier(float Alpha, float Offset)
{
    const int I = Title.Selection;
    const float X = 1084 + Offset;
    const TCHAR* Head[] = {TEXT("На морозе"), TEXT("Заражённые"), TEXT("Двустволка")};
    const TCHAR* Lines[][3] = {{TEXT("Ветер пробирает даже через куртку."), TEXT("Если по краям появился иней,"),
                                TEXT("ищи печь. Дрова подбрасывай на G.")},
                               {TEXT("Обычный укус разносит заразу."), TEXT("Удар обледенелого отнимает тепло."),
                                TEXT("После него тяжелее бежать.")},
                               {TEXT("Два ствола. Два выстрела."), TEXT("Пустой контур означает пустой ствол."),
                                TEXT("Нажми R, чтобы зарядить ружьё.")}};
    TitleBox(X - 9, 194, 635, 733, Fade({.45f, .41f, .32f}, Alpha));
    TitleBox(X, 181, 639, 737, Fade({.81f, .782f, .678f}, Alpha));
    const auto Ink = Fade(Carbon, Alpha);
    TitleLabel(TEXT("П О Л Е В О Й   Ж У Р Н А Л"), X + 46, 236, 14, Ink);
    TitleBox(X + 46, 274, 547, 1, Fade(Carbon, .6f * Alpha));
    TitleLabel(Head[I], X + 46, 335, 36, Ink, true);
    TitleLabel(FString::Printf(TEXT("0%d"), I + 1), X + 535, 329, 32, Fade({.46f, .047f, .012f}, Alpha), true, true);
    const float U[] = {.005f, .338f, .005f}, V[] = {.046f, .713f, .379f};
    if (DossierAtlas)
        DrawTexture(DossierAtlas, UnitX + (X + 46) * TitleScale, UnitY + 389 * TitleScale,
                    547 * TitleScale, 232 * TitleScale, U[I], V[I], .32f, .24f,
                    FLinearColor(1, 1, 1, Alpha));
    for (int J = 0; J < 3; J++)
        TitleLabel(Lines[I][J], X + 46, 686 + J * 37, 18, Ink);
    TitleBox(X + 46, 823, 547, 1, Fade(Carbon, .38f * Alpha));
    TitleLabel(TEXT("М И Н У С   3 7     /     С Е В Е Р"), X + 46, 862, 13, Ink);
}

void AFrostHUD::PaintTitle()
{
    using Winter::Page;
    TitleBackground();
    const bool Home = Title.Screen == Page::Home;
    const bool Settings = Title.Screen == Page::Settings;
    const float Alpha = Winter::Ramp(PageTime, 0, .31f);
    const float Shift = 26 * (1 - Alpha);
    const float L = 129 - Shift;
    const auto Paper = Fade(SnowInk, Alpha), Gold = Fade(Ember, Alpha);
    TitleBox(L, 190, 49, 2, Gold);
    TitleLabel(Home ? TEXT("ГЛАВА 01  /  ДО ОТБОЯ")
                    : TEXT("M I N U S    3 7     /     С Е В Е Р"),
               L + 67, 190, 15, Gold);
    if (Home)
    {
        TitleLabel(TEXT("MINUS 37"), L - 8, 322, 106, Paper, true);
    }
    else
    {
        const TCHAR* Heading = Settings                        ? TEXT("Настройки")
                               : Title.Screen == Page::Dossier ? TEXT("Досье")
                                                               : TEXT("Выйти из игры?");
        TitleLabel(Heading, L - 3, 309, 62, Paper, true);
        if (Title.Screen == Page::Dossier)
            TitleDossier(Alpha, Shift);
    }
    const TCHAR* Main[] = {TEXT("Продолжить кооператив"), TEXT("Создать кооператив"), TEXT("Одиночная игра"), TEXT("Досье"), TEXT("Настройки"), TEXT("Выход")};
    const TCHAR* Notes[] = {TEXT("01    На морозе"), TEXT("02    Заражённые"), TEXT("03    Двустволка")};
    const TCHAR* Controls[] = {TEXT("Общая громкость"), TEXT("Музыка меню"), TEXT("Чувствительность мыши"),
                               TEXT("Эффект VHS")};
    const TCHAR* Exit[] = {TEXT("Остаться"), TEXT("Выйти")};
    const float Width = Settings ? 880 : 535;
    const float Y = 492 + RowPosition * 76;
    TitleBox(L, Y, Width, 75, Fade(Carbon, .56f * Alpha));
    for (int J = 0; J < 54; ++J)
    {
        TitleBox(L + Width * J / 54, Y, Width / 54, 75, Fade(Ember, Alpha * .146f * (1 - J / 54.f)));
    }
    TitleBox(L, Y, 3.8f, 75, Gold);
    for (int I = 0; I < Title.Count(); ++I)
    {
        const float Row = 492 + I * 76;
        const auto& Ink = Title.Selection == I ? Gold : Paper;
        const TCHAR* Label = Home                            ? Main[I + 2 - Title.ExtraRows()]
                             : Settings                      ? Controls[I]
                             : Title.Screen == Page::Dossier ? Notes[I]
                                                             : Exit[I];
        const float Emphasis = FMath::Max(0.f, 1 - FMath::Abs(I - RowPosition));
        TitleLabel(Label, L + 14 * Emphasis, Row + 37, Home ? 24 : 22, Ink);
        TitleBox(L, Row + 75, Width, 1.3f, Fade(Pale, .25f * Alpha));
        if (Settings)
        {
            const float Value = I == 2 ? (Options[I] - .15f) / 1.85f : Options[I];
            TitleBox(L + 501, Row + 35, 270, 4, Fade(Pale, .38f * Alpha));
            TitleBox(L + 501, Row + 35, 270 * Value, 4, Gold);
            TitleBox(L + 497 + 270 * Value, Row + 29, 8, 16, Gold);
            TitleLabel(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Options[I] * 100)), L + 798, Row + 37, 18, Ink);
        }
    }
    if (!Settings)
    {
        const float X = L + 495 + 3 * FMath::Sin(TitleTime * 2);
        TitleBox(X, Y + 37, 20, 1.7f, Gold);
        for (int I = 0; I < 7; I++)
        {
            TitleBox(X + 19 - I, Y + 37 - I, 2, 2, Gold);
            TitleBox(X + 19 - I, Y + 37 + I, 2, 2, Gold);
        }
    }
    if (Home)
    {
        TitleLabel(TEXT("СЮЖЕТНАЯ ПЕСОЧНИЦА  /  ВЕЛЬМАР"), L, 1000, 14, Fade(Pale, Alpha));
    }
    else
    {
        const auto Color = BackHover ? Gold : Paper;
        TitleLabel(TEXT("ESC"), L, 992, 16, Color, true);
        TitleLabel(TEXT("Назад"), L + 68, 992, 17, Color);
    }
    TitleLabel(Home ? TEXT("M I N U S   3 7") : TEXT("− 3 7  ° C"), 1640, 1000, 14, Fade(Pale, Alpha));
    const float FadeBlack = Closing ? Winter::Ramp(CloseTime, 0, .72f) : 1 - Winter::Ramp(TitleTime, 0, .7f);
    DrawRect(FLinearColor(0, 0, 0, FadeBlack), 0, 0, Canvas->SizeX, Canvas->SizeY);
}
