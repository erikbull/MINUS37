#include "Player/FrostPawn.h"
#include "Components/SceneComponent.h"

void AFrostPawn::PickUp(FFrostItem& Item)
{
    Game.Collect(Item.Kind);
    if (Item.Kind == EItemKind::Rifle)
        Notify(TEXT("2 • винтовка    1 • двустволка"));
    Pickup = .72f;
    MovingItem = Item.Root;
    PickupStart = MovingItem->GetComponentLocation();
    PickupSize = MovingItem->GetRelativeScale3D();
    Item.Kind = EItemKind::Taken;
    Sound(520, .16f);
}

void AFrostPawn::Interact(FVector P, bool UsePressed, bool TendFirePressed)
{
    FFrostItem* Pick = nullptr;
    FFrostItem* Fire = nullptr;
    double Best = 260;
    Hint.Empty();
    static const TCHAR* Names[] = {TEXT("Дрова"),   TEXT("Зажигалка"), TEXT("Патроны"),
                                   TEXT("Вакцина"), TEXT("Консервы"),  TEXT("Сигареты"),
                                   TEXT("Огонь"),   TEXT("Винтовка"),  TEXT("Винтовочный патрон"),
                                   TEXT("Набор"),   TEXT("Сыворотка"), TEXT("Магазин пистолета")};
    static_assert(UE_ARRAY_COUNT(Names) == static_cast<int>(EItemKind::Taken));
    for (auto& Item : Items)
    {
        if (Item.Kind == EItemKind::Taken)
            continue;
        double Dist = FVector::Dist2D(P, Item.Root->GetComponentLocation());
        if (Dist >= 260 ||
            !Geometry.Clear(P + FVector(0, 0, 110), Item.Root->GetComponentLocation() + FVector(0, 0, 15)))
            continue;
        if (Item.Kind == EItemKind::Fire)
            Fire = &Item;
        else if (Dist < Best)
        {
            Best = Dist;
            Pick = &Item;
        }
    }
    if (UseDoor(UsePressed))
        return;
    if (Pick)
    {
        Hint = FString(TEXT("E   ")) + Names[static_cast<int>(Pick->Kind)];
        if (UsePressed)
        {
            PickUp(*Pick);
        }
    }
    if (Fire)
        Hint += FString::Printf(TEXT("    G   +40 с    Осталось %.0f с"), Fire->Fuel);
    if (TendFirePressed && Game.Lighters > 0)
    {
        if (Fire && Game.Wood)
        {
            Game.Wood--;
            Fire->Fuel += 40;
        }
        else if (!Fire && Game.Wood >= 3 && Geometry.Clear(P, P + GetActorForwardVector() * 160, 45))
        {
            Game.Wood -= 3;
            FirePit(P + GetActorForwardVector() * 160, false);
        }
    }
}
