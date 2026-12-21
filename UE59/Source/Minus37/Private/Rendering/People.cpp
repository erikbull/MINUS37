#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// Profiles in centimetres. Each row also identifies a horizontal strip in
// the supplied front/rear turnaround. The two halves share geometric normals.
namespace
{
struct FBand37
{
    double Z, X, Y, Depth, Width, V, U, Span;
};
struct FBody37
{
    TArray<FVector> P, N;
    TArray<FVector2D> UV;
    TArray<int32> T;
    bool Hero, Icy;
    double Phase;
    FBody37(bool Player, double Cycle, bool Frozen = false) : Hero(Player), Icy(Frozen), Phase(Cycle) {}
    void Skin(std::initializer_list<FBand37> Bands, int Side = 0, int Limb = 0, bool Face = false)
    {
        constexpr int Steps = 24, Row = Steps + 1;
        double Front = Hero ? 162 : Face ? 120 : 170, Back = Hero ? 901 : Face ? 543 : 889;
        if (Icy)
        {
            Front = Face ? 124 : 139;
            Back = Face ? 862 : 897;
        }
        int Base = P.Num();
        for (int Half = 0; Half < 2; Half++)
        {
            int R = 0;
            for (auto B : Bands)
            {
                for (int I = 0; I < Row; I++)
                {
                    double A = UE_DOUBLE_PI * (double(I) / Steps - .5 + Half);
                    double C = FMath::Cos(A), S = FMath::Sin(A);
                    double X = B.X + B.Depth * C, Y = B.Y * Side + B.Width * S;
                    double Z = B.Z;
                    if (Icy && Face && C > 0)
                    {
                        X -= 1.4 * FMath::Exp(-FMath::Square(FMath::Abs(Y) - 4.) * .52 - FMath::Square(Z - 170) * .65);
                    }
                    else if (Face && C > 0)
                    {
                        double Nose = FMath::Exp(-Y * Y * .35);
                        X += Nose * C * FMath::Max(0., 2.8 - FMath::Abs(Z - 168) * .55);
                        X -= 1.1 * FMath::Exp(-FMath::Square(FMath::Abs(Y) - 3.4) * .36 - FMath::Square(Z - 171) * .65);
                    }
                    if (!Hero && Limb)
                    {
                        double Swing = Side * Phase;
                        if (Limb == 1)
                        {
                            double Flex = FMath::Clamp((91 - Z) / 87., 0., 1.);
                            X += Swing * Flex * 28;
                            Z += Flex * (4 * Phase * Phase + FMath::Max(0., -Swing) * 3);
                        }
                        else
                            X -= Swing * FMath::Clamp((149 - Z) / 63., 0., 1.) * 16;
                    }
                    double U = B.U * Side + S * B.Span;
                    UV.Emplace(((Half ? Back : Front) + (Half ? U : -U)) / 1280., B.V / (Hero ? 640. : 853.));
                    int Id = P.Emplace(X, Y, Z);
                    if (R && I < Steps)
                        T.Append({Id - Row, Id, Id - Row + 1, Id - Row + 1, Id, Id + 1});
                }
                R++;
            }
        }
        int Rows = int(Bands.size());
        for (int H = 0; H < 2; H++)
        {
            int Start = Base + H * Rows * Row;
            for (int R = 0; R < Rows; R++)
                for (int I = 0; I < Row; I++)
                {
                    int Id = Start + R * Row + I, Other = Base + (1 - H) * Rows * Row + R * Row;
                    FVector Across = P[I == Steps ? Other + 1 : Id + 1] - P[I ? Id - 1 : Other + Steps - 1];
                    FVector Along = P[R == Rows - 1 ? Id : Id + Row] - P[R ? Id - Row : Id];
                    N.Add(FVector::CrossProduct(Across, Along).GetSafeNormal());
                }
        }
    }
    void Rimewalker()
    {
        // Sample the two full figures for the body, the lower portrait for the head.
        auto Band = [](double Z, double X, double Y, double Depth, double Width)
        { return FBand37{Z, X, Y, Depth, Width, 453 - Z * 2.39, Y * 2.39, Width * 2.04}; };
        Skin({Band(102, 0, 0, 5, 6), Band(108, 0, 0, 9, 10), Band(115, -1, 0, 9, 10), Band(124, -2, 0, 7, 7),
              Band(130, -3, 0, 7.5, 7.5), Band(138, -3, 0, 9, 10), Band(145, -3, 0, 11, 13), Band(151, -3, 0, 13, 16),
              Band(157, -3, 0, 14, 20), Band(162, -3, 0, 13, 19), Band(167, -2, 0, 11, 13), Band(171, 1, 0, 9, 8),
              Band(175, 4, 0, 5, 5)});
        for (int I = 0; I < 7; I++)
        {
            double Z = 132 + I * 6, X = -10 - 6 * FMath::Sin(I * .45), W = 2 + I * .44;
            Skin({Band(Z - 5, X + 3, 0, 1, 1), Band(Z - 2, X, 0, 3, W), Band(Z + 1, X, 0, 4, W),
                  Band(Z + 3, X + 1, 0, 3, W * .75), Band(Z + 5, X + 4, 0, 1, .4)});
        }
        Skin({{159, 16, 0, .4, .4, 717, 0, 3},
              {161, 15, 0, 3, 2, 704, 0, 16},
              {163, 14, 0, 4.7, 3.8, 686, 0, 28},
              {166, 13, 0, 6.6, 5.3, 667, 0, 42},
              {170, 11, 0, 8, 6.6, 628, 0, 54},
              {173, 10, 0, 9.3, 7.4, 602, 0, 62},
              {177, 8, 0, 10, 7.8, 566, 0, 63},
              {181, 6, 0, 8, 6.7, 534, 0, 52},
              {183, 6, 0, 6, 5, 517, 0, 38},
              {184.5, 6, 0, .2, .2, 509, 0, 2}},
             0, 0, true);
        for (int S : {-1, 1})
        {
            Skin({Band(1, 5, 19, 14, 9), Band(3, 5, 19, 15, 9), Band(6, 3, 19, 12, 7), Band(10, 0, 19, 8, 6),
                  Band(16, -1, 18, 6, 5), Band(24, -3, 18, 5, 4.5), Band(39, -7, 18, 3.4, 3.5), Band(49, -8, 18, 4, 4),
                  Band(59, -5, 17, 6, 5.4), Band(66, 0, 15, 5, 4.5), Band(72, 4, 13, 5, 4), Band(75, 6, 12, 5.4, 4.6),
                  Band(79, 5, 12, 5, 4.3), Band(91, 1, 11, 6, 5.5), Band(103, -1, 9, 8, 6.3), Band(111, -1, 6, 7, 6),
                  Band(117, -1, 5, 4, 4)},
                 S, 1);
            const double W = S < 0 ? 1. : 0.;
            Skin({Band(99, 4, 37, 4, 3.4), Band(105, 3, 37, 3.6 + W * 2, 3 + W * 2),
                  Band(113, 1, 36, 4 + W * 4, 3.7 + W * 4), Band(121, 0, 34, 4.6 + W * 5, 4.3 + W * 4),
                  Band(128, -2, 31, 4 + W * 4, 4 + W * 3), Band(133, -3, 29, 4.1 + W * 2, 3.8 + W * 2),
                  Band(139, -4, 26, 4.2, 4), Band(150, -3, 22, 6, 5), Band(156, -3, 19, 8, 6), Band(160, -3, 18, 7, 6),
                  Band(164, -3, 16, 4, 3), Band(165, -3, 15, .3, .3)},
                 S, 2);
            Skin({Band(87, 7, 37, 5.4, 3.8), Band(92, 6, 37, 6.3, 4 + W), Band(98, 5, 37, 4, 3.8),
                  Band(103, 4, 37, 3.7, 3.1)},
                 S, 2);
            for (int J = 0; J < 4; J++)
            {
                double X = 3.5 + J * 2.6, Z = 69 + FMath::Abs(J - 1.6) * 2.5;
                Skin({Band(Z, X + 3, 31, .18, .18), Band(Z + 2, X + 2, 33, .98, .85), Band(Z + 6, X + 1, 36, 1.15, 1.1),
                      Band(83, X, 37.5, 1.25, 1.25), Band(89, X, 37, 1.36, 1.4)},
                     S, 2);
            }
            Skin({Band(79, 13, 28, .15, .15), Band(83, 13, 28, 1.5, 1.4), Band(88, 12, 30, 1.7, 1.7),
                  Band(92, 10, 33, 2.4, 2.1), Band(96, 8, 36, 1, 1)},
                 S, 2);
        }
    }
    void Build()
    {
        if (Icy)
        {
            Rimewalker();
            return;
        }
        if (Hero)
        {
            Skin({{69, 0, 0, 15, 24, 386, 0, 76},
                  {71, 0, 0, 16, 24.5, 380, 0, 76},
                  {87, 0, 0, 15, 23, 330, 0, 71},
                  {104, 0, 0, 14, 22, 279, 0, 69},
                  {113, 0, 0, 14.4, 21, 250, 0, 66},
                  {120, 0, 0, 13, 21, 227, 0, 65},
                  {132, 0, 0, 15, 22, 189, 0, 67},
                  {144, 0, 0, 15, 23, 151, 0, 71},
                  {151, 0, 0, 13, 23, 129, 0, 71},
                  {155, 0, 0, 12, 19, 116, 0, 57},
                  {159, 0, 0, 10, 12, 102, 0, 33},
                  {160, 0, 0, 6, 6, 100, 0, 17}});
            Skin({{139, 0, 0, 13, 17, 166, 0, 52},
                  {149, 0, 0, 15, 21, 135, 0, 64},
                  {155, 0, 0, 15, 19, 114, 0, 56},
                  {161, -3, 0, 11, 15, 96, 0, 44},
                  {165, -4, 0, 9, 11, 85, 0, 32},
                  {165, -3, 0, 8, 8, 89, 0, 24}});
            Skin({{157, 2, 0, 6, 6, 107, 0, 16},
                  {160, 3, 0, 8, 7, 98, 0, 19},
                  {165, 2, 0, 10, 8, 81, 0, 22},
                  {171, 1, 0, 10.5, 9, 63, 0, 25},
                  {175, 0, 0, 11, 10, 51, 0, 28},
                  {180, -1, 0, 11, 10, 35, 0, 28},
                  {184, -1, 0, 8, 8, 23, 0, 23},
                  {186, -1, 0, 4, 4, 19, 0, 11},
                  {186.5, -1, 0, .1, .1, 19, 0, 1}});
        }
        else
        {
            Skin({{96, 0, 0, 12, 18, 234, 0, 43},
                  {98, 0, 0, 13, 19, 228, 0, 44},
                  {103, 0, 0, 12, 17, 218, 0, 41},
                  {109, 0, 0, 13, 18, 201, 0, 42},
                  {117, 0, 0, 12, 17, 179, 0, 41},
                  {120, 0, 0, 13.4, 18, 175, 0, 42},
                  {129, 1, 0, 14, 19, 152, 0, 44},
                  {131, 1, 0, 13, 18, 146, 0, 43},
                  {140, 1, 0, 14, 20, 124, 0, 47},
                  {147, 2, 0, 12, 21, 106, 0, 49},
                  {151, 2, 0, 10, 16, 94, 0, 38},
                  {154, 3, 0, 9, 10, 86, 0, 23},
                  {158, 4, 0, 9, 9, 76, 0, 21},
                  {159, 4, 0, 7, 7, 75, 0, 16}});
            Skin({{153, 4, 0, 7, 6, 765, 0, 45},
                  {159, 6, 0, 7, 6, 731, 0, 40},
                  {160, 9, 0, 6, 4, 726, 0, 24},
                  {162, 9, 0, 7, 5.4, 713, 0, 34},
                  {164, 8, 0, 8, 6, 692, 0, 40},
                  {166, 7, 0, 8, 6.6, 680, 0, 46},
                  {168, 7, 0, 8.5, 7.3, 666, 0, 51},
                  {169, 6, 0, 9.3, 7.8, 656, 0, 55},
                  {171, 6, 0, 9, 7.6, 638, 0, 54},
                  {173, 6, 0, 9.8, 8, 625, 0, 58},
                  {176, 5, 0, 10, 8.3, 602, 0, 61},
                  {180, 4, 0, 9, 7.7, 580, 0, 54},
                  {182, 4, 0, 7, 6, 568, 0, 42},
                  {184, 4, 0, 4, 3.8, 561, 0, 25},
                  {184.5, 4, 0, .1, .1, 558, 0, 1}},
                 0, 0, true);
        }
        for (int S : {-1, 1})
        {
            double K = Hero ? 3.14 : 2.55;
            auto Leg = [&](double Z, double X, double Y, double D, double W)
            { return FBand37{Z, X, Y, D, W, (Hero ? 612. : 488.) - Z * K, Y * K, W * K * .77}; };
            Skin({Leg(1, 4, 15, 14, 6), Leg(2, 4, 15, 15, 6.4), Leg(4, 4, 15, 15, 6.4), Leg(7, 3, 15, 14, 6),
                  Leg(10, 1, 15, 10, 5.9), Leg(14, 0, 15, 7, 5.6), Leg(19, 0, 15, 7, 6), Leg(21, 0, 15, 8, 6.6),
                  Leg(24, 0, 15, 6.7, 6), Leg(31, 0, 14, 7, 6.7), Leg(43, 1, 13, 7.2, 6.6), Leg(48, 2, 13, 8, 7),
                  Leg(50, 2, 13, 7.1, 6.5), Leg(53, 2, 13, 8, 7.4), Leg(57, 1, 12, 7.6, 7), Leg(67, 0, 12, 9, 8),
                  Leg(80, 0, 10, 10, 8.4), Leg(90, 0, 9, 11, 9.5), Leg(101, 0, 8, 12, 10)},
                 S, 1);
            auto Arm = [&](double Z, double X, double Y, double W)
            {
                double V = Hero ? FMath::Min(346., 610 - 3.13 * Z) : 108 + (147 - Z) * 2.02;
                double U = Hero ? (Z < 91 ? 97. : Y * 3.13) : 55 + (V - 108) * .69;
                return FBand37{Z, X, Y, W * 1.09, W, V, U, W * (Hero ? (Z < 91 ? 1.5 : 2.65) : 2.06)};
            };
            Skin({Arm(91, 5, 31, 5), Arm(94, 5, 31, 5.8), Arm(96, 5, 31, 5), Arm(102, 3, 30, 6), Arm(110, 1, 29, 6.6),
                  Arm(113, 0, 29, 5.8), Arm(116, -1, 28, 7), Arm(119, -1, 28, 6), Arm(128, 0, 26, 7.2),
                  Arm(140, 0, 23, 7.7), Arm(146, 0, 21, 7), Arm(150, 0, 20, 5), Arm(152, 0, 19, 1)},
                 S, 2);
            Skin({Arm(82, 6, 32, 3.4), Arm(86, 6, 32, 4.2), Arm(91, 5, 31, 3.3), Arm(95, 5, 31, 3.8)}, S, 2);
            for (int J = -2; J <= 2; J++)
            {
                double X = 6 + J * 1.65, Z = J == 2 ? 80. : 76. + FMath::Abs(J);
                Skin(
                    {Arm(Z, X + 1, 30.5, .4), Arm(Z + 1, X + .5, 31, .81), Arm(Z + 4, X, 32, .87), Arm(86, X, 32, .95)},
                    S, 2);
            }
            if (Hero)
            {
                // Helmet headset and twin optical tubes.
                Skin({{166, 0, 9, 2, 1, 77, 27, 3},
                      {169, 0, 9, 4, 2, 68, 28, 4},
                      {175, 0, 9, 4, 2, 50, 27, 4},
                      {178, 0, 9, 2, 1, 42, 26, 3}},
                     S);
                Skin({{174, 11, 4, 4, 1, 54, 13, 4},
                      {175, 12, 4, 6, 3, 51, 13, 8},
                      {179, 12, 4, 6, 3, 39, 13, 8},
                      {180, 11, 4, 4, 1, 37, 13, 4}},
                     S);
            }
            else
            {
                Skin({{164, 5, 7, 1, .4, 692, 57, 3}, {169, 5, 7, 2, 1.6, 650, 60, 8}, {172, 5, 7, 1, .5, 633, 56, 4}},
                     S, 0, true);
            }
        }
    }
};
} // namespace

