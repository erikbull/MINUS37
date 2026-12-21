#include "Core/FrostMode.h"
#include "Player/FrostPawn.h"
#include "UI/FrostHUD.h"

AFrostMode::AFrostMode()
{
    DefaultPawnClass = AFrostPawn::StaticClass();
    HUDClass = AFrostHUD::StaticClass();
}
