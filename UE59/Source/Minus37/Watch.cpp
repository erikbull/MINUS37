#include "Frost.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

void AFrostPawn::MakeWatch(){
 auto* Bounce=NewObject<UPointLightComponent>(this);Bounce->SetMobility(EComponentMobility::Movable);
 Bounce->SetupAttachment(Eye);Bounce->SetRelativeLocation({14,13,9});
 Bounce->SetIntensity(47);Bounce->SetAttenuationRadius(74);Bounce->SetCastShadows(false);
 Bounce->SetLightColor(FLinearColor(.81f,.9f,1));Bounce->SetSourceRadius(11);Bounce->RegisterComponent();
 const FName Band(TEXT("Twill")),Steel(TEXT("Parker"));
 // Rounded strap edges sink into the wrist. No solid disk across either end.
 Loft(Glove,{{-10.95,0,0,4.27,3.98},{-10.8,0,0,4.87,4.43},{-10.62,0,0,4.99,4.53},{-7.66,0,0,4.91,4.49},{-7.51,0,0,4.82,4.4},{-7.4,0,0,4.24,3.84}},0x282425,Band,.96,.78f);
 for(double X:{-10.46,-7.83}){
  for(int I=0;I<16;I++){
   double A=(I-7.5)*.177;
   Piece(Glove,{X,4.98*FMath::Sin(A),4.56*FMath::Cos(A)},{.07,.42,.07},0x80776d,1)->SetRelativeRotation({0,0,A*57.3});
  }
 }
 Watch=Node(Glove,{-9.19,0,4.54});
 Watch->SetRelativeScale3D(FVector(.86));
 Loft(Watch,{{-3.15,0,0,1.52,.38},{-2.85,0,0,2.4,.74},{-2.1,0,0,2.83,.77},{2.1,0,0,2.83,.77},{2.85,0,0,2.4,.74},{3.15,0,0,1.52,.38}},0x323535,Steel,.36,.35f);
 Loft(Watch,{{-2.89,0,.7,1.69,.13},{-2.49,0,.7,2.25,.25},{2.49,0,.7,2.25,.25},{2.89,0,.7,1.69,.13}},0x948671,Steel,.32,.38f);
 Loft(Watch,{{-2.66,0,.95,1.6,.06},{-2.44,0,.95,2,.15},{2.44,0,.95,2,.15},{2.66,0,.95,1.6,.06}},0x0b1616,Steel,.3,.81f);
 for(int I:{-1,1})for(int J:{-1,1}){
  Piece(Watch,{I*2.39,J*2.28,.76},{.32,.32,.12},0x858074,2);
  Piece(Watch,{I*2.39,J*2.28,.83},{.21,.04,.025},0x171815)->SetRelativeRotation({0,34.*I*J,0});
  Piece(Watch,{I*3.08,J*1.14,0},{.69,.69,.38},0x564f42,2)->SetRelativeRotation({90,0,0});
 }
}

// Project the LCD segments from the actual watch face, including wrist rotation.
void AFrostHUD::Dial(AFrostPawn* P,float ScreenWidth){
 if(!P->Watch)return;
 const auto T=P->Watch->GetComponentTransform();
 if(FVector::DotProduct(T.GetUnitAxis(EAxis::Z),PlayerOwner->PlayerCameraManager->GetCameraLocation()-T.GetLocation())<=0)return;
 const float Alpha=FMath::Clamp((P->WatchBlend-.57f)*3.f,0.f,1.f);
 if(Alpha<=0)return;
 auto Point=[&](double X,double Y){return Project(T.TransformPosition(FVector(X,Y,1.12)));};
 FLinearColor Hue(.49f,.85f,.7f,Alpha);
 auto Line=[&](double X,double Y,double A,double B,double Thickness){
  FVector L=Point(X,Y),R=Point(A,B);
  DrawLine(L.X,L.Y,R.X,R.Y,Hue,FMath::Max(1.f,float(Thickness*ScreenWidth/1920.)));
 };
 auto Digit=[&](int N,double X,double Y,double S){
  constexpr int Bits[]={63,6,91,79,102,109,125,7,127,111};
  constexpr double Ends[][4]={{0,0,1,0},{1,0,1,1},{1,1,1,2},{0,2,1,2},{0,1,0,2},{0,0,0,1},{0,1,1,1}};
  for(int I=0;I<7;I++)if(Bits[N]&(1<<I)){
   const auto& E=Ends[I];
   Line(X+S*E[0],Y+S*E[1],X+S*E[2],Y+S*E[3],S*5);
  }
 };
 int Minutes=(960+int(P->Game.Time))%1440;
 int H=Minutes/60,M=Minutes%60;
 Digit(H/10,-2.05,-1.52,.73);Digit(H%10,-1.09,-1.52,.73);
 Digit(M/10,.36,-1.52,.73);Digit(M%10,1.32,-1.52,.73);
 for(double Y:{-1.11,-.48})Line(-.04,Y,.04,Y,3.8);
 Hue=FLinearColor(.51f,.77f,.94f,Alpha);
 // The city has a fixed ambient temperature, independent of body heat.
 constexpr int Celsius=-37;
 Line(-1.72,.97,-1.25,.97,2.2);
 Digit(-Celsius/10,-.99,.47,.51);Digit(-Celsius%10,-.23,.47,.51);
 Digit(0,.52,.45,.16);
 Line(1.09,.47,1.65,.47,2.2);Line(1.09,.47,1.09,1.49,2.2);Line(1.09,1.49,1.65,1.49,2.2);
}
