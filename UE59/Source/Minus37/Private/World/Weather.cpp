#include "Player/FrostPawn.h"
#include "DrawDebugHelpers.h"

void AFrostPawn::UpdateSnow(FVector Origin) const
{
    // Deterministic local snow field, wrapping with the player.
    for (int I = 0; I < 380; I++)
    {
        auto Wrap = [](double X) { return X - 1800. * std::floor(X / 1800.); };
        double X = Wrap(I * 941. + Game.Time * 29. - Origin.X) - 900.;
        double Y = Wrap(I * 367. + Game.Time * 12. - Origin.Y) - 900.;
        double Z = Wrap(I * 489. - Game.Time * (210. + I % 70)) * .38;
        if (!Geometry.Indoors(Origin + FVector(X, Y, Z)))
            DrawDebugPoint(GetWorld(), Origin + FVector(X, Y, Z), 1.6f, FColor(217, 235, 255), false, 0.f);
    }
}
