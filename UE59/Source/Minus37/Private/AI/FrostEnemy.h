#pragma once
#include "CoreMinimal.h"

class USceneComponent;
class UProceduralMeshComponent;
struct FWorldGeometry;

struct FEnemyAction
{
    bool HitPlayer = false;
    int Pose = INDEX_NONE;
};

struct FFrostEnemy
{
    bool Icy = false;
    double Scale() const { return Icy ? 1.12 : 1.; }
    USceneComponent* Root = nullptr;
    UProceduralMeshComponent* Model = nullptr;
    FVector Goal = FVector::ZeroVector;
    float Memory = 0, Attack = 1, Health = 100, Walk = 0;
    int Frame = -1;
    void Hear(FVector Source, float Radius);
    FEnemyAction Update(float D, float GameTime, FVector PlayerPosition, bool Friendly, const FWorldGeometry& Geometry);
};
