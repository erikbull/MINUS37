#include "World/WorldGeometry.h"
#include "Components/SceneComponent.h"

bool FWorldGeometry::Clear(FVector A, FVector B, float Pad) const
{
    if (FMath::Abs(B.X) > 6000 || FMath::Abs(B.Y) > 6000)
        return false;
    for (const auto& Door : Doors)
    {
        if (FMath::Min(A.X, B.X) > Door.Center.X + 220 + Pad || FMath::Max(A.X, B.X) < Door.Center.X - 220 - Pad ||
            FMath::Min(A.Y, B.Y) > Door.Center.Y + 220 + Pad || FMath::Max(A.Y, B.Y) < Door.Center.Y - 220 - Pad)
            continue;
        const auto& T = Door.Pivot->GetComponentTransform();
        FVector Start = T.InverseTransformPosition(A), End = T.InverseTransformPosition(B);
        if (FMath::LineBoxIntersection(FBox(FVector(-6, 0, -1), FVector(6, 172, 236)).ExpandBy(Pad), Start, End,
                                       End - Start))
            return false;
    }
    for (const FBox& Box : Blocks)
        if (FMath::LineBoxIntersection(Box.ExpandBy(Pad), A, B, B - A))
            return false;
    return true;
}

bool FWorldGeometry::Indoors(FVector P) const
{
    return FMath::Abs(P.X) < 4800 && FMath::Abs(P.Y) < 4800 &&
           FMath::Abs(FMath::Fmod(FMath::Abs(P.X), 2400.) - 1200) < 700 &&
           FMath::Abs(FMath::Fmod(FMath::Abs(P.Y), 2400.) - 1200) < 700;
}