void AFrostPawn::PoseEnemy(FFrostEnemy& E, int Index)
{
    if (E.Frame == Index)
        return;
    // All walkers share the same 16 immutable poses, built lazily on the game thread.
    static TArray<FBody37> Cache[2];
    auto& Poses = Cache[E.Icy ? 1 : 0];
    if (Poses.IsEmpty())
    {
        for (int I = 0; I < 16; I++)
            Poses.Emplace(false, FMath::Sin(I * UE_DOUBLE_PI / 16), E.Icy);
    }
    auto& Body = Poses[Index];
    if (Body.P.IsEmpty())
        Body.Build();
    if (E.Frame < 0)
    {
        E.Model->CreateMeshSection(0, Body.P, Body.T, Body.N, Body.UV, {}, {}, false);
        auto* Skin = Finish(E.Model, 0xffffff, E.Icy ? TEXT("Rimewalker") : TEXT("Infected"), E.Icy ? .51f : .77f);
        Skin->SetVectorParameterValue(TEXT("Color"),
                                      E.Icy ? FLinearColor(1.63f, 1.9f, 2.15f) : FLinearColor(3.45f, 3.35f, 3.2f));
        E.Model->SetMaterial(0, Skin);
    }
    else
        E.Model->UpdateMeshSection(0, Body.P, Body.N, Body.UV, {}, {});
    E.Frame = Index;
}

