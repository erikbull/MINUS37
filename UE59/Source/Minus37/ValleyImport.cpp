#include "Frost.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "Landscape.h"
#include "LandscapeSubsystem.h"
#include "LandscapeInfo.h"
#endif
bool AFrostMode::BuildValley(UWorld* World,UMaterialInterface* Material,float Range,float Base){
#if WITH_EDITOR
 if(!World||!World->GetWorldPartition()||World->IsGameWorld()||!Material)return false;
 TArray<uint8> Raw;
 if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Runtime/Powers.r16")))||Raw.Num()!=4033*4033*2)return false;
 TMap<FGuid,TArray<uint16>> Heights;
 Heights.Add(FGuid()).Append(reinterpret_cast<const uint16*>(Raw.GetData()),4033*4033);
 TMap<FGuid,TArray<FLandscapeImportLayerInfo>> Layers;
 Layers.Add(FGuid());
 auto* Land=World->SpawnActor<ALandscape>();
 Land->SetActorLocation(FVector(-200000,-200000,Base));
 Land->SetActorScale3D(FVector(400000./4032,400000./4032,Range*128./65535));
 Land->LandscapeMaterial=Material;
 Land->Import(FGuid::NewGuid(),0,0,4032,4032,2,63,Heights,nullptr,Layers,ELandscapeImportAlphamapType::Additive,{});
 Land->PostEditChange();
 World->GetSubsystem<ULandscapeSubsystem>()->ChangeGridSize(Land->GetLandscapeInfo(),4);
 return true;
#else
 return false;
#endif
}
