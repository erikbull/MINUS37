#pragma once
#include "Frost.h"
#include "TimberLots.h"

inline float WinterSurface(AFrostPawn& Owner,FVector Point,double Feet){
  for(int I=0;I<UE_ARRAY_COUNT(TimberLots::Centers);I++){
   const auto& Lot=TimberLots::Centers[I];
   if(!TimberLots::Upstairs(I) || FMath::Abs(Point.X-Lot.X)>690 || FMath::Abs(Point.Y-Lot.Y)>690)continue;
   const float Base=Owner.Terrain(Lot.X,Lot.Y);
   if(FMath::Abs(Point.Y-Lot.Y-200)<85){
    const double Step=FMath::Clamp((Point.X-Lot.X+300)*.5,0.,300.);
    if(Feet>=Base+Step-30 && (Step>0 || Feet<Base+150))return float(Base+Step);
   }
   if(Feet>Base+220)return Base+300;
  }
  const double Run=3360.-FMath::Abs(Point.X-91000.);
  if(Run>0 && FMath::Abs(FMath::Abs(Point.Y+119000.)-2450.)<80){
   const double Deck=FMath::Min(256.,Run*256./480.);
   if(Feet+32>=Deck)return float(Deck);
  }
  for(const FVector& Base:Owner.CabinBases){
   const double Edge=FMath::Max(FMath::Abs(Point.X-Base.X),FMath::Abs(Point.Y-Base.Y));
   if(Edge<690)return float(Base.Z);
   if(Edge<850)return Owner.SnowHeight(Point,float(FMath::Lerp(Base.Z,double(Owner.Terrain(Point.X,Point.Y)),(Edge-690)/160.)));
  }
  return Owner.SnowHeight(Point,Owner.Terrain(Point.X,Point.Y));
 }
