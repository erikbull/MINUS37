#pragma once
#include "CoreMinimal.h"
class USceneComponent;

struct FWinterDoor
{
    USceneComponent* Pivot;
    FVector Center;
    int Side;
    float Fraction = 0;
    bool Open = false;
};

// Shared by movement, line of sight, ballistics and heat checks.
struct FWorldGeometry
{
    TArray<FWinterDoor> Doors;
    TArray<FBox> Blocks;
    bool Clear(FVector A, FVector B, float Pad = 0) const;
    bool Indoors(FVector P) const;
};
