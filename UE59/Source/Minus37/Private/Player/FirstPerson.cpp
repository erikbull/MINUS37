#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

void AFrostPawn::BuildViewModel()
{
    Gun = Node(Eye, {32, 15, -14});
    Barrels = Node(Gun, {5, 0, 0});
    Flare = Piece(Barrels, {69, 0, 2}, {16, 9, 10}, 0xffbd46, 1);
    Flare->SetVisibility(false);
    LongGun = Node(Eye, {50, 14, -16});
    MakeRifle(LongGun);
    LongGun->SetVisibility(false, true);
    Glove = Node(Eye, {33, -12, -23});
    Shell = Piece(Glove, {8, 0, 4}, {2.9, 2.9, 7}, 0x982e21, 2);
    Shell->SetRelativeRotation({90, 0, 0});
    Piece(Shell, {0, 0, -43}, {103, 103, 15}, 0xc99745, 2);
    Equipment();
}

void AFrostPawn::UpdateView(float D, bool AimHeld)
{
    float Kick = FMath::Max(0.f, (Game.Weapons.Delay - (Game.Weapons.ScopedGun ? .87f : 0.f)) / .28f);
    bool Aim = AimHeld && !Game.Weapons.Open && !Game.Bag && !MovingItem && Smoking <= 0 && Game.Weapons.Reload <= 0;
    Sight = FMath::FInterpTo(Sight, Aim ? 1.f : 0.f, D, 12.f);
    Bend = FMath::FInterpTo(Bend, Game.Weapons.Open ? 1.f : 0.f, D, 10.f);
    Eye->SetFieldOfView(FMath::Lerp(84.f, Game.Weapons.ScopedGun ? 23.f : 57.f, Sight));
    LongGun->SetRelativeLocation({50. - Kick * 8, 14. * (1 - Sight), -16. + 2 * Sight});
    double Idle = (1 - Sight) * (1 - Bend);
    double Bob = Idle * (.18 * FMath::Sin(Game.Time * 1.83) + Stride * .38 * FMath::Sin(Gait * 2));
    double Drift = Idle * (.14 * FMath::Cos(Game.Time * 1.53) + Stride * .54 * FMath::Cos(Gait));
    Gun->SetRelativeLocation({44. - 6 * Kick - 4 * Sight + 4 * Bend, 14. * (1 - Sight) - 5 * Bend + Drift,
                              -11.8 + 7.86 * Sight + Bob + 2.6 * Bend});
    Gun->SetRelativeRotation(
        {9 * Kick - 1.6 * Idle + 8 * Bend + Bob, -10 * Idle - 19 * Bend + Drift, -5 * Idle - 14 * Bend});
    Barrels->SetRelativeRotation({-44. * Bend, 0, 0});
    Animate(D, Aim, Kick);
    if (Coat->IsVisible() != Game.Bag)
    {
        Dressing->SetVisibility(Game.Bag, true);
        for (auto* Item : {Gun, LongGun, Sidearm, Glove, Sleeve})
            Item->SetHiddenInGame(Game.Bag, true);
    }
    if (Game.Bag)
        Coat->SetRelativeRotation({0, ViewAngle, 0});
    Flare->SetVisibility(Game.Weapons.Shotgun() && Game.Weapons.Delay > .21f);
    for (int I = 0; I < 2; I++)
        Cases[I]->SetVisibility(Game.Weapons.Shotgun() && Game.Weapons.Open && Game.Weapons.Barrel[I] == 1, true);
}

