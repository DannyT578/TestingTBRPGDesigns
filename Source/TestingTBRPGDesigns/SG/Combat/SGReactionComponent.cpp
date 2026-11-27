#include "SG/Combat/SGReactionComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Abilities/SGSpiritGainEffect.h"
#include "SG/Combat/SGImpactFeedback.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

#define LOCTEXT_NAMESPACE "SGReaction"

USGReactionComponent::USGReactionComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // everything here is event driven

	// The Bible's one reaction type today. CreateDefaultSubobject makes it part of the component's
	// defaults, so BP_SGHero shows it inline and can retune it (or add more handlers next to it).
	Handlers.Add(CreateDefaultSubobject<USGParryHandler>(TEXT("Parry")));

	PerfectDefenseLabel = LOCTEXT("PerfectDefense", "PERFECT DEFENSE!");
	UndefendedHitFeel.HitstopSeconds = 0.04f;
	UndefendedHitFeel.ShakeAmplitude = 0.8f;
	UndefendedHitFeel.ShakeSeconds = 0.2f;
}

USGReactionHandler* USGReactionComponent::FindHandler(const FGameplayTag& ReactionType) const
{
	for (USGReactionHandler* Handler : Handlers)
	{
		if (Handler && Handler->GetReactionType() == ReactionType)
		{
			return Handler;
		}
	}
	return nullptr;
}

FSGReactionWindow* USGReactionComponent::FindWindow(const FGameplayTag& Type, int32 HitId)
{
	return OpenWindows.FindByPredicate([&](const FSGReactionWindow& W) { return W.Type == Type && W.HitId == HitId; });
}

void USGReactionComponent::BeginIncomingAttack(AActor* Attacker)
{
	OpenWindows.Reset();
	CurrentAttacker = Attacker;
	bUnderAttack = true;
	HitsResolved = 0;
	HitsDefended = 0;
	for (USGReactionHandler* Handler : Handlers)
	{
		if (Handler)
		{
			Handler->ResetForAttack();
		}
	}
	OnIncomingAttackStarted.Broadcast(Attacker);
}

void USGReactionComponent::OpenWindow(const FSGHitSpec& Hit, float Duration, AActor* Attacker)
{
	FSGReactionWindow& Window = OpenWindows.AddDefaulted_GetRef();
	Window.Type = Hit.ReactionType;
	Window.HitId = Hit.HitId;
	Window.DamageScale = Hit.DamageScale;
	Window.Duration = Duration;
	Window.OpenedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Window.Attacker = Attacker;
	UE_LOG(LogSG, Log, TEXT("Reaction window OPEN  %s #%d (%.2fs)"), *Window.Type.ToString(), Window.HitId, Duration);
	OnWindowsChanged.Broadcast(true);

	// Debug auto battle: a virtual player who reacts the moment the window opens, most of the time.
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	if (Settings->bDebugAutoBattle && FMath::FRand() < Settings->DebugAutoReactChance)
	{
		HandleReactionInput(Window.Type);
	}
}

bool USGReactionComponent::HandleReactionInput(const FGameplayTag& ReactionType)
{
	USGReactionHandler* Handler = FindHandler(ReactionType);
	if (!Handler || !Handler->IsInputAccepted(*this))
	{
		return false;
	}
	// The earliest still-unanswered window of this type: with overlapping windows, one press answers one hit.
	for (FSGReactionWindow& Window : OpenWindows)
	{
		if (Window.Type == ReactionType && !Window.bReacted)
		{
			if (Handler->TryReact(*this, Window))
			{
				Window.bReacted = true;
				const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
				UE_LOG(LogSG, Log, TEXT("Reaction %s on hit #%d, %.3fs into a %.2fs window"),
					*ReactionType.ToString(), Window.HitId, Now - Window.OpenedAt, Window.Duration);
				return true;
			}
			return false;
		}
	}
	// Pressed with nothing to answer (too early, too late, or between windows).
	Handler->OnMistimed(*this);
	return false;
}

