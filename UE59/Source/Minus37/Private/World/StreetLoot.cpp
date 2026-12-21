#include "Player/FrostPawn.h"
#include "Components/StaticMeshComponent.h"

void AFrostPawn::PopulateItems(FRandomStream& Random)
{
    if (CheckRun || Winter::RifleCache(FMath::RandRange(0, 999)))
    {
        auto* Loot = Node(WorldRoot, {4800, 0, 12});
        MakeRifle(Loot);
        Items.Add({Loot, EItemKind::Rifle, 0});
    }
    const uint32 Tint[] = {0x914123, 0xeac341, 0x324d37, 0x28c5bd, 0xac3636, 0xeee1b2};
    for (int I = 0; I < 120; I++)
    {
        FVector Pos = I < 6 ? FVector(215, I * 62 - 160, 26)
                            : FVector(Random.FRandRange(-5650, 5650),
                                      2400 * Random.RandRange(-2, 2) + Random.FRandRange(-310, 310), 26);
        const EItemKind Kind = I % 17 == 8 ? EItemKind::Magazine : static_cast<EItemKind>(I % 6);
        Pos.Z = 3;
        auto* Obj = Node(WorldRoot, Pos);
        if (Kind == EItemKind::Wood)
        {
            for (int J = 0; J < 3; J++)
                Piece(Obj, {0, 9. * J - 9, 5}, {10, 10, 39}, 0x785641, 2)->SetRelativeRotation({90, 0, 0});
        }
        else if (Kind == EItemKind::Vaccine || Kind == EItemKind::Food)
        {
            double R = Kind == EItemKind::Vaccine ? 9 : 15;
            Piece(Obj, {0, 0, 9}, {R, R, 18}, Tint[static_cast<int>(Kind)], 2);
            Piece(Obj, {0, 0, 9}, {R + .3, R + .3, 10}, 0xe5dfcf, 2);
            Piece(Obj, {0, 0, 19}, {R, R, 2}, 0x888d91, 2);
            if (Kind == EItemKind::Vaccine)
            {
                Piece(Obj, {-5, 0, 9}, {1, 6, 2}, 0xaf2025);
                Piece(Obj, {-5, 0, 9}, {1, 2, 6}, 0xaf2025);
            }
        }
        else if (Kind == EItemKind::Shells)
        {
            Piece(Obj, {0, 0, 6}, {14, 22, 12}, Tint[static_cast<int>(Kind)]);
            for (int J = 0; J < 5; J++)
                Piece(Obj, {0, J * 4. - 8, 13}, {3.6, 3.6, 6}, 0xa98544, 2);
        }
        else
        {
            Piece(Obj, {0, 0, 7}, {7, 11, 14}, Kind == EItemKind::Magazine ? 0x323d46 : Tint[static_cast<int>(Kind)]);
            Piece(Obj, {0, 0, 14}, {7.4, 11.4, 4}, Kind == EItemKind::Cigarettes ? 0x912716 : 0x878880);
        }
        Items.Add(FFrostItem{Obj, Kind, 0});
    }
}
