#include "ValleyWeather.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
AValleyWeather::AValleyWeather(){bReplicates=true;}
void AValleyWeather::BeginPlay(){
 Super::BeginPlay();
 if(HasAuthority()){
  Epoch=GetServerWorldTimeSeconds();
  Seed=FMath::RandRange(1,1000000);
 }
}
void AValleyWeather::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AValleyWeather,Epoch);
 DOREPLIFETIME(AValleyWeather,Seed);
}
FValleySky AValleyWeather::Sample()const{
 // Clear, overcast, light snow, heavy snow, blizzard, freezing fog, night.
 static constexpr FValleySky Sky[]={{-23,.065f,1,0,9},{-15,.17f,.68f,0,42},{-37,.22f,.79f,.46f,39},{-39,.33f,.54f,.85f,132},{-45,.62f,.35f,1,430},{-33,.72f,.55f,.08f,12},{-41,.26f,.08f,.29f,36}};
 const double T=FMath::Max(0.,double(GetServerWorldTimeSeconds())-Epoch);
 int Override=-1;
 if(FParse::Value(FCommandLine::Get(),TEXT("M37Weather="),Override)&&Override>=0&&Override<7)return Sky[Override];
 const int Step=FMath::FloorToInt(T/150.);
 auto Index=[&](int I){return I==0?2:(Seed+I*3)%7;};
 float K=FMath::SmoothStep(110.f,150.f,float(T-Step*150.));
 auto A=Sky[Index(Step)],B=Sky[Index(Step+1)];
 return {FMath::Lerp(A.Temp,B.Temp,K),FMath::Lerp(A.Fog,B.Fog,K),FMath::Lerp(A.Light,B.Light,K),FMath::Lerp(A.Snow,B.Snow,K),FMath::Lerp(A.Wind,B.Wind,K)};
}
