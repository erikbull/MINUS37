#include "Player/FrostPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

USceneComponent* AFrostPawn::Node(USceneComponent* Parent, FVector Loc)
{
    auto* C = NewObject<USceneComponent>(this);
    if (Parent)
        C->SetupAttachment(Parent);
    C->SetRelativeLocation(Loc);
    C->RegisterComponent();
    return C;
}
static UMaterialInstanceDynamic* Paint(UPrimitiveComponent* C, FColor Color, FVector Size = FVector::ZeroVector,
                                       bool Wood = false)
{
    auto* Base = Size.IsZero()
                     ? nullptr
                     : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Winter/WinterSurface.WinterSurface"));
    bool Grain = Base != nullptr;
    if (!Base)
        Base =
            LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Base)
        return nullptr;
    auto* M = UMaterialInstanceDynamic::Create(Base, C);
    if (Grain)
    {
        if (Wood)
            M->SetTextureParameterValue(TEXT("Grain"),
                                        LoadObject<UTexture2D>(nullptr, TEXT("/Game/Winter/Timber.Timber")));
        double Repeat = Wood ? 180. : 310.;
        M->SetScalarParameterValue(TEXT("UScale"), FMath::Max(1., FMath::Max(Size.X, Size.Y) / Repeat));
        M->SetScalarParameterValue(TEXT("VScale"), FMath::Max(1., (Size.Z < 30 ? Size.Y : Size.Z) / Repeat));
    }
    M->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
    return M;
}

UStaticMeshComponent* AFrostPawn::Piece(USceneComponent* Parent, FVector Loc, FVector Size, uint32 RGB, int Shape)
{
    const TCHAR* Paths[] = {TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Sphere.Sphere"),
                            TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cone.Cone")};
    auto* C = NewObject<UStaticMeshComponent>(this);
    C->SetupAttachment(Parent);
    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Paths[Shape]));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetRelativeLocation(Loc);
    C->SetRelativeScale3D(Size / 100.);
    bool Wood = RGB == 0x733e27 || RGB == 0x894122 || RGB == 0x785641 || RGB == 0x996c49 || RGB == 0x693b29;
    C->SetMaterial(0, Paint(C, FColor((RGB >> 16) & 255, (RGB >> 8) & 255, RGB & 255),
                            Wood || Size.GetMax() > 220 ? Size : FVector::ZeroVector, Wood));
    C->RegisterComponent();
    return C;
}

UMaterialInstanceDynamic* AFrostPawn::Finish(UPrimitiveComponent* Mesh, uint32 Tint, FName Map, float Rough, float U,
                                             float V)
{
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Winter/WinterSurface.WinterSurface"));
    auto* Mat = UMaterialInstanceDynamic::Create(Base, Mesh);
    if (!DetailMaps.Contains(Map))
    {
        auto* Image = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("Runtime") /
                                                         (Map.ToString() + TEXT(".png")));
        DetailMaps.Add(Map, Image);
        UE_LOG(LogTemp, Display, TEXT("M37 surface %s %dx%d"), *Map.ToString(), Image ? Image->GetSizeX() : 0,
               Image ? Image->GetSizeY() : 0);
    }
    if (auto* Image = DetailMaps[Map].Get())
        Mat->SetTextureParameterValue(TEXT("Grain"), Image);
    Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(FColor(Tint >> 16, Tint >> 8, Tint)));
    Mat->SetScalarParameterValue(TEXT("UScale"), U);
    Mat->SetScalarParameterValue(TEXT("VScale"), V);
    Mat->SetScalarParameterValue(TEXT("Rough"), Rough);
    return Mat;
}

// Rings normal to local X. Signed powers range from rounded boxes to ellipses.
// Duplicate the UV seam but compute normals using both sides of the ring.
USceneComponent* AFrostPawn::Loft(USceneComponent* Parent, std::initializer_list<FSlice> Path, uint32 Tint, FName Map,
                                  double Power, float Rough)
{
    constexpr int Sides = 32, Row = Sides + 1;
    TArray<FVector> P, N;
    TArray<FVector2D> UV;
    TArray<int32> Tri;
    auto Expo = [Power](double X)
    { return FMath::Abs(X) < 1.e-6 ? 0. : FMath::Sign(X) * FMath::Pow(FMath::Abs(X), Power); };
    int Rows = int(Path.size());
    for (const auto& Ring : Path)
    {
        double U = (Ring.X - Path.begin()->X) / ((Path.end() - 1)->X - Path.begin()->X);
        for (int I = 0; I <= Sides; I++)
        {
            double V = double(I) / Sides, A = V * 2 * UE_DOUBLE_PI;
            P.Emplace(Ring.X, Ring.Y + Ring.Width * Expo(FMath::Cos(A)), Ring.Z + Ring.Height * Expo(FMath::Sin(A)));
            UV.Emplace(U, V);
        }
    }
    for (int R = 0; R < Rows; R++)
        for (int I = 0; I <= Sides; I++)
        {
            int A = R * Row + I;
            FVector Across = P[R * Row + (I + 1) % Sides] - P[R * Row + (I + Sides - 1) % Sides];
            FVector Along = P[R == Rows - 1 ? A : A + Row] - P[R == 0 ? A : A - Row];
            N.Add(FVector::CrossProduct(Across, Along).GetSafeNormal());
            if (I < Sides && R + 1 < Rows)
                Tri.Append({A, A + Row, A + 1, A + 1, A + Row, A + Row + 1});
        }
    for (int I = 1; I < Sides - 1; I++)
    {
        int End = (Rows - 1) * Row;
        Tri.Append({0, I, I + 1, End, End + I + 1, End + I});
    }
    auto* Mesh = NewObject<UProceduralMeshComponent>(this);
    Mesh->SetupAttachment(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->CreateMeshSection(0, P, Tri, N, UV, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
    Mesh->SetMaterial(0, Finish(Mesh, Tint, Map, Rough));
    Mesh->RegisterComponent();
    return Mesh;
}