FSGHitOutcome USGReactionComponent::CloseWindow(const FSGHitSpec& Hit)
{
	FSGHitOutcome Outcome;
	FSGReactionWindow Window;
	if (FSGReactionWindow* Found = FindWindow(Hit.ReactionType, Hit.HitId))
	{
		Window = *Found;
		OpenWindows.RemoveAll([&](const FSGReactionWindow& W) { return W.Type == Window.Type && W.HitId == Window.HitId; });
	}
	else
	{
		// The open event was missed (e.g. the montage started past it). The hit still lands.
		Window.Type = Hit.ReactionType;
		Window.HitId = Hit.HitId;
		Window.Attacker = CurrentAttacker;
	}

	if (USGReactionHandler* Handler = FindHandler(Window.Type))
	{
		Handler->ResolveHit(*this, Window, Outcome);
	}
	else
	{
		UE_LOG(LogSG, Warning, TEXT("%s has no reaction handler for %s: hit #%d can't be answered."),
			*GetNameSafe(GetOwner()), *Window.Type.ToString(), Window.HitId);
	}

	++HitsResolved;
	if (Outcome.bDefended)
	{
		++HitsDefended;
	}
	if (!Outcome.bNegated)
	{
		TArray<AActor*> Frozen = { GetOwner() };
		if (AActor* Attacker = Window.Attacker.Get())
		{
			Frozen.Add(Attacker);
		}
		SGImpactFeedback::Play(this, Frozen, UndefendedHitFeel.HitstopSeconds, UndefendedHitFeel.ShakeAmplitude, UndefendedHitFeel.ShakeSeconds);
	}
	UE_LOG(LogSG, Log, TEXT("Reaction window CLOSE %s #%d -> %s"), *Window.Type.ToString(), Window.HitId,
		Outcome.bNegated ? TEXT("negated") : TEXT("hit lands"));
	OnWindowsChanged.Broadcast(OpenWindows.Num() > 0);
	return Outcome;
}

bool USGReactionComponent::EndIncomingAttack()
{
	if (!bUnderAttack)
	{
		return false;
	}
	bUnderAttack = false;
	OpenWindows.Reset();
	OnWindowsChanged.Broadcast(false);

	const bool bPerfect = HitsResolved > 0 && HitsDefended == HitsResolved;
	UE_LOG(LogSG, Log, TEXT("Incoming attack over: %d/%d hits defended%s"), HitsDefended, HitsResolved, bPerfect ? TEXT(" -> PERFECT DEFENSE") : TEXT(""));
	if (bPerfect)
	{
		// A loose tag: the battle flow owns this state (sets it here, consumes it on the next turn).
		if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
		{
			ASC->SetLooseGameplayTagCount(SGTags::State_PerfectDefense, 1);
		}
		FSGReactionNotice Notice;
		Notice.Result = ESGReactionResult::PerfectDefense;
		Notice.Label = PerfectDefenseLabel;
		Notice.Color = PerfectDefenseColor;
		Notice.SpiritGained = GrantSpirit(PerfectDefenseSpiritBonus);
		Notice.Attacker = CurrentAttacker;
		OnReaction.Broadcast(Notice);
	}
	OnIncomingAttackEnded.Broadcast(CurrentAttacker.Get());
	CurrentAttacker.Reset();
	return bPerfect;
}

float USGReactionComponent::GrantSpirit(float Amount)
{
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!ASC || Amount <= 0.0f)
	{
		return 0.0f;
	}
	// Through a GameplayEffect, not a direct write: Spirit changes stay visible to GAS (attribute
	// delegates fire, PostGameplayEffectExecute clamps to MaxSpirit, showdebug lists it).
	const float Before = ASC->GetNumericAttribute(USGAttributeSet::GetSpiritAttribute());
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(USGSpiritGainEffect::StaticClass(), 1.0f, ASC->MakeEffectContext());
	if (Spec.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_SpiritGain, Amount);
		ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
	return ASC->GetNumericAttribute(USGAttributeSet::GetSpiritAttribute()) - Before;
}

#undef LOCTEXT_NAMESPACE
