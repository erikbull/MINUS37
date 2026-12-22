#include "Frost.h"
#include "Engine/Canvas.h"

namespace {
const FLinearColor PanelInk(.008f,.016f,.022f,.82f);
const FLinearColor PaperWhite(.90f,.92f,.89f);
const FLinearColor Lamp(.94f,.66f,.38f);
}

void AFrostHUD::DrawInventory(const FWinterRules& G) {
    // The model remains in the middle. Both lists are anchored to the edges.
    const float U = Unit;
    const float X = 52*U;
    const float Y = 68*U;
    const int Minutes = (960 + int(G.Time)) % 1440;
    DrawRect(PanelInk, X, Y, 314*U, 266*U);
    const float Left = X+22*U;
    TextAt(FString::Printf(TEXT("−37 °C     /     %02d:%02d"), Minutes/60, Minutes%60),
           Left, Y+31*U, 19, Lamp, false, true);
    auto Reading = [&](const TCHAR* Name, float Value, int Index) {
        const float Baseline = Y+(72+34*Index)*U;
        TextAt(Name, Left, Baseline, 14, PaperWhite);
        TextAt(FString::Printf(TEXT("%.0f"), Value), Left+240*U, Baseline, 16, PaperWhite, true, true);
    };
    Reading(TEXT(""), G.Hp, 0);
    DrawRect(PaperWhite, Left+3*U, Y+70*U, 18*U, 4*U);
    DrawRect(PaperWhite, Left+10*U, Y+63*U, 4*U, 18*U);
    Reading(TEXT(""), G.Heat, 1);
    Icon(TEXT("Cold"), Left+U, Y+95*U, 22*U, 22*U);
    Reading(TEXT("Сытость"), G.Full, 2);
    Reading(TEXT("Вирус, %"), G.Virus, 3);
    Reading(TEXT("Обморожение, %"), G.Frostbite, 4);
    Reading(G.Withdrawal ? TEXT("Ломка, %") : TEXT("Тяга, %"), G.Urge, 5);
    const float Right = Canvas->SizeX - 436*U;
    DrawRect(PanelInk, Right, Y, 384*U, 507*U);
    const float Start = Right+24*U;
    TextAt(TEXT("КАРМАНЫ"), Start, Y+33*U, 20, Lamp, false, true);
    auto Row = [&](const TCHAR* Name, int Count, int Index) {
        const float Baseline = Y+(78+32*Index)*U;
        TextAt(Name, Start, Baseline, 14, PaperWhite);
        TextAt(FString::FromInt(Count), Start+311*U, Baseline, 16, PaperWhite, true, true);
    };
    Row(TEXT("Дрова"), G.Wood, 0);
    Row(TEXT("Зажигалки"), G.Lighters, 1);
    Row(TEXT("Патроны для двустволки"), G.Ammo, 2);
    Row(TEXT("Винтовочные патроны"), G.Rounds, 3);
    Row(TEXT("Магазины пистолета"), G.Mags, 4);
    Row(TEXT("Еда    Q"), G.Food, 5);
    Row(TEXT("Вакцины    V"), G.Med, 6);
    Row(TEXT("Сигареты    C"), G.Cigs, 7);
    Row(TEXT("Наборы"), G.Kit, 8);
    Row(TEXT("Сыворотка"), G.Serum, 9);
    TextAt(TEXT("B   Создать вакцину"), Start, Y+412*U, 14, Lamp);
    TextAt(TEXT("R   Перезарядить     G   Огонь"), Start, Y+444*U, 14, Lamp);
    TextAt(TEXT("Мышь   Осмотр     Tab   Закрыть"), Start, Y+476*U, 14, Lamp);
}

void AFrostHUD::DrawMenu(const AFrostPawn& Player) {
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    DrawRect(PanelInk, 0, 0, W, H);
    const float X = W*.5f-246*Unit, Y = H*.5f-125*Unit;
    TextAt(Player.Menu ? (Player.Coop ? TEXT("КООПЕРАТИВ    /    МЕНЮ") : TEXT("MINUS 37    /    ПАУЗА")) : (Player.Coop ? TEXT("НУЖНА ПОМОЩЬ") : TEXT("ВЫ ПОГИБЛИ")), X, Y, 28, Lamp, false, true);
    if (Player.Coop && !Player.Menu) {
        TextAt(FString::Printf(TEXT("Возвращение через %d с"), FMath::CeilToInt(Player.RescueLeft)), X, Y+68*Unit, 18, PaperWhite);
        TextAt(TEXT("Товарищ может поднять вас клавишей E"), X, Y+110*Unit, 16, Lamp);
        TextAt(TEXT("При возвращении вещи останутся здесь"), X, Y+148*Unit, 16, PaperWhite);
        return;
    }
    if (!Player.Menu) {
        TextAt(TEXT("R    Начать заново"), X, Y+68*Unit, 18, PaperWhite);
        return;
    }
    TextAt(FString::Printf(TEXT("Громкость     ←  %d%%  →"), FMath::RoundToInt(Player.Volume*100)),
           X, Y+66*Unit, 18, PaperWhite);
    TextAt(FString::Printf(TEXT("Мышь              ↓  %d%%  ↑"), FMath::RoundToInt(Player.Sensitivity*100)),
           X, Y+108*Unit, 18, PaperWhite);
    TextAt(FString::Printf(TEXT("VHS   PgUp / PgDn   %d%%"), FMath::RoundToInt(Player.VHS*100)),
           X, Y+150*Unit, 16, PaperWhite);
    TextAt(Player.Coop && Player.HasAuthority() ? TEXT("F5    Сохранить мир      F8    FPS") : TEXT("F8    Показать / скрыть FPS"), X, Y+192*Unit, 16, PaperWhite);
    TextAt(TEXT("F6    Сменить HUD     − / +    Размер"), X, Y+226*Unit, 16, PaperWhite);
    if (Player.UseFrostline)
        TextAt(Player.PinCritical ? TEXT("H    Закрепление низкого HP включено") : TEXT("H    Закрепление низкого HP выключено"), X, Y+258*Unit, 16, PaperWhite);
    TextAt(TEXT("Esc / P    Продолжить      Alt+F4    Выход"), X, Y+306*Unit, 16, Lamp);
}

void AFrostHUD::DrawFrameRate(bool Visible) {
    const double Now = FPlatformTime::Seconds();
    if (SampleStart == 0) SampleStart = Now;
    else ++SampleFrames;
    if (Now - SampleStart >= .5) {
        DisplayedFPS = FMath::RoundToInt(SampleFrames / (Now - SampleStart));
        SampleStart = Now;
        SampleFrames = 0;
    }
    if (Visible) {
        const FString Value = DisplayedFPS < 0 ? TEXT("— FPS") : FString::Printf(TEXT("%d FPS"), DisplayedFPS);
        TextAt(Value, Canvas->SizeX-87*Unit, 48*Unit, 14, FLinearColor(.85f,.9f,.93f,.74f), true, true);
    }
}
