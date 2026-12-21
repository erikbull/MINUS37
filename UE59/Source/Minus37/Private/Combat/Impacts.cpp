#include "Player/FrostPawn.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"

void AFrostPawn::Splat(FVector Point, FVector Direction)
{
    FVector Center = Point + Direction * 42;
    Center.Z = 3.1;
    for (int I = 0; I < 10; I++)
    {
        FVector V = FMath::VRand();
        V.Z = 0;
        double Size = I < 3 ? 12. : FMath::FRandRange(1.f, 5.f);
        FVector P = Center + V * (I < 3 ? 8. : FMath::FRandRange(12.f, 65.f));
        auto* Patch = Piece(WorldRoot, P, {Size * 2, Size, .32}, I % 2 ? 0x5c1017 : 0x811527, 1);
        Patch->SetRelativeRotation({0, V.Rotation().Yaw, 0});
        Patch->SetCastShadow(false);
        FVector Velocity = (V + Direction) * 190 + FVector(0, 0, FMath::FRandRange(20.f, 210.f));
        Spray.Add({Point, Velocity, .32f});
    }
}

void AFrostPawn::UpdateSpray(float D)
{
    for (int I = Spray.Num() - 1; I >= 0; --I)
    {
        auto& Drop = Spray[I];
        Drop.Life -= D;
        Drop.V.Z -= 980 * D;
        Drop.P += Drop.V * D;
        if (Drop.Life <= 0 || Drop.P.Z < 0)
        {
            Spray.RemoveAtSwap(I);
            continue;
        }
        DrawDebugLine(GetWorld(), Drop.P, Drop.P - Drop.V * .028, FColor(122, 8, 19), false, 0, 0, 1.6f);
    }
}
