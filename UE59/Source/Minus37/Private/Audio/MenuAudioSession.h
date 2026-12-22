#pragma once
#include "Subsystems/GameInstanceSubsystem.h"
#include "MenuAudioSession.generated.h"

UCLASS()
class UMinus37MenuAudioSession : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    bool HasStarted() const { return bStarted; }
    void MarkStarted() { bStarted = true; }

private:
    bool bStarted = false;
};
