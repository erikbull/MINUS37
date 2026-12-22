#include "UI/FrostHUD.h"
#include "UI/MenuPresentation.h"
#include "Audio/MenuAudioSession.h"
#include "Engine/GameInstance.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int TitleRate = 44100;
FString MenuFile(const TCHAR* Name)
{
    return FPaths::ProjectContentDir() / TEXT("Runtime/Menu") / Name;
}
USoundWaveProcedural* MenuWave(UObject* Outer, int Channels)
{
    auto* Wave = NewObject<USoundWaveProcedural>(Outer);
    Wave->SetSampleRate(TitleRate);
    Wave->NumChannels = Channels;
    return Wave;
}
} // namespace
void AFrostHUD::InitTitleAudio()
{
    auto* Instance = UGameplayStatics::GetGameInstance(this);
    auto* Session = Instance ? Instance->GetSubsystem<UMinus37MenuAudioSession>() : nullptr;
    if (Session && Session->HasStarted())
        return;
    if (!FFileHelper::LoadFileToArray(ThemeSamples, *MenuFile(TEXT("Minus37OST.pcm"))) ||
        ThemeSamples.Num() < TitleRate * 4 || ThemeSamples.Num() % 4)
    {
        UE_LOG(LogTemp, Warning, TEXT("M37 title: missing or invalid soundtrack"));
        return;
    }

    ThemePosition = 0;
    Theme = MenuWave(this, 2);
    PumpTitleAudio();
    MusicPlayer = UGameplayStatics::SpawnSound2D(this, Theme, 1.f);
    if (MusicPlayer)
    {
        MusicPlayer->SetVolumeMultiplier(Options[0] * Options[1]);
        if (Session)
            Session->MarkStarted();
    }
    UE_LOG(LogTemp, Display, TEXT("M37 title: music bytes=%d voice=%d"), ThemeSamples.Num(), MusicPlayer != nullptr);
}
void AFrostHUD::PumpTitleAudio()
{
    if (!Theme)
        return;

    constexpr int32 Second = TitleRate * 4;

    for (int Chunk = 0;
         Chunk < 3 &&
         ThemePosition < ThemeSamples.Num() &&
         Theme->GetAvailableAudioByteCount() < Second * 2;
         ++Chunk)
    {
        const int32 Amount = Winter::MenuPcmAmount(ThemePosition, ThemeSamples.Num(), Second);
        if (Amount <= 0)
            break;

        Theme->QueueAudio(
            ThemeSamples.GetData() + ThemePosition, Amount
        );

        ThemePosition += Amount;
    }
}
void AFrostHUD::PlayTitleCue(Winter::Cue Sound)
{
    using Winter::Cue;
    if (Sound == Cue::None || Options[0] <= 0)
        return;
    const TCHAR* File = Sound == Cue::Focus  ? TEXT("Focus.pcm")
                        : Sound == Cue::Back ? TEXT("Back.pcm")
                        : Sound == Cue::Open ? TEXT("Open.pcm")
                                             : TEXT("Start.pcm");
    TArray<uint8> Samples;
    if (!FFileHelper::LoadFileToArray(Samples, *MenuFile(File)) || Samples.IsEmpty())
        return;
    auto* Wave = MenuWave(this, 1);
    Wave->QueueAudio(Samples.GetData(), Samples.Num());
    if (auto* Click = UGameplayStatics::SpawnSound2D(this, Wave, Options[0]))
        Click->FadeOut(float(Samples.Num()) / (TitleRate * 2), 0);
}
void AFrostHUD::StopTitleAudio()
{
    if (IsValid(MusicPlayer))
        MusicPlayer->Stop();
    MusicPlayer = nullptr;
    Theme = nullptr;
    ThemeSamples.Empty();
}
void AFrostHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    StopTitleAudio();
    Super::EndPlay(Reason);
}
