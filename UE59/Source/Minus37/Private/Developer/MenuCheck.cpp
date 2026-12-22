#include "UI/FrostHUD.h"
#if !UE_BUILD_SHIPPING
#include "Player/FrostPawn.h"
#include "UnrealClient.h"

// Development only. Exercise the same transitions while preserving user preferences.
void AFrostHUD::CheckMenu(AFrostPawn& Player)
{
    using Winter::Cue;
    Cue Sound = Cue::None;
    switch (MenuFrame)
    {
    case 46:
    case 94:
    case 111:
    case 135:
    case 161:
    case 205:
        Sound = Title.Move(1);
        break;
    case 60:
    case 117:
    case 218:
    case 272:
        Sound = Title.Accept();
        break;
    case 78:
        Sound = Title.Move(1);
        break;
    case 104:
    case 184:
    case 238:
        Sound = Title.Back();
        break;
    case 255:
        Sound = Title.Move(1);
        break;
    }
    if (Sound != Cue::None)
    {
        UE_LOG(LogTemp, Display, TEXT("M37 title frame=%d page=%d row=%d cue=%d"), MenuFrame, int(Title.Screen),
               Title.Selection, int(Sound));
        TitleCommand(Sound, Player);
    }
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("M37Title_%04d.png"), MenuFrame++), false, false);
}
#endif
