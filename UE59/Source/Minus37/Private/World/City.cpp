#include "Player/FrostPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AFrostPawn::City()
{
    Piece(WorldRoot, {0, 0, -12}, {12400, 12400, 24}, 0xddecf3);
    SetupLighting();
    FRandomStream Random(37);
    const uint32 Wall[] = {0x475f65, 0x885749, 0x4c6079, 0x967855};
    for (int I = -2; I <= 2; I++)
    {
        for (int Axis = 0; Axis < 2; Axis++)
        {
            auto* Road = Node(WorldRoot, Axis ? FVector(2400. * I, 0, 0) : FVector(0, 2400. * I, 1));
            if (Axis)
                Road->SetRelativeRotation({0, 90, 0});
            auto* Packed = Piece(Road, {0, 0, 0}, {12100, 870, 2}, 0xb8c9d6);
            Packed->SetMaterial(0, Finish(Packed, 0xc0cfdd, TEXT("Road"), .89f, 15, 1));
        }
        for (int J = -2; J <= 2; J++)
        {
            FVector A(I * 2400, J * 2400, 0);
            if ((I + J) % 3 != 0 && !(I == 2 && J == 0))
            {
                // Two specific encounters replace regular walkers in the 16-slot district.
                if (I == 1 && J == 0)
                    SpawnMob({830, -145, 0}, true);
                else
                    SpawnMob(A, I == -1 && J == -1);
            }
            if (I == 2 || J == 2)
                continue;
            A += FVector(1200, 1200, 0);
            int H = 300 * Random.RandRange(2, 5);
            if (J == 0 || J == -2)
                Car(A + FVector(-130, -870, 0), I % 2 ? 0x793f35 : 0x435762);
            Cabin(A, H, Wall[Random.RandRange(0, 3)], (I + 2) * 4 + J + 2);
            Piece(WorldRoot, A + FVector(0, 0, H), {1450, 1450, 45}, 0xf3faff);
            Piece(WorldRoot, A + FVector(-388, 353, H + 77), {106, 133, 143}, 0x645952);
            Piece(WorldRoot, A + FVector(-388, 353, H + 153), {130, 154, 17}, 0xe4e9ef);
            for (int S : {-1, 1})
            {
                for (int Z = 180; Z < H; Z += 300)
                    for (int W : {-480, -180, 180, 480})
                    {
                        uint32 Glass = Random.FRand() < .13f ? 0xffbe6e : 0x233d51;
                        Piece(WorldRoot, A + FVector(702 * S, W, Z), {10, 151, 134}, Glass);
                        Piece(WorldRoot, A + FVector(W, 702 * S, Z), {151, 10, 134}, Glass);
                        Piece(WorldRoot, A + FVector(W, 710 * S, Z - 68), {175, 31, 11}, 0xc5d5e0);
                        Piece(WorldRoot, A + FVector(W, 709 * S, Z), {8, 8, 136}, 0x4f4441);
                        Piece(WorldRoot, A + FVector(W, 710 * S, Z + 20), {155, 9, 7}, 0x4f4441);
                        Piece(WorldRoot, A + FVector(W, 712 * S, Z + 72), {175, 31, 9}, 0x3c3938);
                        if (Z == 180 && W == -480)
                        {
                            for (int Board : {-1, 1})
                                Piece(WorldRoot, A + FVector(W, 719 * S, Z + Board * 27), {189, 7, 24}, 0x785641)
                                    ->SetRelativeRotation({Board * 11., 0, 0});
                        }
                    }
                for (int Corner : {-1, 1})
                {
                    Piece(WorldRoot, A + FVector(Corner * 655, S * 714, H * .5), {15, 15, double(H)}, 0x474b4b, 2);
                    for (int Z = 100; Z < H; Z += 300)
                        Piece(WorldRoot, A + FVector(Corner * 655, S * 714, Z), {20, 20, 7}, 0x76604d, 2);
                }
                Piece(WorldRoot, A + FVector(0, S * 708, 316), {1435, 46, 24}, 0x534c46);
                Piece(WorldRoot, A + FVector(0, S * 718, 332), {1445, 51, 14}, 0xc5d5e0);
                for (int K = 0; K < 12; K++)
                {
                    double L = 17. + FMath::Abs((I * 15 + J * 37 + K * 77) % 58);
                    Piece(WorldRoot, A + FVector(311 + K * 18, S * 743, 315 - L * .5), {6, 6, L}, 0x9caec0, 3)
                        ->SetRelativeRotation({180, 0, 0});
                }
                FVector Tree = A + FVector(816 * S, 620 * S, 0);
                Piece(WorldRoot, Tree + FVector(0, 0, 184), {26, 26, 368}, 0x48312a, 2);
                Geometry.Blocks.Add(FBox(Tree - FVector(13, 13, 0), Tree + FVector(13, 13, 360)));
                for (int B = 0; B < 5; B++)
                {
                    double L = 145. - B * 23;
                    for (int K = 0; K < 5; K++)
                    {
                        FRotator R(-20. - B * 5, K * 72. + B * 51., 0);
                        FVector V = Tree + FVector(0, 0, 135 + B * 63) + R.Vector() * L * .38;
                        Piece(WorldRoot, V, {L * 1.6, L * .73, 56}, 0x1d4140, 1)->SetRelativeRotation(R);
                        Piece(WorldRoot, V + FVector(0, 0, 19), {L * 1.5, L * .69, 40}, 0xd0dee6, 1)
                            ->SetRelativeRotation(R);
                    }
                }
            }
        }
    }
    for (int S : {-1, 1})
    {
        for (int K = -2; K <= 2; K++)
        {
            FVector Base(K * 2400 + 380, S * 421, 0);
            Piece(WorldRoot, Base + FVector(0, 0, 365), {23, 23, 730}, 0x554539, 2);
            Geometry.Blocks.Add(FBox(Base - FVector(12, 12, 0), Base + FVector(12, 12, 730)));
            Piece(WorldRoot, Base + FVector(0, 0, 681), {14, 163, 14}, 0x47372c);
            if (K == 2)
                continue;
            for (int Side : {-1, 1})
                for (int Seg = 0; Seg < 14; Seg++)
                {
                    auto Cable = [&](double T) { return Base + FVector(2400 * T, Side * 64, 696 - 490 * T * (1 - T)); };
                    FVector A = Cable(Seg / 14.), B = Cable((Seg + 1) / 14.);
                    Piece(WorldRoot, (A + B) * .5, {(B - A).Size() + 1, 2.7, 2.7}, 0x22262b)
                        ->SetRelativeRotation((B - A).Rotation());
                }
        }
    }
    SpawnMob({1300, 95, 0});
    Noise(1400);
    PopulateItems(Random);
}
