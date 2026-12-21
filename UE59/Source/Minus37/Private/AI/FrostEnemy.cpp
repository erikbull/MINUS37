#include "AI/FrostEnemy.h"
#include "World/WorldGeometry.h"
#include "ProceduralMeshComponent.h"

void FFrostEnemy::Hear(FVector Source, float Radius)
{
    if (FVector::Dist(Root->GetComponentLocation(), Source) < Radius)
    {
        Goal = Source;
        Memory = FMath::Clamp(Radius * .0058f, 4.f, 36.f);
    }
}

FEnemyAction FFrostEnemy::Update(float D, float GameTime, FVector P, bool Friendly, const FWorldGeometry& Geometry)
{
    FEnemyAction Result;
    FRotator Rotation = Root->GetRelativeRotation();
    if (Health <= 0)
    {
        Rotation.Roll = FMath::Min(89., Rotation.Roll + D * 160);
        Root->SetRelativeRotation(Rotation);
        return Result;
    }
    FVector A = Root->GetComponentLocation();
    double Dist = (A - P).Size();
    Attack -= D;
    Memory -= D;
    if (Friendly)
    {
        // A sound can draw attention, but never start pursuit or an attack.
        FVector Look = Goal - A;
        if (Memory > 0 && !Look.IsNearlyZero())
            Root->SetRelativeRotation(FMath::RInterpTo(Rotation, Look.Rotation(), D, 4.f));
        if (Model)
        {
            double T = GameTime * 1.9 + A.Y * .009 + A.X * .004;
            Model->SetRelativeRotation({1.7 * FMath::Sin(T), 3 * FMath::Cos(T * .55), 1.2 * FMath::Sin(T * .7)});
        }
        return Result;
    }
    bool Seen = Dist < 1200 && Geometry.Clear(A + FVector(0, 0, 120), P + FVector(0, 0, 120));
    if (Seen)
    {
        Memory = 6;
        Goal = P;
    }
    if (Memory <= 0)
        return Result;
    FVector Forward = (Goal - A).GetSafeNormal();
    if (!Forward.IsNearlyZero())
        Root->SetRelativeRotation(Forward.Rotation());
    if (Seen && Dist < 165 * Scale())
    {
        if (Attack <= 0)
        {
            Attack = 1.5f;
            Result.HitPlayer = true;
        }
        if (Model)
            Model->SetRelativeLocation({FMath::Max(0., Attack - 1.1) * 105., 0, 0});
    }
    else if ((A - Goal).Size() > 50)
    {
        const float Pad = float(32 * Scale());
        float Speed = Seen ? 138 : 116;
        FVector B = A + Forward * Speed * D;
        if (!Geometry.Clear(A, B, Pad))
            B = A + FVector(-Forward.Y, Forward.X, 0) * Speed * D;
        if (Geometry.Clear(A, B, Pad))
            Root->SetWorldLocation(B);
        if (Model)
        {
            Model->SetRelativeLocation(FVector::ZeroVector);
            Walk += D * Speed / 116;
            Model->SetRelativeRotation(
                {-2.1 + 1.4 * FMath::Sin(Walk * 9.42), 2 * FMath::Cos(Walk * 4.71), 2.6 * FMath::Sin(Walk * 4.71)});
            Result.Pose = int(Walk * 12) % 16;
        }
    }

    return Result;
}
