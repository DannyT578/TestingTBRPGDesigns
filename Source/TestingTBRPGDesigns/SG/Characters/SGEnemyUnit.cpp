#include "SG/Characters/SGEnemyUnit.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "SG/Animation/SGClipAnimInstance.h"
#include "SG/Data/SGEnemyDefinition.h"
#include "AbilitySystemComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGStatEffects.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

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
	if (ChosenAttack)
	{
		return ChosenAttack;
	}
	return Definition ? Definition->AttackMontage.Get() : nullptr;
}

bool ASGEnemyUnit::IsBoss() const
{
	return Definition && Definition->Phases.Num() > 0;
}

FText ASGEnemyUnit::ChooseAttack()
{
	ChosenAttack = nullptr;
	if (!Definition)
	{
		return FText::GetEmpty();
	}
	// The latest phase that brought its own list wins, else the base list.
	const TArray<FSGEnemyAttack>* List = &Definition->Attacks;
	for (int32 Index = 0; Index <= PhaseIndex && Definition->Phases.IsValidIndex(Index); ++Index)
	{
		if (Definition->Phases[Index].Attacks.Num() > 0)
		{
			List = &Definition->Phases[Index].Attacks;
		}
	}
	float Total = 0.0f;
	for (const FSGEnemyAttack& Attack : *List)
	{
		Total += Attack.Montage ? Attack.Weight : 0.0f;
	}
	float Roll = FMath::FRand() * Total;
	for (const FSGEnemyAttack& Attack : *List)
	{
		if (!Attack.Montage || Attack.Weight <= 0.0f)
		{
			continue;
		}
		Roll -= Attack.Weight;
		if (Roll <= 0.0f)
		{
			ChosenAttack = Attack.Montage;
			return Attack.Name;
		}
	}
	return FText::GetEmpty(); // no list: the definition's single AttackMontage
}

FText ASGEnemyUnit::TryEnterNextPhase()
{
	if (!Definition || IsDead() || !Definition->Phases.IsValidIndex(PhaseIndex + 1))
	{
		return FText::GetEmpty();
	}
	const FSGBossPhase& Phase = Definition->Phases[PhaseIndex + 1];
	const USGAttributeSet* A = GetAttributes();
	if (!A || A->GetHealth() > A->GetMaxHealth() * Phase.HealthBelow)
	{
		return FText::GetEmpty();
	}
	++PhaseIndex;

	for (int32 Index = 0; Index < Phase.Materials.Num(); ++Index)
	{
		if (Phase.Materials[Index])
		{
			GetMesh()->SetMaterial(Index, Phase.Materials[Index]);
		}
	}
	// Stronger for the rest of the fight: infinite buffs (removed with the unit).
	auto ApplyBonus = [this](TSubclassOf<UGameplayEffect> Effect, float Amount)
	{
		if (Amount == 0.0f)
		{
			return;
		}
		FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(Effect, 1.0f, AbilitySystem->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(SGTags::Data_BuffMagnitude, Amount);
			AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
		}
	};
	ApplyBonus(USGBuffAttackEffect::StaticClass(), Phase.AttackBonus);
	ApplyBonus(USGBuffSpeedEffect::StaticClass(), Phase.SpeedBonus);
	if (Phase.TransitionAnimation)
	{
		PlayOneShot(Phase.TransitionAnimation);
	}
	if (Phase.TransitionEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Phase.TransitionEffect,
			GetActorLocation() - FVector(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	}
	UE_LOG(LogSG, Log, TEXT("%s enters phase %d (%.0f%% HP)"), *GetName(), PhaseIndex + 2, Phase.HealthBelow * 100.0f);
	return Phase.Announcement;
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
