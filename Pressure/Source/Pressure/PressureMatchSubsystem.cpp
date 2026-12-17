// PRESSURE - match phase state and the Reactor transformation.

#include "PressureMatchSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

const FName UPressureMatchSubsystem::Phase1Tag(TEXT("Phase1Only"));
const FName UPressureMatchSubsystem::Phase2Tag(TEXT("Phase2Only"));

UPressureMatchSubsystem* UPressureMatchSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UPressureMatchSubsystem>() : nullptr;
}

void UPressureMatchSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	PhaseStartTime = InWorld.GetTimeSeconds();
	GatherTaggedActors();
	ApplyPhaseInstant();
}

TStatId UPressureMatchSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPressureMatchSubsystem, STATGROUP_Tickables);
}

float UPressureMatchSubsystem::GetPhaseElapsed() const
{
	const UWorld* World = GetWorld();
	return World ? static_cast<float>(World->GetTimeSeconds() - PhaseStartTime) : 0.f;
}

void UPressureMatchSubsystem::GatherTaggedActors()
{
	Phase1Actors.Reset();
	Phase2Actors.Reset();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Phase1Tag))
		{
			Phase1Actors.Add(*It);
		}
		else if (It->ActorHasTag(Phase2Tag))
		{
			Phase2Actors.Add(*It);
		}
	}
}

static void SetActorPresent(AActor* Actor, bool bPresent)
{
	if (Actor)
	{
		Actor->SetActorHiddenInGame(!bPresent);
		Actor->SetActorEnableCollision(bPresent);
	}
}

void UPressureMatchSubsystem::ApplyPhaseInstant()
{
	for (const TWeakObjectPtr<AActor>& A : Phase1Actors) { SetActorPresent(A.Get(), Phase == 1); }
	for (const TWeakObjectPtr<AActor>& A : Phase2Actors) { SetActorPresent(A.Get(), Phase == 2); }
}

void UPressureMatchSubsystem::SetPhase(int32 NewPhase)
{
	// The match is one free-for-all arena now (Plan.md): there is no second phase and no reactor
	// transformation, so the phase stays at 1 whatever is asked for.
	(void)NewPhase;
	Phase = 1;
	PhaseStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	GatherTaggedActors();
	ApplyPhaseInstant();
}

void UPressureMatchSubsystem::Tick(float DeltaTime)
{
	TransformRemaining = FMath::Max(0.f, TransformRemaining - DeltaTime);
	const float Elapsed = TransformDuration - TransformRemaining;

	for (const FRetractingActor& R : Retracting)
	{
		if (AActor* A = R.Actor.Get())
		{
			// Shudder for a moment, then drop away with growing speed.
			const float T = FMath::Max(0.f, Elapsed - R.Delay);
			const float Shake = T < 0.4f ? FMath::Sin(T * 90.f) * 6.f : 0.f;
			const float Drop = T > 0.4f ? FMath::Square(T - 0.4f) * 700.f : 0.f;
			A->SetActorLocation(R.StartLocation + FVector(0.f, 0.f, Shake - Drop));
		}
	}

	if (TransformRemaining <= 0.f)
	{
		for (const FRetractingActor& R : Retracting)
		{
			if (AActor* A = R.Actor.Get())
			{
				A->SetActorHiddenInGame(true);
				A->SetActorLocation(R.StartLocation); // parked back in place, hidden, ready for a reset
			}
		}
		Retracting.Reset();
		for (const TWeakObjectPtr<AActor>& A : Phase2Actors) { SetActorPresent(A.Get(), true); }
	}
}
