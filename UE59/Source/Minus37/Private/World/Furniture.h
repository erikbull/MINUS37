#pragma once
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Input is the centre of the footprint at floor level, independent of author pivot.
struct FRoomPlacement {
 AActor* Owner;
 USceneComponent* House;
 FVector Base;
 TArray<FBox>& Blocks;
 void operator()(const TCHAR* Name,FVector Center,double Angle,bool West=true,double Scale=1.,bool Solid=true){
  FString Path=FString(West?TEXT("/Game/OldWest/VOL1/Meshes/SM_"):TEXT("/Game/OldFurniturePack_01/Meshes/SM_"))+Name;
  auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
  if(!ensure(Asset))return;
  auto* M=NewObject<UStaticMeshComponent>(Owner);
  M->SetupAttachment(House);M->SetStaticMesh(Asset);
  FTransform Local(FRotator(0,Angle,0),FVector::ZeroVector,FVector(Scale));
  const FBox Bounds=Asset->GetBoundingBox().TransformBy(Local);
  Center.Z+=.2+Bounds.GetExtent().Z;
  Local.SetTranslation(Center-Bounds.GetCenter());
  M->SetRelativeTransform(Local);M->SetCullDistance(6500);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->RegisterComponent();
  if(Solid)Blocks.Add(FBox(Base+Center-Bounds.GetExtent(),Base+Center+Bounds.GetExtent()));
 };
};
