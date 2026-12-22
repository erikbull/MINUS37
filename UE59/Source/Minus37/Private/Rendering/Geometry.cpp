#include "Frost.h"
#include "TimberLots.h"
#include "ValleyWeather.h"
#include "FrostlineWidget.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Serialization/MemoryReader.h"
#include "Modules/ModuleManager.h"
USceneComponent* AFrostPawn::Node(USceneComponent* Parent,FVector Loc){
 auto* C=NewObject<USceneComponent>(this);if(Parent)C->SetupAttachment(Parent);
 C->SetRelativeLocation(Loc);C->RegisterComponent();return C;
}
static UMaterialInstanceDynamic* Paint(UPrimitiveComponent* C,FColor Color,FVector Size=FVector::ZeroVector,bool Wood=false){
 auto* Base=Size.IsZero()?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/WinterSurface.WinterSurface"));
 bool Grain=Base!=nullptr;
 if(!Base)Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!Base)return nullptr;
 auto* M=UMaterialInstanceDynamic::Create(Base,C);
 if(Grain){
  if(Wood)M->SetTextureParameterValue(TEXT("Grain"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/Winter/Timber.Timber")));
  double Repeat=Wood?180.:310.;
  M->SetScalarParameterValue(TEXT("UScale"),FMath::Max(1.,FMath::Max(Size.X,Size.Y)/Repeat));
  M->SetScalarParameterValue(TEXT("VScale"),FMath::Max(1.,(Size.Z<30?Size.Y:Size.Z)/Repeat));
 }
 M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Color));return M;
}
UStaticMeshComponent* AFrostPawn::Piece(USceneComponent* Parent,FVector Loc,FVector Size,uint32 RGB,int Shape){
 const TCHAR* Paths[]={TEXT("/Engine/BasicShapes/Cube.Cube"),TEXT("/Engine/BasicShapes/Sphere.Sphere"),TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),TEXT("/Engine/BasicShapes/Cone.Cone")};
 auto* C=NewObject<UStaticMeshComponent>(this);
 C->SetupAttachment(Parent);C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Paths[Shape]));
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetRelativeLocation(Loc);C->SetRelativeScale3D(Size/100.);
 bool Wood=RGB==0x733e27||RGB==0x894122||RGB==0x785641||RGB==0x996c49||RGB==0x693b29;
 C->SetMaterial(0,Paint(C,FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255),Wood||Size.GetMax()>220?Size:FVector::ZeroVector,Wood));
 C->RegisterComponent();return C;
}