void AFrostPawn::Outfit()
{
    FBody37 Body(true, 0);
    Body.Build();
    Coat = NewObject<UProceduralMeshComponent>(this);
    Dressing = Node(Eye, FVector::ZeroVector);
    auto* Backdrop = Piece(Dressing, {71, 0, 0}, {1, 260, 180}, 0x22221f);
    Backdrop->SetCastShadow(false);
    auto Light = [&](USceneComponent* Parent, FVector Loc, float Power, float Radius, FLinearColor Color)
    {
        auto* L = NewObject<UPointLightComponent>(this);
        L->SetupAttachment(Parent);
        L->SetRelativeLocation(Loc);
        L->SetCastShadows(false);
        L->SetAttenuationRadius(Radius);
        L->SetIntensity(Power);
        L->SetLightColor(Color);
        L->SetSourceRadius(12);
        L->RegisterComponent();
        return L;
    };
    Light(Dressing, {31, -30, 22}, 26, 57, FLinearColor(1, .87f, .71f));
    Light(Dressing, {61, 3, 14}, 17, 32, FLinearColor(.61f, .78f, 1));
    Light(Eye, {57, -55, 57}, 268, 460, FLinearColor(.91f, .97f, 1))->SetSourceRadius(24);
    Coat->SetupAttachment(Dressing);
    Coat->SetRelativeLocation({54, -14, -21});
    Coat->SetRelativeScale3D(FVector(.225));
    Coat->SetCastShadow(false);
    Coat->CreateMeshSection(0, Body.P, Body.T, Body.N, Body.UV, {}, {}, false);
    auto* Leather = Finish(Coat, 0xffffff, TEXT("Survivor"), .74f);
    Leather->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.75f, 1.75f, 1.75f));
    Coat->SetMaterial(0, Leather);
    Coat->RegisterComponent();
    Dressing->SetVisibility(false, true);
    UE_LOG(LogTemp, Display, TEXT("M37 outfit triangles=%d"), Body.T.Num() / 3);
}
