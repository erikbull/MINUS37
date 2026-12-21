#include "Player/FrostPawn.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void AFrostPawn::Sound(float Hz, float Seconds, bool Blast)
{
    if (Volume <= 0)
        return;
    auto* W = NewObject<USoundWaveProcedural>(this);
    W->SetSampleRate(24000);
    W->NumChannels = 1;
    TArray<int16> Samples;
    float Filtered = 0;
    for (int I = 0; I < int(Seconds * 24000); I++)
    {
        float T = I / 24000.f;
        Filtered = .74f * Filtered + .26f * FMath::FRandRange(-1.f, 1.f);
        Samples.Add(int16(15000 * (Filtered * (Blast ? 1.3f : .4f) + .35f * FMath::Sin(T * Hz * 6.283f)) *
                          FMath::Exp(-5 * T / Seconds)));
    }
    W->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * 2);
    if (auto* Voice = UGameplayStatics::SpawnSound2D(this, W, Volume))
        Voice->FadeOut(Seconds, 0);
}