void AFrostPawn::Animate(float D, bool Aim, float Kick)
{
    if (Gun->IsVisible() != Game.Weapons.Shotgun())
        Gun->SetVisibility(Game.Weapons.Shotgun(), true);
    if (Sidearm->IsVisible() != Game.Weapons.Pistol)
        Sidearm->SetVisibility(Game.Weapons.Pistol, true);
    if (LongGun->IsVisible() != Game.Weapons.ScopedGun)
        LongGun->SetVisibility(Game.Weapons.ScopedGun, true);
    for (int I = 0; I < 2; I++)
        Hammers[I]->SetRelativeRotation(
            {FMath::FInterpTo(Hammers[I]->GetRelativeRotation().Pitch, Game.Weapons.Cocked[I] ? 24. : -18., D, 23.), 0,
             0});
    auto Ease = [](double V)
    {
        V = FMath::Clamp(V, 0., 1.);
        return V * V * (3 - 2 * V);
    };
    float Swap = Game.Weapons.Pistol ? FMath::Sin(PI * Game.Weapons.Reload / 1.25f) : 0.f;
    double Bolt = Game.Weapons.ScopedGun ? FMath::Sin(PI * Game.Weapons.Reload / 1.15f) : 0.;
    LongGun->SetRelativeRotation({-12 * Bolt, 0, -29 * Bolt});
    Slide->SetRelativeLocation({Game.Weapons.Magazine ? Kick * -3. : -3., 0, 0});
    Mag->SetRelativeLocation({-5. - Swap * 4, 0, -9. - Swap * 18});
    Smoking = FMath::Max(0.f, Smoking - D);
    Pickup = FMath::Max(0.f, Pickup - D);
    const float Insert = Game.Weapons.Insert;
    const int Chamber = Game.Weapons.Chamber;
    double T = 4.8 - Smoking;
    double Lift = Ease(T / .9) * Ease((4.8 - T) / 1.1);
    double Inhale = Ease((T - .8) / .8) * Ease((3.1 - T) / .85);
    double Reach = Ease((.72 - Pickup) / .34) * Ease(Pickup / .38);
    double Drop = Lift * 24 + Reach * 12;
    Gun->AddLocalOffset({0, 0, -Drop});
    LongGun->AddLocalOffset({0, 0, -Drop});
    Sidearm->SetRelativeLocation(
        {39. - Kick * 3, 11. * (1 - Sight), -10. + 6.2 * Sight - Drop + .27 * Stride * FMath::Sin(Gait * 2)});
    Sidearm->SetRelativeRotation({Kick * 17, -9. * (1 - Sight), -Swap * 36 - 5 * (1 - Sight)});
    FVector Rest =
        Game.Weapons.Pistol ? FVector(32, 10 - 11 * Sight, -20 + 6 * Sight) : FVector(53, Aim ? -3. : 8., -18);
    if (Game.Weapons.Shotgun())
    {
        FVector Hold = Barrels->GetRelativeTransform().TransformPosition({15, -4.4, -5.2});
        Rest = Gun->GetRelativeTransform().TransformPosition(Hold);
    }
    FVector Hand = Rest;
    if (Game.Weapons.Open)
    {
        Hand = {32., -14., -10.};
        if (Insert > 0)
        {
            auto Target = Eye->GetComponentTransform().InverseTransformPosition(Cases[Chamber]->GetComponentLocation());
            Hand = FMath::Lerp(Hand, Target - FVector(10, 0, 4), Ease((.38 - Insert) / .18) * Ease(Insert / .14));
        }
    }
    else if (Game.Weapons.Reload > 0)
        Hand = FMath::Lerp(Rest, FVector(28, 0, -23), Swap + Bolt);
    else if (Smoking > 0)
        Hand = FMath::Lerp(Rest, FVector(35 - Inhale * 11, -14 + Inhale * 6, -10 + Inhale * 2 + FMath::Sin(T * 4) * .5),
                           Lift);
    else if (MovingItem)
    {
        Hand = FMath::Lerp(Rest, FVector(51, -4, -12), Reach);
        double Progress = Ease((.72 - Pickup) / .44);
        FVector Target =
            Eye->GetComponentTransform().TransformPosition(Hand + FVector(9, 0, 6. - Ease((.34 - Pickup) / .34) * 26));
        MovingItem->SetWorldLocation(FMath::Lerp(PickupStart, Target, Progress));
        MovingItem->SetRelativeScale3D(PickupSize * (1 - .56 * Progress));
        if (!Pickup)
        {
            MovingItem->SetVisibility(false, true);
            MovingItem = nullptr;
        }
    }
    Glove->SetRelativeLocation(FMath::VInterpTo(Glove->GetRelativeLocation(), Hand, D, 20));
    double Hold = Game.Weapons.Open || MovingItem || Smoking > 0 || !Game.Weapons.Shotgun() ? 0. : 1.;
    double Support = Game.Weapons.Pistol && !MovingItem && Smoking <= 0 ? 1. - Swap : 0.;
    Glove->SetRelativeRotation(
        FMath::RInterpTo(Glove->GetRelativeRotation(),
                         FRotator(Lift * 4 + Reach * 18 + Hold * 9, Lift * 12 + Swap * 15 + Hold * 15 + Support * 61,
                                  Reach * 36 - Lift * 4 - Hold * 49 - Support * 24),
                         D, 17));
    Grip(D, Reach, Lift);
    Shell->SetRelativeLocation({8, 0, 4});
    Shell->SetRelativeRotation({90, 0, 0});
    if (Insert > .16f)
    {
        auto* Case = Cases[Chamber];
        double Blend = Ease((.38 - Insert) / .212);
        FQuat Axis = Case->GetComponentQuat();
        FVector Target = Case->GetComponentLocation() + Axis.GetForwardVector() * 3.4;
        Shell->SetWorldLocationAndRotation(
            FMath::Lerp(Shell->GetComponentLocation(), Target, Blend),
            FQuat::Slerp(Shell->GetComponentQuat(), Axis * FRotator(90, 0, 0).Quaternion(), Blend));
    }
    Shell->SetVisibility(Insert > .16f, true);
    SmokeStick->SetVisibility(Smoking > 0, true);
    Spark->SetVisibility(Inhale > .1);
}
