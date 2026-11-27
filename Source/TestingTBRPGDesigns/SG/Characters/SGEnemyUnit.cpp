#include "SG/Characters/SGEnemyUnit.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "SG/Animation/SGClipAnimInstance.h"
#include "SG/Data/SGEnemyDefinition.h"

ASGEnemyUnit::ASGEnemyUnit()
{
	// Battle units are positioned by the battle flow, never by an AI controller.
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void ASGEnemyUnit::InitFromDefinition(const USGEnemyDefinition* InDefinition, int32 InLevel)
{
	Definition = InDefinition;
	UnitLevel = FMath::Max(InLevel, 1);
	if (!Definition)
	{
		return;
	}

	Definition->ApplyToMesh(GetMesh());
	// Definitions describe the mesh relative to the FEET (encounters stand on the floor), but a
	// Character's origin is the capsule CENTRE, so lower the mesh by the capsule half-height.
	GetMesh()->SetRelativeLocation(Definition->MeshOffset.GetLocation()
		- FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));

	if (!Definition->AnimClass)
	{
		// No Anim Blueprint: use the clip player so additive hit reactions can layer over the idle.
		ClipAnim = USGClipAnimInstance::InstallOn(GetMesh());
		if (ClipAnim)
		{
			ClipAnim->PlayBase(Definition->IdleAnimation, /*bLoop*/ true);
		}
	}

	InitializeStats(Definition->BaseStats, Definition->StatGrowthPerLevel, UnitLevel);
}

FText ASGEnemyUnit::GetUnitDisplayName() const
{
	return Definition ? Definition->DisplayName : Super::GetUnitDisplayName();
}

void ASGEnemyUnit::BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds)
{
	if (!Definition || !Definition->AttackAnimation)
	{
		Super::BeginAttackPresentation(Target, OutImpactSeconds, OutTotalSeconds);
		return;
	}
	const float Length = PlayOneShot(Definition->AttackAnimation);
	OutImpactSeconds = FMath::Min(Definition->AttackImpactSeconds, Length);
	OutTotalSeconds = Length;
}

UAnimMontage* ASGEnemyUnit::GetAttackMontage() const
{
	// Montages need the clip player's slot (or an Anim Blueprint with one); every minion has the clip player.
	return Definition ? Definition->AttackMontage.Get() : nullptr;
}

void ASGEnemyUnit::EndAttackPresentation()
{
	Super::EndAttackPresentation();
}

void ASGEnemyUnit::PlayHitReaction()
{
	if (Definition && Definition->HitReactAnimation)
	{
		PlayOneShot(Definition->HitReactAnimation);
	}
}

void ASGEnemyUnit::PlayDeath()
{
	GetWorldTimerManager().ClearTimer(IdleTimer);
	if (Definition && Definition->DeathAnimation)
	{
		// A non-looping base clip holds its last frame: the body stays down.
		if (ClipAnim)
		{
			ClipAnim->PlayBase(Definition->DeathAnimation, /*bLoop*/ false);
		}
		else
		{
			GetMesh()->PlayAnimation(Definition->DeathAnimation, /*bLooping*/ false);
		}
	}
}

float ASGEnemyUnit::PlayOneShot(UAnimationAsset* Animation)
{
	const float Length = USGClipAnimInstance::GetClipLength(Animation);
	if (ClipAnim && USGClipAnimInstance::IsAdditive(Animation))
	{
		// Additive (e.g. Paragon hit reactions): layered over the current clip, which keeps playing.
		ClipAnim->PlayAdditive(Animation);
		return Length;
	}
	if (ClipAnim)
	{
		ClipAnim->PlayBase(Animation, /*bLoop*/ false);
	}
	else
	{
		GetMesh()->PlayAnimation(Animation, /*bLooping*/ false);
	}
	GetWorldTimerManager().SetTimer(IdleTimer, this, &ASGEnemyUnit::ReturnToIdle, Length, false);
	return Length;
}

void ASGEnemyUnit::ReturnToIdle()
{
	if (ClipAnim)
	{
		if (!IsDead() && Definition)
		{
			ClipAnim->PlayBase(Definition->IdleAnimation, /*bLoop*/ true);
		}
		return;
	}
	if (!IsDead() && Definition)
	{
		Definition->ApplyToMesh(GetMesh());
		GetMesh()->SetRelativeLocation(Definition->MeshOffset.GetLocation()
			- FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	}
}
