#include "SG/Combat/SGReactionHandler.h"

#include "Engine/World.h"
#include "SG/Combat/SGImpactFeedback.h"
#include "SG/Combat/SGReactionComponent.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"
#include "SG/Core/SGUserSettings.h"

#define LOCTEXT_NAMESPACE "SGReaction"

USGParryHandler::USGParryHandler()
{
	ReactionType = SGTags::Reaction_Parry;
	ParryFeel.HitstopSeconds = 0.07f;
	ParryFeel.ShakeAmplitude = 1.2f;
	ParryFeel.ShakeSeconds = 0.18f;
	Label = LOCTEXT("Parry", "PARRY!");
	MistimedLabel = LOCTEXT("TooEarly", "Too early");
}

bool USGParryHandler::IsInputAccepted(const USGReactionComponent& Owner) const
{
	const UWorld* World = Owner.GetWorld();
	return !World || World->GetTimeSeconds() >= LockedUntil;
}

void USGParryHandler::OnMistimed(USGReactionComponent& Owner)
{
	// Parry assist (player setting): a mistimed press costs nothing.
	if (MissLockoutSeconds <= 0.0f || USGUserSettings::GetData(Owner.GetOwner()).bParryAssist)
	{
		return;
	}
	if (const UWorld* World = Owner.GetWorld())
	{
		LockedUntil = World->GetTimeSeconds() + MissLockoutSeconds;
	}
	UE_LOG(LogSG, Log, TEXT("Parry mistimed: locked out for %.2fs"), MissLockoutSeconds);

	FSGReactionNotice Notice;
	Notice.Type = ReactionType;
	Notice.Result = ESGReactionResult::Mistimed;
	Notice.Label = MistimedLabel;
	Notice.Color = FLinearColor(0.7f, 0.7f, 0.7f);
	Owner.BroadcastNotice(Notice);
}

void USGParryHandler::ResolveHit(USGReactionComponent& Owner, const FSGReactionWindow& Window, FSGHitOutcome& Outcome)
{
	if (!Window.bReacted)
	{
		return; // the hit lands as authored
	}

	Outcome.bNegated = true;
	Outcome.bDefended = CountsForPerfectDefense();
	Outcome.ReflectDamageFraction = ReflectedShotDamage; // used only if the hit was a projectile

	const float Gained = Owner.GrantSpirit(SpiritPerParry);

	// Feel at the CONTACT moment (the window's close), not at the press: the blow is what gets deflected.
	TArray<AActor*> Frozen;
	Frozen.Add(Owner.GetOwner());
	if (AActor* Attacker = Window.Attacker.Get())
	{
		Frozen.Add(Attacker);
	}
	SGImpactFeedback::Play(&Owner, Frozen, ParryFeel.HitstopSeconds, ParryFeel.ShakeAmplitude, ParryFeel.ShakeSeconds);

	FSGReactionNotice Notice;
	Notice.Type = ReactionType;
	Notice.Result = ESGReactionResult::Success;
	Notice.Label = Label;
	Notice.Color = Color;
	Notice.SpiritGained = Gained;
	Notice.Attacker = Window.Attacker;
	Owner.BroadcastNotice(Notice);
}

#undef LOCTEXT_NAMESPACE
