#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FrostlineState.h"
#include "FrostlineWidget.generated.h"

class AFrostPawn;
UCLASS()
class UFrostlineWidget final : public UUserWidget {
 GENERATED_BODY()
public:
 void Present(AFrostPawn& Owner);
 virtual void NativeOnInitialized() override;
 virtual int32 NativePaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,
  FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled)const override;
private:
 UPROPERTY(Transient)
 TArray<FSlateBrush> Symbols;
 TWeakObjectPtr<AFrostPawn> Previous;
 FFrostlineState State;
 float Zoom=1;
};
