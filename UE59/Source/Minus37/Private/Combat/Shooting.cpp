#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"

void AFrostPawn::Shoot()
{
    int Slot = Game.Fire();
    if (Slot < 0)
        return;
    Noise(5200);
    Sound(63, .48f, true);
    FVector From = Eye->GetComponentLocation();
    for (int I = 0; I < (Game.Weapons.Shotgun() ? 9 : 1); I++)
    {
        float A = I * 2.4f, R = .052f * FMath::Sqrt(I / 8.f);
        FVector Dir =
            Eye->GetComponentQuat().RotateVector(FVector(1, R * FMath::Cos(A), R * FMath::Sin(A)).GetSafeNormal());
        double End = 6500;
        for (double T = 25; T <= 6500; T += 25)
            if (!Geometry.Clear(From, From + Dir * T) || From.Z + Dir.Z * T < 0)
            {
                End = T;
                break;
            }
        FFrostEnemy* Victim = nullptr;
        for (auto& E : Enemies)
            if (E.Health > 0)
            {
                const double Half = E.Icy ? 92.25 * E.Scale() : 100.;
                FVector Center = E.Root->GetComponentLocation() + FVector(0, 0, Half);
                double D = FVector::DotProduct(Center - From, Dir);
                FVector Q = Center - (From + Dir * D);
                if (D > 0 && D < End && Q.Size2D() < 34 * E.Scale() && FMath::Abs(Q.Z) < Half)
                {
                    Victim = &E;
                    End = D;
                }
            }
        FVector Point = From + Dir * End;
        if (I < 3)
            DrawDebugLine(GetWorld(),
                          Game.Weapons.Pistol      ? Sidearm->GetComponentLocation()
                          : Game.Weapons.ScopedGun ? LongGun->GetComponentLocation()
                                                   : Flare->GetComponentLocation(),
                          Point, FColor(255, 209, 111), false, .06f, 0, 1.3f);
        if (Victim)
        {
            Victim->Health -= Game.Weapons.Pistol      ? 39
                              : Game.Weapons.ScopedGun ? 145
                                                       : 24 * FMath::Clamp(1 - End / 5500., .34, 1.);
            Splat(Point, Dir);
        }
    }
}
