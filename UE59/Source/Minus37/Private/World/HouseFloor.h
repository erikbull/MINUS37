#pragma once
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// Continuous UVs in house space, including around the stair opening.
inline void LayBoards(AActor* Owner,USceneComponent* Parent,int Style,bool Loft){
 auto* Finish=LoadObject<UMaterialInterface>(nullptr,Style%2?
  TEXT("/Game/Modular_Rural_Cabin/Materials/Instances/Wood_Planks_Floor"):
  TEXT("/Game/Modular_Rural_Cabin/Materials/Instances/Wood_Floor_01"));
 if(!ensure(Finish))return;
 TArray<FVector> P,N;
 TArray<FVector2D> UV;
 TArray<int32> Index;
 TArray<FProcMeshTangent> T;
 const bool Turn=Style%4>=2;
 auto Face=[&](FVector A,FVector B,FVector C,FVector D){
  const int K=P.Num();
  FVector Normal=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
  for(auto V:{A,B,C,D}){
   P.Add(V);N.Add(Normal);
   UV.Add(FVector2D(Turn?V.Y:V.X,Turn?-V.X:V.Y)/320.+FVector2D(Style*.137,.19));
   T.Emplace(Turn?FVector::RightVector:FVector::ForwardVector,false);
  }
  Index.Append({K,K+1,K+2,K,K+2,K+3});
 };
 auto Panel=[&](double X0,double X1,double Y0,double Y1,double Z){
  for(double Y=Y0;Y<Y1;Y+=20){
   const double End=FMath::Min(Y+20,Y1);
   for(double X=X0;X<X1;){
    const double Edge=FMath::Min(X1,X+(X==X0?155+int(Y+700)%3*65:310));
    const double L=X+.08,R=Edge-.08,F=Y+.09,B=End-.09;
    Face({L,F,Z},{L,B,Z},{R,B,Z},{R,F,Z});
    Face({L,Y,Z-.17},{L,F,Z},{R,F,Z},{R,Y,Z-.17});
    Face({L,B,Z},{L,End,Z-.17},{R,End,Z-.17},{R,B,Z});
    X=Edge;
   }
  }
 };
 Panel(-690,690,-690,690,.15);
 if(Loft){
  Panel(-690,690,-690,115,300.15);Panel(-690,690,285,690,300.15);
  Panel(-690,-300,115,285,300.15);Panel(300,690,115,285,300.15);
 }
 auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
 Mesh->SetupAttachment(Parent);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->CreateMeshSection(0,P,Index,N,UV,TArray<FColor>(),T,false);
 Mesh->SetMaterial(0,Finish);Mesh->RegisterComponent();
}
