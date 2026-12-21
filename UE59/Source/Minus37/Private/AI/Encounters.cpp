#include "Player/FrostPawn.h"
#include "ProceduralMeshComponent.h"

void AFrostPawn::SpawnMob(FVector Pos, bool Icy)
{
    auto& E = Enemies.AddDefaulted_GetRef();
    E.Root = Node(WorldRoot, Pos);
    E.Goal = Pos;
    E.Icy = Icy;
    if (Icy)
        E.Health *= 1.5f;
    E.Root->SetRelativeScale3D(FVector(E.Scale()));
    E.Model = NewObject<UProceduralMeshComponent>(this);
    E.Model->SetupAttachment(E.Root);
    E.Model->RegisterComponent();
    PoseEnemy(E, 0);
}

void AFrostPawn::Noise(float Radius)
{
    const FVector Source = GetActorLocation();
    for (auto& E : Enemies)
        E.Hear(Source, Radius);
}

void AFrostPawn::UpdateEnemies(float D)
{
    const FVector P = GetActorLocation();
    for (auto& E : Enemies)
    {
        const FEnemyAction Action = E.Update(D, Game.Time, P, Friendly, Geometry);
        if (Action.HitPlayer)
        {
            Hit = .5f;
            Game.MeleeHit(E.Icy);
            if (E.Icy)
                Notify(TEXT("Обморожение • Согрейтесь у огня"));
            Sound(115, .35f, true);
        }
        if (Action.Pose != INDEX_NONE)
            PoseEnemy(E, Action.Pose);
    }
}
