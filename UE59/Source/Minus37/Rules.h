#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace Winter {
 struct Jump {
  float Speed=0;
  bool Airborne=false;
  bool Launch(){
   if(Airborne)return false;
   Speed=360;Airborne=true;return true;
  }
  float Step(float Z,float Dt,float Ceiling){
   if(!Airborne)return Z;
   constexpr float Gravity=1100;
   float Next=Z+(Speed-.5f*Gravity*Dt)*Dt;
   Speed-=Gravity*Dt;
   if(Next>=Ceiling){Next=Ceiling;Speed=std::min(Speed,0.f);}
   if(Next<=0&&Speed<=0){Airborne=false;Speed=0;return 0;}
   return Next;
  }
 };
 constexpr bool RifleCache(int Roll){return Roll>=0&&Roll<15;} // One roll per world, 0..999.
 constexpr int StepNoise(bool Low,bool Run){return Low?250:Run?2700:800;}
}
struct FWinterRules {
 bool Rifle=false,ScopedGun=false;
 int Rounds=0,Kit=0,Serum=0;
 float Frostbite=0;
 float Speed(bool Low,bool Run)const{return (Low?220:Run?700:450)*(1-.005f*Frostbite);}
 void MeleeHit(bool Icy){
  Hp-=12;
  if(Icy){
   Heat=std::max(0.f,Heat-18);
   Frostbite=std::min(100.f,Frostbite+35);
  }else Virus=std::min(100.f,Virus+12);
 }
 bool Craft(){
  if(!Kit||!Serum)return false;
  --Kit;--Serum;++Med;return true;
 }
 static constexpr float Hour=60,DaySeconds=24*Hour;
 bool Withdrawal=false,Pistol=false;
 int Magazine=8,Mags=2,SpareBullets=0;
 float Reload=0;
 bool Shotgun()const{return !Pistol&&!ScopedGun;}
 bool Switch(int Weapon){
  if((Weapon==2&&!Rifle)||Bag||Delay>0||Reload>0)return false;
  ScopedGun=Weapon==2;Pistol=Weapon==3;return true;
 }
 int RifleLoaded=0;
 int FillOrder[2]={},FillCount=0;
 float Insert=0;
 int Chamber=0;
 bool StartReload(){
  if(Reload>0||Bag||Hp<=0)return false;
  if(Pistol){
   if((Mags<=0&&SpareBullets<=0)||Magazine>=8)return false;
   Reload=1.25f;
  }else if(ScopedGun){
   if(RifleLoaded||Rounds<=0)return false;
   Reload=1.15f;
  }else{
   FillCount=0;
   for(int I=0;I<2&&FillCount<Ammo;I++)
    if(Barrel[I]!=1)FillOrder[FillCount++]=I;
   if(!FillCount)return false;
   Open=true;
   for(int& B:Barrel)if(B==2)B=0;
   Reload=.7f+.46f*FillCount;
  }
  return true;
 }
 void ReloadStep(float D){
  if(Reload<=0)return;
  Reload=std::max(0.f,Reload-D);
  if(Shotgun()){
   Insert=0;
   for(int I=0;I<FillCount;I++){
    float Phase=Reload-.35f-.46f*(FillCount-1-I);
    int Slot=FillOrder[I];
    if(Phase>0&&Phase<=.38f){Chamber=Slot;Insert=Phase;}
    if(Phase<=.16f&&Barrel[Slot]==0&&Ammo>0){--Ammo;Barrel[Slot]=1;}
   }
   Open=Reload>.28f;
   if(!Reload)for(int I=0;I<2;I++)Cocked[I]=Barrel[I]==1;
  }else if(!Reload){
   if(Pistol){
    if(SpareBullets>0){int N=std::min(8-Magazine,SpareBullets);Magazine+=N;SpareBullets-=N;}
    else{--Mags;Magazine=8;}
   }
   else{--Rounds;RifleLoaded=1;}
  }
 }
 int Lighters=1; int Barrel[2]={1,1},Next=0,Ammo=24,Wood=3,Food=2,Med=1,Cigs=0;
 bool Cocked[2]={true,true},Open=false,Bag=false,Addicted=false;
 float Hp=100,Heat=100,Full=100,Virus=0,Time=0,Urge=0,Last=-1000,Delay=0;
 std::vector<float> History;
 bool Ready(int I)const{return !Reload&&!Open&&Barrel[I]==1&&Cocked[I];}
 int Fire(){
  if(Reload>0||Delay>0||Bag||Open||Hp<=0)return -1;
  if(Pistol){if(!Magazine)return -1;--Magazine;Delay=.21f;return 3;}
  if(ScopedGun){if(!RifleLoaded)return -1;--RifleLoaded;Delay=1.15f;return 2;}
  int I=Ready(Next)?Next:1-Next;if(!Ready(I))return -1;
  Next=1-I;Barrel[I]=2;Cocked[I]=false;Delay=.28f;return I;
 }
 bool Smoke(){
  if(!Lighters||!Cigs||Open||Bag||Reload>0||Time-Last<10)return false;
  --Cigs;Last=Time;Withdrawal=false;Urge=0;History.push_back(Time);
  while(Time-History.front()>180)History.erase(History.begin());
  if(History.size()>=4)Addicted=true;
  return true;
 }
 float Day()const{return .5f+.5f*std::cos(Time*6.2831853f/DaySeconds+1.f);}
 void Step(float D,bool Hot){
  Frostbite=std::max(0.f,Frostbite-D*(Hot?13.f:.3f));
  Time+=D;Delay-=D;float T=Time-Last;
  ReloadStep(D);
  if(T>=21*DaySeconds){Addicted=false;History.clear();}
  Withdrawal=Addicted&&T>=DaySeconds;
  Urge=Addicted&&T>=3*Hour?std::clamp(10.f+90*(T-3*Hour)/(21*Hour),10.f,100.f):0.f;
  Heat=std::clamp(Heat+D*(Hot?9.f:-1.1f+.65f*Day()),0.f,100.f);
  Full=std::max(0.f,Full-D*.32f);if(Virus>0)Virus=std::min(100.f,Virus+D*.65f);
  if(!Full||!Heat||Virus>=100)Hp-=5*D;
 }
};
