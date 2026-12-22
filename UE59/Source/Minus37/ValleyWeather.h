#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ValleyWeather.generated.h"

struct FValleySky {
 float Temp=-37, Fog=.25f, Light=.7f, Snow=.5f, Wind=50;
};
UCLASS()
class AValleyWeather:public AGameStateBase {
 GENERATED_BODY()
public:
 AValleyWeather();
 virtual void BeginPlay() override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out)const override;
 UPROPERTY(Replicated)
 float Epoch=0;
 UPROPERTY(Replicated)
 int32 Seed=37;
 FValleySky Sample()const;
};
