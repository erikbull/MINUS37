#include "Player/FrostPawn.h"
#include "InputKeyEventArgs.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void AFrostPawn::VerifyWorld()
{
    auto ReloadKey = [this](EInputEvent Event)
    {
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::R, Event,
                                          FPlatformTime::Cycles64()));
    };
    if (CheckStage == 0)
    {
        int Passed = 0, Closed = 0;
        for (auto& Door : Geometry.Doors)
        {
            FVector V(120, 0, 120), C = Door.Center + FVector(0, 0, 120);
            if (!Geometry.Clear(C - V, C + V) && !Geometry.Clear(C - FVector(120, 0, 0), C + FVector(120, 0, 0)))
                Closed++;
            Door.Open = true;
        }
        DoorStep(1);
        for (int I = -2; I < 2; I++)
            for (int J = -2; J < 2; J++)
                for (int S : {-1, 1})
                {
                    FVector A(I * 2400 + 1200, J * 2400 + 1200, 0), B = A + FVector(S * 860, 0, 0);
                    bool OK = Geometry.Clear(B, A, 36) && Geometry.Clear(B, A, 32) && Geometry.Indoors(A) &&
                              !Geometry.Indoors(B);
                    for (int Y : {0, 160})
                    {
                        FVector V(0, Y, 140);
                        OK &= Geometry.Clear(B + V, A + V) == (Y == 0);
                    }
                    if (OK && !Geometry.Clear(B + FVector(0, 160, 0), A + FVector(0, 160, 0), 36))
                        Passed++;
                }
        UE_LOG(LogTemp, Display, TEXT("M37 doors + walls + shots: %d/32"), Passed);
        UE_LOG(LogTemp, Display, TEXT("M37 closed doors: %d/32"), Closed);
        for (auto& Door : Geometry.Doors)
            Door.Open = Door.Center.Y == 1200 && Door.Center.X > 0 && Door.Center.X < 2000;
        DoorStep(1);
        CheckStage++;
    }
    else if (CheckStage == 1 && Game.Time > 2)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Street.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 2 && Game.Time > 3)
    {
        SetActorLocation({710, 1200, 0});
        Yaw = -17;
        CheckStage++;
    }
    else if (CheckStage == 3 && Game.Time > 5)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Inside.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 4 && Game.Time > 6)
    {
        int Models = 0, IcyCount = 0;
        for (const auto& E : Enemies)
        {
            if (E.Model)
                Models++;
            if (E.Icy)
                IcyCount++;
        }
        UE_LOG(LogTemp, Display, TEXT("M37 zombies=%d rimewalker=%d models=%d"), Enemies.Num() - IcyCount, IcyCount,
               Models);
        ensureAlways(IcyCount == 2 && Enemies.Num() - IcyCount == 7 * IcyCount && Models == Enemies.Num());
        SetActorLocation({-2400, 0, 0});
        Yaw = 0;
        Pitch = 0;
        if (Enemies.Num())
        {
            auto& Walker = Enemies.Last();
            Walker.Root->SetWorldLocation({-2260, 0, 0});
            Walker.Attack = 0;
            Noise(500);
        }
        CheckStage++;
    }
    else if (CheckStage == 5 && Game.Time > 9.6)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 friendly=%d health=%.1f infection=%.1f"), Friendly, Game.Hp, Game.Virus);
        Game.Weapons.Delay = 0;
        Shoot();
        CheckStage = 7;
    }
    else if (CheckStage == 100 && Game.Time > 14.6f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Smoke.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 101 && Game.Time > 16.2f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Exhale.png"), true, false);
        CheckStage = 110;
    }
    else if (CheckStage == 110 && Game.Time > 18.3f)
    {
        CheckStage = 101;
        Game.Switch(3);
        CheckStage++;
    }
    else if (CheckStage == 102 && Game.Time > 19)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Pistol.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 103 && Game.Time > 20)
    {
        SetActorLocation({0, 0, 0});
        Yaw = 0;
        Pitch = 0;
        Game.Hp = 100;
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::E, IE_Pressed,
                                          FPlatformTime::Cycles64()));
        CheckStage++;
    }
    else if (CheckStage == 104 && Game.Time > 20.35f)
    {
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::E, IE_Released,
                                          FPlatformTime::Cycles64()));
        UE_LOG(LogTemp, Display, TEXT("M37 pickup=%d pistol=%d"), MovingItem != nullptr, Game.Weapons.Pistol);
        FScreenshotRequest::RequestScreenshot(TEXT("Pickup.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 105 && Game.Time > 21)
    {
        Game.Switch(1);
        Game.Hp = 100;
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::RightMouseButton,
                                          IE_Pressed, FPlatformTime::Cycles64()));
        CheckStage++;
    }
    else if (CheckStage == 106 && Game.Time > 21.7f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Aim.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 107 && Game.Time > 22)
    {
        auto* PC = CastChecked<APlayerController>(GetController());
        PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::RightMouseButton,
                                        IE_Released, FPlatformTime::Cycles64()));
        PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::LeftControl,
                                        IE_Released, FPlatformTime::Cycles64()));
        Game.Hp = 100;
        SetActorLocation({611, 6, 0});
        Yaw = 34;
        Pitch = -8;
        CheckStage++;
    }
    else if (CheckStage == 108 && Game.Time > 23)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Car.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 109 && Game.Time > 23.7f)
    {
        SetActorLocation({-125, -50, 0});
        Yaw = 0;
        Pitch = -4;
        Game.Hp = 100;
        for (auto& E : Enemies)
            if (E.Model && E.Health > 0)
            {
                E.Root->SetWorldLocation({178, -50, 0});
                E.Goal = GetActorLocation();
                E.Memory = 5;
                break;
            }
        CheckStage = 111;
    }
    else if (CheckStage == 111 && Game.Time > 24.65f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Walker.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 112 && Game.Time > 25.4f)
    {
        SetActorLocation({710, 1200, 0});
        Game.Hp = 100;
        Game.Switch(3);
        Game.Fire();
        ReloadKey(IE_Pressed);
        CheckStage++;
    }
    else if (CheckStage == 113 && Game.Time > 25.55f)
    {
        ReloadKey(IE_Released);
        CheckStage++;
    }
    else if (CheckStage == 114 && Game.Time > 26.9f)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 R pistol=%d mags=%d"), Game.Weapons.Magazine, Game.Weapons.Mags);
        Game.Weapons.Rifle = true;
        Game.Weapons.Rounds = 1;
        Game.Switch(2);
        ReloadKey(IE_Pressed);
        CheckStage++;
    }
    else if (CheckStage == 115 && Game.Time > 27.05f)
    {
        ReloadKey(IE_Released);
        CheckStage++;
    }
    else if (CheckStage == 116 && Game.Time > 28.35f)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 R rifle=%d reserve=%d"), Game.Weapons.RifleLoaded, Game.Weapons.Rounds);

        SetActorLocation({0, 0, 0});
        Yaw = 0;
        Pitch = 0;
        Game.Bag = true;
        CheckStage++;
    }
    else if (CheckStage == 117 && Game.Time > 29.15f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Survivor.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 118 && Game.Time > 29.65f)
    {
        Game.Bag = false;
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::W, IE_Pressed,
                                          FPlatformTime::Cycles64()));
        CheckStage++;
    }
    else if (CheckStage == 119 && Game.Time > 30.1f)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 walk speed=%.1f"), Travel.Size());
        CastChecked<APlayerController>(GetController())
            ->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), EKeys::W, IE_Released,
                                          FPlatformTime::Cycles64()));
        CheckStage++;
    }
    else if (CheckStage == 120 && Game.Time > 30.45f)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 stopped=%.1f"), Travel.Size());
        SetActorLocation({0, 0, 0});
        Yaw = 0;
        Pitch = -3;
        Game.Switch(1);
        for (auto& E : Enemies)
            if (E.Health > 0)
            {
                E.Root->SetWorldLocation({140, 0, 0});
                E.Goal = GetActorLocation();
                E.Memory = 4;
                break;
            }
        CheckStage++;
    }
    else if (CheckStage == 121 && Game.Time > 31.5f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Infected.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 122 && Game.Time > 32.f)
    {
        SetActorLocation({0, 2400, 0});
        Yaw = 0;
        Pitch = -10;
        bool Selected = false;
        for (auto& E : Enemies)
        {
            if (!E.Icy || Selected)
            {
                E.Root->SetWorldLocation({-3200, -3200, 0});
                continue;
            }
            Selected = true;
            E.Root->SetWorldLocation({425, 2400, 0});
            E.Goal = GetActorLocation();
            E.Memory = 8;
            UE_LOG(LogTemp, Display, TEXT("M37 rimewalker health=%.0f scale=%.2f"), E.Health, E.Scale());
        }
        CheckStage++;
    }
    else if (CheckStage == 123 && Game.Time > 33.4f)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Rimewalker.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 124 && Game.Time > 34.f)
    {
        Pitch = 6;
        for (auto& E : Enemies)
            if (E.Icy)
            {
                E.Root->SetWorldLocation({150, 2400, 0});
                E.Attack = 0;
                break;
            }
        CheckStage++;
    }
    else if (CheckStage == 125 && Game.Time > 35.8f)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 contact friendly=%d hp=%.0f frost=%.0f"), Friendly, Game.Hp, Game.Frostbite);
        FScreenshotRequest::RequestScreenshot(TEXT("RimeClose.png"), true, false);
        CheckStage++;
    }
    else if (CheckStage == 126 && Game.Time > 36.3f)
    {
        // Only the automated session enables combat for one hit.
        Friendly = false;
        for (auto& E : Enemies)
            if (E.Icy)
                E.Attack = 0;
        CheckStage++;
    }
    else if (CheckStage == 127)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 test strike hp=%.0f frost=%.0f virus=%.0f speed=%.1f"), Game.Hp,
               Game.Frostbite, Game.Virus, Game.Speed(false, false));
        Friendly = true;
        CheckStage++;
    }
    else if (CheckStage == 128 && Game.Time > 36.9f)
    {
        CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
        CheckStage++;
    }
    else if (CheckStage >= 7 && CheckStage < 100 && Game.Time > 10)
    {
        struct FStroke
        {
            float At;
            FKey Key;
            bool Down;
        };
        static const FStroke Sequence[] = {{10.1f, EKeys::LeftControl, true},
                                           {10.5f, EKeys::R, true},
                                           {10.62f, EKeys::R, false},
                                           {11.02f, EKeys::LeftControl, true}};
        auto* PC = CastChecked<APlayerController>(GetController());
        if (CheckStage == 7)
        {
            Game.Hp = 100;
            SetActorLocation({710, 1200, 0});
            Yaw = 0;
            Pitch = 0;
        }
        int Index = CheckStage - 7;
        if (Index < UE_ARRAY_COUNT(Sequence))
        {
            auto& Key = Sequence[Index];
            if (Game.Time > Key.At)
            {
                if (Index == 3)
                    FScreenshotRequest::RequestScreenshot(TEXT("Reload.png"), true, false);
                PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Key.Key,
                                                Key.Down ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
                CheckStage++;
            }
        }
        else if (Game.Time > 13.3f)
        {
            UE_LOG(LogTemp, Display, TEXT("M37 key test: Ctrl=%d height=%.0f ready=%d/%d ammo=%d"), Low,
                   Eye->GetRelativeLocation().Z, Game.Weapons.Ready(0), Game.Weapons.Ready(1), Game.Weapons.Ammo);
            CheckStage = 100;
            Game.Cigs = 1;
            Game.Smoke();
            Smoking = 4.8f;
        }
    }
}
