#include "SG/Battle/SGShatterTransition.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "SG/Core/SGLog.h"

namespace
{
	const FName ProgressParam(TEXT("Progress"));
	const FName ShardCountParam(TEXT("ShardCount"));
	// ~60 updates per second is smooth for a full-screen effect and cheap (one scalar per tick).
	constexpr float AnimStepSeconds = 1.0f / 60.0f;
}

void USGShatterTransition::Cover_Implementation(APlayerController* Player, float Seconds)
{
	if (!EnsureVolume())
	{
		Super::Cover_Implementation(Player, Seconds); // no material: fall back to the plain fade
		return;
	}
	Animate(0.0f, 1.0f, Seconds, /*bRemoveWhenDone*/ false); // hold at fully covered until Reveal
}

void USGShatterTransition::Reveal_Implementation(APlayerController* Player, float Seconds)
{
	if (!Volume || !Material)
	{
		Super::Reveal_Implementation(Player, Seconds);
		return;
	}
	Animate(1.0f, 0.0f, Seconds, /*bRemoveWhenDone*/ true);
}

bool USGShatterTransition::EnsureVolume()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if (Volume && Material)
	{
		return true;
	}

	UMaterialInterface* Base = ShatterMaterial.LoadSynchronous();
	if (!Base)
	{
		UE_LOG(LogSG, Warning, TEXT("%s: ShatterMaterial not set; using the fade instead."), *GetName());
		return false;
	}

	Material = UMaterialInstanceDynamic::Create(Base, this);
	Material->SetScalarParameterValue(ShardCountParam, ShardCount);
	Material->SetScalarParameterValue(ProgressParam, 0.0f);

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient; // never saved into a level
	Volume = World->SpawnActor<APostProcessVolume>(Params);
	Volume->bUnbound = true;              // affects the whole world, wherever the camera is
	Volume->Priority = VolumePriority;
	Volume->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, Material));
	return true;
}

void USGShatterTransition::Animate(float From, float To, float Seconds, bool bInRemoveWhenDone)
{
	AnimFrom = From;
	AnimTo = To;
	AnimSeconds = FMath::Max(Seconds, KINDA_SMALL_NUMBER);
	bRemoveWhenDone = bInRemoveWhenDone;
	AnimStartTime = GetWorld()->GetTimeSeconds();

	Material->SetScalarParameterValue(ProgressParam, From);
	GetWorld()->GetTimerManager().SetTimer(AnimTimer,
		FTimerDelegate::CreateUObject(this, &USGShatterTransition::StepAnimation), AnimStepSeconds, /*bLoop*/ true);
}

void USGShatterTransition::StepAnimation()
{
	UWorld* World = GetWorld();
	if (!World || !Material)
	{
		return;
	}

	const float Alpha = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - AnimStartTime) / AnimSeconds), 0.0f, 1.0f);
	Material->SetScalarParameterValue(ProgressParam, FMath::Lerp(AnimFrom, AnimTo, Alpha));

	if (Alpha >= 1.0f)
	{
		World->GetTimerManager().ClearTimer(AnimTimer);
		if (bRemoveWhenDone)
		{
			// Fully revealed: the volume would only cost a full-screen pass for nothing.
			if (Volume)
			{
				Volume->Destroy();
			}
			Volume = nullptr;
			Material = nullptr;
		}
	}
}
