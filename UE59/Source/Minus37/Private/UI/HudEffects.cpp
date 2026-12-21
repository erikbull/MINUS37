#include "UI/FrostHUD.h"
#include "Player/FrostPawn.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#if !UE_BUILD_SHIPPING
#include "ImageUtils.h"
#include "Misc/Paths.h"
#endif

namespace
{
UTexture2D* MakeHudMask(int32 Size, TArray64<uint8>& Bytes)
{
    auto* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Bytes);
    if (Texture)
    {
        Texture->AddressX = TA_Clamp;
        Texture->AddressY = TA_Clamp;
        Texture->Filter = TF_Bilinear;
        Texture->UpdateResource();
    }
    return Texture;
}

uint8 Byte(float Value)
{
    return uint8(FMath::RoundToInt(FMath::Clamp(Value, 0.f, 1.f) * 255.f));
}

// Grow small paired crystal branches inward. Seeded once so nothing flickers.
// Geometry uses 16:9 screen-space lengths even though the mask is square.
void AddRime(TArray64<uint8>& Pixels, int32 Size)
{
    FRandomStream Random(37037);
    const FVector2D Aspect(.5625, 1.);
    auto Stroke = [&](FVector2D Start, FVector2D Offset, float Light)
    {
        const int Steps = FMath::Max(1, FMath::CeilToInt(Offset.Size() * 1.5));
        for (int I = 0; I < Steps; ++I)
        {
            const float T = float(I) / Steps;
            const FVector2D Point = Start + Offset * T;
            const int X = FMath::FloorToInt(Point.X), Y = FMath::FloorToInt(Point.Y);
            if (X < 0 || Y < 0 || X >= Size || Y >= Size)
                continue;
            uint8* Color = &Pixels[(Y * Size + X) * 4];
            const float A = Light * (1.f - T * .72f);
            Color[0] = 255;
            Color[1] = FMath::Max(Color[1], Byte(.87f + .13f * A));
            Color[2] = FMath::Max(Color[2], Byte(.66f + .31f * A));
            Color[3] = FMath::Max(Color[3], Byte(A));
        }
    };
    for (int Edge = 0; Edge < 4; ++Edge)
    {
        for (int N = 0; N < 84; ++N)
        {
            const float Along = Random.FRand() * Size;
            const FVector2D Root =
                Edge % 2 ? FVector2D(Along, Edge == 1 ? 0 : Size - 1) : FVector2D(Edge == 0 ? 0 : Size - 1, Along);
            const float Angle = 90.f * Edge + Random.FRandRange(-49.f, 49.f);
            const float Length = Random.FRandRange(24.f, 114.f);
            const FVector2D Spine = FVector2D(Length, 0).GetRotated(Angle) * Aspect;
            const float Alpha = Random.FRandRange(.45f, .94f);
            Stroke(Root, Spine, Alpha);
            for (int Pair = 1; Pair <= 9; ++Pair)
            {
                const float T = Pair * .093f;
                const float Reach = Length * (1.f - T) * Random.FRandRange(.12f, .4f);
                for (int Sign : {-1, 1})
                {
                    const FVector2D Branch = FVector2D(Reach, 0).GetRotated(Angle + Sign * 54) * Aspect;
                    Stroke(Root + Spine * T, Branch, Alpha * (1.f - .35f * T));
                }
            }
        }
    }
}
} // namespace

// Bake each mask once. Runtime animation changes UVs and tint only.
void AFrostHUD::BuildMasks()
{
    TArray64<uint8> Breath, Ice, Injury;
    constexpr int32 Size = 1024;
    Ice.Reserve(Size * Size * 4);
    Injury.Reserve(Size * Size * 4);
    for (int32 Y = 0; Y < Size; ++Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const float U = (X + .5f) * 2.f / Size - 1.f;
            const float V = (Y + .5f) * 2.f / Size - 1.f;
            const FVector2D P(U * 1.77f, V);
            const float Radius = FMath::Sqrt(U * U + V * V);
            const float Rim = FMath::Max(FMath::Abs(U), FMath::Abs(V));
            const float Fog = FMath::PerlinNoise2D(P * 4.7);
            const float Grain = FMath::PerlinNoise2D(P * 31.) + .42f * FMath::PerlinNoise2D(P * 122.);
            const float Edge = Winter::Ramp(.55f * Rim + .45f * Radius + .04f * Fog, .48f, 1.19f);
            const float Rime = Winter::Ramp(Rim + .055f * Fog + .035f * Grain, .873f, 1.077f);
            const float White = FMath::Clamp(.17f + Rime + .10f * Grain, 0.f, 1.f);
            const float Frost = Edge * (.66f + .11f * Fog) + Rime * (.37f + .21f * Grain);
            // BGRA. Icy blue at the inner edge, white at the outer edge.
            Ice.Append({255, Byte(.72f + .26f * White), Byte(.32f + .65f * White), Byte(Frost)});

            // Keep the strongest blood tint near the top and bottom, leaving
            // both sides readable when cold and injury occur together.
            const float Wound = Winter::Ramp(.58f * Radius + .42f * Rim + .055f * Fog, .42f, 1.26f);
            const float Weight = .035f + .965f * Winter::Ramp(FMath::Abs(V), .37f, .96f);
            Injury.Append(
                {Byte(.095f), Byte(.028f), Byte(.65f + .18f * Fog), Byte(Wound * Weight * (.96f + .08f * Grain))});
        }
    }
    AddRime(Ice, Size);
