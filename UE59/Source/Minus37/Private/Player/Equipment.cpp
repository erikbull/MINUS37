#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

void AFrostPawn::MakeRifle(USceneComponent* Parent)
{
    Piece(Parent, {-22, 0, -3}, {61, 7, 12}, 0x693b29, 1);
    Piece(Parent, {8, 0, 0}, {46, 6, 7}, 0x38414a);
    Piece(Parent, {46, 0, 1}, {3, 3, 68}, 0x252a32, 2)->SetRelativeRotation({90, 0, 0});
    Piece(Parent, {4, 0, 6}, {12, 3, 7}, 0x22252c);
    for (int X : {-11, 4, 19})
        Piece(Parent, {double(X), 0, 10}, FVector(X == 4 ? 4 : 7, X == 4 ? 4 : 7, X == 4 ? 30 : 8), 0x171d24, 2)
            ->SetRelativeRotation({90, 0, 0});
}

void AFrostPawn::Equipment()
{
    auto* Fill = NewObject<UPointLightComponent>(this);
    Fill->SetupAttachment(Eye);
    Fill->SetRelativeLocation({9, -26, 24});
    Fill->SetLightColor(FLinearColor(.71f, .82f, 1));
    Fill->SetAttenuationRadius(155);
    Fill->SetIntensity(115);
    Fill->SetCastShadows(false);
    Fill->RegisterComponent();
    Sidearm = Node(Eye, {38, 11, -11});
    Slide = Node(Sidearm, {0, 0, 0});
    Piece(Sidearm, {-3, 0, -6}, {6, 3.8, 13}, 0x302a27)->SetRelativeRotation({-15, 0, 0});
    Piece(Sidearm, {3, 0, -1}, {19, 3.7, 3}, 0x333b43);
    Loft(Slide,
         {{-7, 0, 1, 1.5, 1.32},
          {-6.7, 0, 1, 1.8, 1.71},
          {-2, 0, 1, 1.8, 1.73},
          {9.5, 0, 1, 1.8, 1.73},
          {12.7, 0, 1, 1.71, 1.52},
          {13, 0, 1, 1.5, 1.4}},
         0x687785, TEXT("Parker"), .31, .29f);
    Piece(Slide, {3.4, 0, 2.71}, {5, 2, .13}, 0x242b2e);
    Piece(Slide, {3.7, 0, 2.79}, {4.25, 1.75, .11}, 0x9c9b8c);
    Piece(Slide, {-7.06, 0, 1.25}, {.28, 2.1, 1.97}, 0x262a2e);
    Piece(Slide, {-7.23, 0, 1.25}, {.18, .66, .66}, 0xb19565, 1);
    Piece(Slide, {12, 0, 3.2}, {1, .5, .9}, 0xdbac71);
    Piece(Slide, {13, 0, 1}, {2, 2, 2}, 0x141519, 2)->SetRelativeRotation({90, 0, 0});
    for (int S : {-1, 1})
    {
        Piece(Slide, {-6, S * 1., 3.2}, {1, .65, 1}, 0x17181a);
        Piece(Slide, {-6.56, S * 1., 3.2}, FVector(.29), 0xebe4bd, 1);
        for (int I = 0; I < 6; I++)
            Piece(Slide, {-5. + I * .65, S * 1.77, 1}, {.26, .14, 2.5}, 0x212730)->SetRelativeRotation({-12, 0, 0});
        Piece(Sidearm, {-4, S * 1.91, -7}, {5, .5, 9}, 0x533d32, 1);
    }
    Mag = Piece(Sidearm, {-5, 0, -9}, {5, 3.4, 10}, 0x161b22);
    Mag->SetRelativeRotation({-15, 0, 0});
    Piece(Sidearm, {3, 0, -5}, {7, .75, .7}, 0x383c3e);
    Piece(Sidearm, {6, 0, -3.6}, {.7, .75, 3}, 0x383c3e);
    Loft(Sidearm,
         {{-24, 4, -21, 6.6, 7},
          {-18, 3, -17, 6.9, 6.4},
          {-15, 2, -14, 5, 4.7},
          {-14, 2, -13, 5.6, 4.9},
          {-12, 1, -12, 4.7, 4.7}},
         0x443f3c, TEXT("Hide"));
    Loft(Sidearm,
         {{-15, 2, -13, 4.8, 4.9},
          {-12, 1, -10, 5.6, 4.6},
          {-9, 1, -8, 4.7, 5.2},
          {-5, 1, -7, 4.3, 5.3},
          {-3, 1, -7, 3.6, 4.7}},
         0x403b37, TEXT("Hide"));
    for (int I = 0; I < 3; I++)
        Loft(Sidearm,
             {{-5, 2, -6.5 - I * 2, 1.7, 1.22},
              {-1, 2, -6.5 - I * 2, 1.5, 1.1},
              {1, 0, -6.5 - I * 2, 1.42, 1.15},
              {2, -2, -6.5 - I * 2, .87, .94}},
             0x393634, TEXT("Hide"));
    Sidearm->SetVisibility(false, true);
    Handset();
    SmokeStick = Node(Glove, {6, 5.5, 5.8});
    Piece(SmokeStick, {-3, 1.15, -.7}, {5.4, 2.4, 2.6}, 0x513b33, 1)->SetRelativeRotation({-17, 8, 0});
    SmokeStick->SetRelativeRotation({8, 54, 0});
    Piece(SmokeStick, {0, 0, 0}, {1, 1, 10}, 0xf6e8d1, 2)->SetRelativeRotation({90, 0, 0});
    Piece(SmokeStick, {-4, 0, 0}, {1.04, 1.04, 2.2}, 0xb57c40, 2)->SetRelativeRotation({90, 0, 0});
    Piece(SmokeStick, {5, 0, 0}, {1.1, 1.1, 1.4}, 0xff6123, 1);
    auto* L = NewObject<UPointLightComponent>(this);
    L->SetupAttachment(SmokeStick);
    L->SetRelativeLocation({5, 0, 1});
    L->SetLightColor(FLinearColor(1, .18f, .035f));
    L->SetAttenuationRadius(24);
    L->SetIntensity(12);
    L->SetCastShadows(false);
    L->RegisterComponent();
    Spark = L;
    SmokeStick->SetVisibility(false, true);
}
