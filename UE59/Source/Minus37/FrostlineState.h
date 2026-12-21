#pragma once
#include "Rules.h"

struct FFrostlineState {
 bool Cold=false,Infected=false,Starving=false,Shotgun=true,Reloading=false,First=true;
 int Left=1,Right=1;
 float LastHP=100,LastTime=0,HealthUntil=-1,AmmoUntil=-1;
 float HPAlpha=0,AmmoAlpha=0,ColdAlpha=0,VirusAlpha=0,FoodAlpha=0;
 static void Fade(float& Value,bool Show,float D){
  Value=std::clamp(Value+D*(Show?1.f/.15f:-1.f/.35f),0.f,1.f);
 }
 void Advance(const FWinterRules& G,bool Check,bool Pin){
  float D=First?0.f:std::max(0.f,G.Time-LastTime);
  LastTime=G.Time;
  if(G.Heat<=35||G.Frostbite>0)Cold=true;
  else if(G.Heat>=45)Cold=false;
  Infected=G.Virus>0;
  Starving=G.Full<=0;
  if(LastHP!=G.Hp)HealthUntil=G.Time+3;
  LastHP=G.Hp;
  if(G.Shotgun()&&(G.Reload>0||Reloading||!Shotgun||G.Barrel[0]!=Left||G.Barrel[1]!=Right))
   AmmoUntil=G.Time+2;
  Shotgun=G.Shotgun();Reloading=G.Reload>0;
  Left=G.Barrel[0];Right=G.Barrel[1];
  Fade(HPAlpha,G.Time<HealthUntil||(Pin&&G.Hp<=25)||Check,D);
  if(!Shotgun){AmmoAlpha=0;AmmoUntil=-1;}
  else Fade(AmmoAlpha,Check||G.Time<AmmoUntil,D);
  Fade(ColdAlpha,Cold,D);Fade(VirusAlpha,Infected,D);Fade(FoodAlpha,Starving,D);
  First=false;
 }
};
