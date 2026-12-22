#include "Frost.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Materials/MaterialInstanceDynamic.h"
void AFrostPawn::LoadRomero(){
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Runtime/Romero.m37")))){
  UE_LOG(LogTemp,Fatal,TEXT("Missing Romero.m37"));return;
 }
 FMemoryReader R(Bytes);
 Barrels->SetRelativeLocation({10.21,0,-3.33});
 for(int I=0;I<2;I++){
  Cases[I]=Node(Barrels,{-10.21,(2*I-1)*1.78,3.33});
  Hammers[I]=Node(Gun,{-3.14,(2*I-1)*1.45,-.2});
 }
 for(int K=0;K<8;K++){
  int32 Tex,V,C;R<<Tex<<V<<C;
  TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
  for(int I=0;I<V;I++){
   float A[8];R.Serialize(A,sizeof(A));
   double Wide=K==5?1.64:K==2?1.52:1.;
   P.Emplace(A[0],A[1]*Wide,A[2]);N.Add(FVector(A[3],A[4]/Wide,A[5]).GetSafeNormal());UV.Emplace(A[6],A[7]);
  }
  Tri.SetNum(C);R.Serialize(Tri.GetData(),C*4);
  for(int I=0;I<(K==3?3:(K==0||K==1)?2:1);I++){
   auto* M=NewObject<UProceduralMeshComponent>(this);
   M->SetupAttachment(K==0?Hammers[I]:K==3?(I==2?Shell:Cases[I]):K==1||K==2?Barrels:Gun);
   if(K==1||K==2)M->SetRelativeLocation({-10.21,K==1?(2*I-1)*1.78:0.,3.33});
   if(K==3&&I==2){M->SetRelativeRotation({-90,0,0});M->SetRelativeLocation({0,0,3.65});} if(K==0)M->SetRelativeLocation({3.14,0,.2});
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);
   M->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
   M->SetMaterial(0,Finish(M,0xffffff,FName(*FString::Printf(TEXT("Romero%d"),Tex)),Tex==0||Tex==2?.4f:.66f));
   M->RegisterComponent();
  }
 }
 R.Serialize(Motion,sizeof(Motion));check(R.AtEnd());
}
