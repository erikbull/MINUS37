#include "Player/FrostPawn.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"

void AFrostPawn::FirePit(FVector Pos, bool Stove)
{
    auto* C = Node(WorldRoot, Pos);
    Piece(C, {0, 0, Stove ? 47. : 12.}, {86, 86, Stove ? 94. : 24.}, 0x49332b, 2);
    if (Stove)
        Piece(C, {0, 0, 150}, {23, 23, 130}, 0x313944, 2);
    auto* L = NewObject<UPointLightComponent>(this);
    L->SetupAttachment(C);
    L->SetRelativeLocation({0, 0, 115});
    L->SetLightColor(FLinearColor(1, .27f, .04f));
    L->SetIntensity(3200);
    L->SetAttenuationRadius(530);
    L->RegisterComponent();
    Items.Add(FFrostItem{C, EItemKind::Fire, 50});
}

bool AFrostPawn::UpdateFires(float D, FVector Origin)
{
    bool Hot = false;
    for (auto& Item : Items)
        if (Item.Kind == EItemKind::Fire)
        {
            Item.Fuel = FMath::Max(0.f, Item.Fuel - D);
            FVector Pos = Item.Root->GetComponentLocation();
            for (USceneComponent* Child : Item.Root->GetAttachChildren())
                if (auto* Light = Cast<UPointLightComponent>(Child))
                    Light->SetVisibility(Item.Fuel > 0);
            if (Item.Fuel > 0)
            {
                if (FVector::Dist2D(Pos, GetActorLocation()) < 400 &&
                    Geometry.Clear(Pos + FVector(0, 0, 90), Origin + FVector(0, 0, 90)))
                    Hot = true;
                DrawDebugSolidBox(GetWorld(), Pos + FVector(0, 0, 60),
                                  FVector(12, 12, 34 + 6 * FMath::Sin(Game.Time * 12)), FColor::Orange, false, 0.f, 0);
            }
        }
    return Hot;
}