#if !UE_BUILD_SHIPPING
    if (CaptureIndex >= 0)
    {
        const auto Export = [&](const TCHAR* Name, TArray64<uint8>& Data)
        {
            FImageView Image(reinterpret_cast<const FColor*>(Data.GetData()), Size, Size);
            FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir() / Name), Image);
        };
        Export(TEXT("M37HUD_Ice.png"), Ice);
        Export(TEXT("M37HUD_Injury.png"), Injury);
    }
#endif
    IceMask = MakeHudMask(Size, Ice);
    InjuryMask = MakeHudMask(Size, Injury);

    for (int Y = 0; Y < 128; ++Y)
    {
        for (int X = 0; X < 128; ++X)
        {
            const FVector2D V((X - 63.5) / 64., (Y - 63.5) / 64.);
            const double Edge = FMath::Max(0., 1. - V.SizeSquared());
            const double Detail = .55 + .34 * FMath::PerlinNoise2D(V * 5) + .2 * FMath::PerlinNoise2D(V * 13);
            Breath.Append({255, 255, 255, Byte(.96f * Edge * Edge * Detail)});
        }
    }
    Vapor = MakeHudMask(128, Breath);
}

void AFrostHUD::DrawExposure(const Winter::HudState& State, float HitFlash, float Seconds)
{
    Exposure.Update(State, Seconds);
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    auto Overlay = [&](UTexture2D* Texture, float Strength, float Wave)
    {
        if (!Texture || Strength < .002f)
            return;
        const float Inset = .016f - .012f * Wave;
        const float Span = 1.f - 2.f * Inset;
        DrawTexture(Texture, 0, 0, W, H, Inset, Inset, Span, Span,
                    FLinearColor(1, 1, 1, Strength * (.92f + .075f * Wave)));
    };
    if (Exposure.Ice > .002f)
    {
        const float Amount = Exposure.Ice * (1.f - .25f * Exposure.Red);
        DrawRect(FLinearColor(.62f, .84f, 1.f, .145f * Amount), 0, 0, W, H);
        Overlay(IceMask, Amount, Exposure.IceWave);
    }
    const float Damage = FMath::Clamp(HitFlash * 1.6f, 0.f, 1.f);
    if (Damage > 0 || Exposure.Red > .002f)
    {
        const float Tint = FMath::Max(.09f * Exposure.Red * (1.f - .65f * Exposure.Ice), .17f * Damage);
        DrawRect(FLinearColor(.55f, .009f, .016f, Tint), 0, 0, W, H);
        Overlay(InjuryMask, FMath::Max(Exposure.Red, Damage), Exposure.RedWave);
    }
}

void AFrostHUD::DrawAtmosphere(const AFrostPawn& Player)
{
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    if (Vapor && Player.GetSmokingTime() > 0 && Player.GetSmokingTime() < 2.8f)
    {
        for (int I = 0; I < 28; ++I)
        {
            const float A = (2.8f - Player.GetSmokingTime()) - I * .04f;
            if (A <= 0 || A >= 1.55f)
                continue;
            const float X = W * (.48f + .08f * A + .023f * FMath::Sin(A * 6 + I * .39f));
            const float Y = H * (.8f - .41f * A);
            const float R = H * (.032f + A * .095f);
            DrawTexture(Vapor, X - R, Y - R, 2 * R, 2 * R, 0, 0, 1, 1,
                        FLinearColor(.72f, .81f, .87f, .11f * FMath::Sin(A * 2)), BLEND_Translucent, 1, false,
                        I * 79 + A * 61, FVector2D(.5, .5));
        }
    }
    if (Player.GetTapeMix() > 0)
    {
        for (int Y = 0; Y < H; Y += 4)
            DrawRect(FLinearColor(0, 0, .03f, Player.GetTapeMix() * .016f), 0, Y, W, 1);
    }
}
