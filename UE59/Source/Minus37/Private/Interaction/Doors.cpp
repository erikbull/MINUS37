#include "Player/FrostPawn.h"
#include "Components/SceneComponent.h"

bool AFrostPawn::UseDoor(bool Tap)
{
    FVector P = GetActorLocation();
    for (auto& Door : Geometry.Doors)
    {
        FVector Offset = Door.Center - P;
        if (Offset.Size2D() > 210 || FMath::Abs(Offset.Y) > 118)
            continue;
        if (Offset.Size2D() > 75 && FVector::DotProduct(GetActorForwardVector(), Offset.GetSafeNormal()) < .35)
            continue;
        Hint = Door.Open ? TEXT("E   Закрыть дверь") : TEXT("E   Открыть дверь");
        if (Tap)
        {
            Door.Open = !Door.Open;
            Sound(155, .32f);
            Noise(900);
        }
        return true;
    }
    return false;
}

void AFrostPawn::DoorStep(float D)
{
    for (auto& Door : Geometry.Doors)
    {
        float Next = FMath::FInterpConstantTo(Door.Fraction, Door.Open ? 1.f : 0.f, D, 1.9f);
        if (Next == Door.Fraction)
            continue;
        FRotator Rotation(0, Door.Side * 90 * Next, 0);
        auto Blocked = [&](FVector P)
        {
            FVector V = Rotation.UnrotateVector(P - Door.Pivot->GetComponentLocation());
            return FMath::Abs(V.X) < 43 && V.Y > -38 && V.Y < 210;
        };
        if (Blocked(GetActorLocation()))
            continue;
        bool Occupied = false;
        for (auto& E : Enemies)
            if (E.Health > 0 && Blocked(E.Root->GetComponentLocation()))
            {
                Occupied = true;
                break;
            }
        if (Occupied)
            continue;
        Door.Fraction = Next;
        Door.Pivot->SetRelativeRotation(Rotation);
    }
}
