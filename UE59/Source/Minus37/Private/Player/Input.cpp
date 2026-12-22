#include "Player/FrostPawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"

void AFrostPawn::InputStep(float D, APlayerController* PC)
{
    auto Tap = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto Down = [PC](FKey K) { return PC->IsInputKeyDown(K); };
    if (Tap(EKeys::F8))
        ShowFPS = !ShowFPS;
    if (Tap(EKeys::Escape) || Tap(EKeys::P))
    {
        Menu = !Menu;
        ApplyPreferences(Volume, Sensitivity, VHS);
    }
    if (Menu)
    {
        VHS = FMath::Clamp(VHS + D * (int(Down(EKeys::PageUp)) - int(Down(EKeys::PageDown))), 0.f, 1.f);
        Volume = FMath::Clamp(Volume + D * (int(Down(EKeys::Right)) - int(Down(EKeys::Left))), 0.f, 1.f);
        Sensitivity = FMath::Clamp(Sensitivity + D * (int(Down(EKeys::Up)) - int(Down(EKeys::Down))), .15f, 2.f);
        return;
    }
    if (Game.Hp <= 0)
    {
        if (Tap(EKeys::R))
            UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, TEXT("M37Respawn"));
        return;
    }
    MovePlayer(D, PC);
    if (Smoking > 0 || MovingItem || Game.Weapons.Reload > 0)
    {
        Hint.Empty();
        return;
    }
    if (Tap(EKeys::Tab))
        Game.Bag = !Game.Bag;
    if (Tap(EKeys::B))
        Notify(Game.Craft() ? TEXT("Вакцина готова") : TEXT("Нужны набор и сыворотка"));
    if (Game.Bag)
        return;
    if (Tap(EKeys::One) || Tap(EKeys::Two) || Tap(EKeys::Three))
    {
        if (!Game.Switch(Tap(EKeys::Three) ? 3 : Tap(EKeys::Two) ? 2 : 1))
            Notify(!Game.Weapons.Rifle && Tap(EKeys::Two) ? TEXT("Нет винтовки") : TEXT("Оружие занято"));
    }
    if (Tap(EKeys::R))
    {
        if (Game.StartReload())
        {
            NoticeTime = 0;
            Hint.Empty();
            Sound(Game.Weapons.Shotgun() ? 670 : 540, .19f);
            return;
        }
        bool Full = Game.Weapons.Pistol      ? Game.Weapons.Magazine == 8
                    : Game.Weapons.ScopedGun ? Game.Weapons.RifleLoaded > 0
                                             : Game.Weapons.Ready(0) && Game.Weapons.Ready(1);
        Notify(Full                  ? TEXT("Оружие заряжено")
               : Game.Weapons.Pistol ? TEXT("Нет магазинов")
                                     : TEXT("Нет запасных патронов"));
    }
    if (Tap(EKeys::LeftMouseButton))
        Shoot();
    if (Tap(EKeys::Q))
        Game.Eat();
    if (Tap(EKeys::V))
        Game.Vaccinate();
    if (Tap(EKeys::C))
    {
        if (Game.Smoke())
        {
            Smoking = 4.8f;
            Noise(1200);
            Sound(310, .22f);
            return;
        }
        Notify(!Game.Cigs ? TEXT("Нет сигарет") : !Game.Lighters ? TEXT("Нужна зажигалка") : TEXT("Сейчас нельзя"));
    }
    Interact(GetActorLocation(), Tap(EKeys::E), Tap(EKeys::G));
}

void AFrostPawn::ApplyPreferences(float Master, float Mouse, float Tape)
{
    Volume = Master;
    Sensitivity = Mouse;
    VHS = Tape;
    GConfig->SetFloat(TEXT("Minus37"), TEXT("TapeMix"), VHS, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Minus37"), TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Minus37"), TEXT("Mouse"), Sensitivity, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}
