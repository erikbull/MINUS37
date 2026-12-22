#pragma once
#include "CoreMinimal.h"

namespace TimberLots
{
 // Eastern approach, in centimetres.
 inline const FVector2D Centers[] = {
  {21000,-3500},{25000,-5000},{31000,-5000},
  {32000,-2500},{41000,-4000},{44000,-2400},
  {27900,-2600},{36700,-3700}
 };
 inline bool Upstairs(int Index){return Index==0 || Index==4 || Index>=6;}
 inline bool InYard(double X,double Y,double Radius){
  for(const auto& Site:Centers)
   if(FMath::Abs(X-Site.X)<Radius && FMath::Abs(Y-Site.Y)<Radius)return true;
  return false;
 }
}
