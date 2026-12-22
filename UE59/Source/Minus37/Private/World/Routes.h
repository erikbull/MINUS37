#pragma once
#include "CoreMinimal.h"
namespace TimberRoad {
 inline double MillX(double North){
  // Ease the last bend into the south loading gate. Units are centimetres.
  const double T=FMath::Clamp((North-7200.)/97000.,0.,1.);
  return 13000+78000*(T+T*T-T*T*T)+2250*sin(T*UE_DOUBLE_PI*5)*FMath::Square(sin(T*UE_DOUBLE_PI));
 }
 inline FVector2D Axis(int Road,double T){
  if(Road==0)return {3400+12000*cos(T*2*UE_DOUBLE_PI),12000*sin(T*2*UE_DOUBLE_PI)};
  if(Road==1)return {2400,-11958+7058*T};
  const double North=7200+108290*T;
  return {MillX(North),-North};
 }
 inline bool Link(double X,double Y,double M){
  return (Y< -4800+M&&Y> -11958-M&&FMath::Abs(X-2400)<M)||
   (Y< -7200+M&&Y> -115490-M&&FMath::Abs(X-MillX(-Y))<1.75*M);
 }
}

namespace Cedar {
 inline double West(double Y){return FMath::SmoothStep(80.,660.,FMath::Abs(Y)/100)*5700*sin(Y/22000);}
 inline double Axis(double X,int I){return I?TimberRoad::MillX(-X):West(X);}
 inline double Line(double X){
  double A=FMath::SmoothStep(2900.,7400.,FMath::Min(FMath::Abs(X+2182),FMath::Abs(X-36286)));
  return -32500+A*(1350*sin(X/5050)+490*sin(X/1730))*FMath::SmoothStep(-28400.,-20400.,X);
 }
 inline double Width(double X){return 1230+145*sin(X/1340)+92*sin(X/417)+560*FMath::SmoothStep(41700.,48700.,X);}
 inline double Edge(double X,double Y){return FMath::Max(FVector2D(FMath::Max(0.,X-47400.),Y-Line(X)).Size()-Width(FMath::Min(47400.,X)),-28600.-X);}
 inline double Water(double X){return -348+352*FMath::SmoothStep(-28500.,39000.,X);}
 inline bool Deck(double X,double Y){return FMath::Abs(X-West(Y))<323||FMath::Abs(X-TimberRoad::MillX(-Y))<569;}
 inline const FVector2D Lots[]={{22400,-20100},{28500,-20900},{24100,-22600},{30200,-23200},{25500,-25100},{32900,-25200},{27700,-27400},{34500,-27600}};
 inline double Grade(double X,double Y,double Ground,bool Walk){
  if(Y> -18000||Y< -38600||X< -29900||X>52800)return Ground;
  if(Y> -29400&&X>20000&&X<36700){
   for(auto C:Lots){
    double D=FMath::Max(FMath::Abs(X-C.X),FMath::Abs(Y-C.Y));
    if(D<1560)return FMath::Lerp(C.X<25000?195.:315.,Ground,FMath::SmoothStep(870.,1560.,D));
   }
  }
  if(Y> -28000)return Ground;
  double Bank=Edge(X,Y);
  double ToRoad=FMath::Min(FMath::Abs(X-West(Y)),FMath::Abs(X-TimberRoad::MillX(-Y))*.75);
  double H=X<16000?122.:352.;
  double Approach=(1-FMath::SmoothStep(640.,1650.,ToRoad))*(1-FMath::SmoothStep(2400.,3900.,FMath::Abs(Y+32500)));
  Ground=FMath::Lerp(Ground,H,Approach);
  if(Walk&&ToRoad<590)return Ground;
  return FMath::Lerp(Water(X)-120,Ground,FMath::SmoothStep(-280.,1280.,Bank));
 }
}
