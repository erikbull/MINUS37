#pragma once
#include "Interaction/ItemKind.h"
class USceneComponent;

struct FFrostItem
{
    USceneComponent* Root;
    EItemKind Kind;
    float Fuel;
};
