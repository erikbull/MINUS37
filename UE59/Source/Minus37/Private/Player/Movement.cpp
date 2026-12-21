#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void AFrostPawn::MovePlayer(float D, APlayerController* PC)
{
    auto Down = [PC](FKey K) { return PC->IsInputKeyDown(K); };
    float DX = 0, DY = 0;
    PC->GetInputMouseDelta(DX, DY);
    if (Game.Bag)
    {
        ViewAngle = FMath::UnwindDegrees(ViewAngle + DX * .55f);
        DX = DY = 0;
    }
    const float Scale = .145f * Sensitivity * FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView * .5f)) / .9004f;
    Yaw = FMath::UnwindDegrees(Yaw + DX * Scale);
    Pitch = FMath::Clamp(Pitch + DY * Scale, -81.f, 81.f);
    SetActorRotation(FRotator(0, Yaw, 0));
    Eye->SetRelativeRotation(
        FRotator(Pitch, 0, Game.Urge * (Game.Withdrawal ? .014 : .004) * FMath::Sin(Game.Time * 6)));
    FVector P = GetActorLocation();
    FVector Move = GetActorForwardVector() * (int(Down(EKeys::W)) - int(Down(EKeys::S))) +
                   GetActorRightVector() * (int(Down(EKeys::D)) - int(Down(EKeys::A)));
    Low = Down(EKeys::LeftControl) || Down(EKeys::RightControl);
    Eye->SetRelativeLocation({0, 0, FMath::FInterpTo(Eye->GetRelativeLocation().Z, Low ? 105. : 170., D, 10.)});
    bool Sprint = !Low && Down(EKeys::LeftShift) && !Down(EKeys::RightMouseButton) && Down(EKeys::W);
    if (Game.Bag)
        Move = FVector::ZeroVector;
    const FVector Desired = Move.GetSafeNormal() * Game.Speed(Low, Sprint) * (1 - .4 * Sight);
    Travel = FMath::VInterpConstantTo(Travel, Desired, D, Move.IsNearlyZero() ? 6800. : 4900.);
    FVector Delta = Travel * D;
    FVector Start = P;
    for (int I = 0; I < 2; I++)
    {
        FVector Q = P;
        Q[I] += Delta[I];
        if (Geometry.Clear(P, Q, 36))
            P = Q;
        else
            Travel[I] = 0;
    }
    SetActorLocation(P);
    float Distance = float((P - Start).Size2D());
    Stride = FMath::FInterpTo(Stride, FMath::Min(1.25f, float(Travel.Size2D() / 570.)), D, 12.f);
    Gait += Distance * (Low ? .018f : .0149f);
    if (Distance > .001 && Game.Time >= Foot)
    {
        Foot = Game.Time + (Sprint ? .31f : .51f);
        Noise(Winter::StepNoise(Low, Sprint));
    }
}
