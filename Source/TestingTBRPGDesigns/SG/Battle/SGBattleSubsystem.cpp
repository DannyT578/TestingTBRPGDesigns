#include "SG/Battle/SGBattleSubsystem.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraModifier.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "GameplayEffectExtension.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Battle/SGBattleArena.h"
#include "SG/Battle/SGBattleTransition.h"
#include "SG/Beasts/SGBeastActor.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Combat/SGReactionComponent.h"
#include "SG/Combat/SGImpactFeedback.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "SG/Data/SGEnemyDefinition.h"
#include "SG/Progression/SGSkillDefinition.h"
#include "SG/Combat/SGAimRing.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Characters/SGEnemyUnit.h"
#include "SG/Characters/SGHeroCharacter.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"
#include "SG/Core/SGPlayerController.h"
#include "SG/Data/SGBattleFormation.h"
#include "SG/Encounters/SGEncounter.h"
#include "SG/UI/SGBattleHUD.h"
#include "SG/Core/SGUserSettings.h"
#include "SG/Progression/SGAccessoryDefinition.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

#define LOCTEXT_NAMESPACE "SGBattle"

namespace
{
	// The hero's action menu. Only Attack exists in M2; the rest arrive in M6 (Beast Skills, Spirit
	// Specials) or stay stubbed for the slice (Item, per the Bible). Index 0 must stay Attack.
	const FText ActionLabels[] =
	{
		LOCTEXT("Attack", "Attack"),
		LOCTEXT("BeastSkill", "Beast Skill"),
		LOCTEXT("SpiritSpecial", "Spirit Special"),
		LOCTEXT("Gear", "Gear"),
		LOCTEXT("Item", "Item"),
		LOCTEXT("Wait", "Wait"),
	};
	constexpr int32 NumActions = UE_ARRAY_COUNT(ActionLabels);
	constexpr int32 AttackActionIndex = 0;
	constexpr int32 BeastSkillActionIndex = 1;
	constexpr int32 SpiritSpecialActionIndex = 2;
	constexpr int32 GearActionIndex = 3; // Change an accessory (costs 1-2 turns).
	constexpr int32 WaitActionIndex = 5; // Pass the turn without acting.


	const FText GameOverLabels[] = { LOCTEXT("Retry", "Retry battle"), LOCTEXT("Quit", "Quit") };
	constexpr int32 NumGameOverOptions = UE_ARRAY_COUNT(GameOverLabels);

	// Stick/keys report -1..1; anything past this counts as a deliberate menu step.
	constexpr float NavigateThreshold = 0.5f;

	FSGMenuEntry MakeEntry(const FText& Label, bool bEnabled)
	{
		FSGMenuEntry Entry;
		Entry.Label = Label;
		Entry.bEnabled = bEnabled;
		return Entry;
	}

	int32 Wrap(int32 Value, int32 Count)
	{
		return Count > 0 ? (Value % Count + Count) % Count : 0;
	}
}

bool USGBattleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId USGBattleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USGBattleSubsystem, STATGROUP_Tickables);
}

void USGBattleSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (TurnState == ESGTurnState::Aiming)
	{
		TickAim(DeltaTime);
	}
}

TArray<ASGEnemyUnit*> USGBattleSubsystem::GetEnemyUnits() const
{
	TArray<ASGEnemyUnit*> Out;
	for (ASGEnemyUnit* Unit : SpawnedEnemies)
	{
		if (Unit)
		{
			Out.Add(Unit);
		}
	}
	return Out;
}

TArray<ASGEnemyUnit*> USGBattleSubsystem::GetLivingEnemies() const
{
	TArray<ASGEnemyUnit*> Out;
	for (ASGEnemyUnit* Unit : SpawnedEnemies)
	{
		if (Unit && !Unit->IsDead())
		{
			Out.Add(Unit);
		}
	}
	return Out;
}

ASGHeroCharacter* USGBattleSubsystem::GetHero() const
{
	return ActivePlayer.IsValid() ? Cast<ASGHeroCharacter>(ActivePlayer->GetPawn()) : nullptr;
}

// =============================================================================================
// World flow: exploration -> cover -> stage -> fight -> cover -> exploration
// =============================================================================================

bool USGBattleSubsystem::StartBattle(ASGEncounter* Encounter, APlayerController* Player)
{
	if (IsInBattle())
	{
		return false; // touching a second enemy mid-battle (or mid-transition) must not start another one
	}
	if (!Encounter || Encounter->IsDefeated())
	{
		return false;
	}
	if (!Encounter->GetFormation())
	{
		UE_LOG(LogSG, Warning, TEXT("Encounter %s has no Formation assigned; battle not started."), *Encounter->GetName());
		return false;
	}
	ASGPlayerController* SGPlayer = Cast<ASGPlayerController>(Player);
	if (!SGPlayer || !Cast<ASGHeroCharacter>(SGPlayer->GetPawn()))
	{
		UE_LOG(LogSG, Warning, TEXT("StartBattle needs an ASGPlayerController possessing an ASGHeroCharacter (got %s)."), *GetNameSafe(Player));
		return false;
	}

	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();

	ActiveEncounter = Encounter;
	ActivePlayer = SGPlayer;
	ReturnTransform = SGPlayer->GetPawn()->GetActorTransform();
	ReturnControlRotation = SGPlayer->GetControlRotation();

	// Freeze the player immediately: the touch is the commitment, input stops during the transition.
	SGPlayer->SetPlayMode(ESGPlayMode::Battle);

	// Created once and kept: a transition may still be animating its reveal after the battle has
	// officially ended, so it must outlive any single battle.
	if (!Transition)
	{
		UClass* TransitionClass = Settings->TransitionClass.LoadSynchronous();
		Transition = NewObject<USGBattleTransition>(this, TransitionClass ? TransitionClass : USGBattleTransition::StaticClass());
	}
	Transition->Cover(SGPlayer, Settings->CoverSeconds);

	Phase = ESGBattlePhase::CoveringIn;
	UE_LOG(LogSG, Log, TEXT("Battle requested via %s -> %s"), *Encounter->GetName(), *Encounter->GetFormation()->Describe());
	GetWorld()->GetTimerManager().SetTimer(FlowTimer, this, &USGBattleSubsystem::BeginStageLoad, Settings->CoverSeconds, false);
	return true;
}

TSoftObjectPtr<UWorld> USGBattleSubsystem::ResolveStage() const
{
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	const USGBattleFormation* Formation = ActiveEncounter.IsValid() ? ActiveEncounter->GetFormation() : nullptr;
	if (Formation && !Formation->Stage.IsNull())
	{
		return Formation->Stage;
	}
	return (Formation && Formation->bHasBoss && !Settings->DefaultBossStage.IsNull()) ? Settings->DefaultBossStage : Settings->DefaultStage;
}

void USGBattleSubsystem::BeginStageLoad()
{
	const TSoftObjectPtr<UWorld> Stage = ResolveStage();
	if (Stage.IsNull())
	{
		Abort(TEXT("no stage level (set DefaultStage in Project Settings or Stage on the formation)"));
		return;
	}

	Phase = ESGBattlePhase::LoadingStage;
	bool bSuccess = false;
	// A level INSTANCE: the same stage map can be loaded again for every battle, each time under a
	// unique name, and is placed at StageLocation instead of its authored origin.
	StageStreaming = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		GetWorld(), Stage, GetDefault<USGBattleSettings>()->StageLocation, FRotator::ZeroRotator, bSuccess);
	if (!bSuccess || !StageStreaming)
	{
		Abort(*FString::Printf(TEXT("stage %s failed to load"), *Stage.ToString()));
		return;
	}

	UE_LOG(LogSG, Log, TEXT("Streaming stage %s"), *Stage.ToString());
	StageStreaming->OnLevelShown.AddDynamic(this, &USGBattleSubsystem::HandleStageShown);
}

void USGBattleSubsystem::HandleStageShown()
{
	if (Phase != ESGBattlePhase::LoadingStage)
	{
		return;
	}
	ASGBattleArena* Arena = FindArenaInStage();
	if (!Arena)
	{
		Abort(TEXT("the stage has no ASGBattleArena"));
		return;
	}

	ActiveArena = Arena;
	StageUnits(Arena);
	BeginFight();
}

void USGBattleSubsystem::BeginFight()
{
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	ASGEncounter* Encounter = ActiveEncounter.Get();

	Phase = ESGBattlePhase::Fighting;
	Transition->Reveal(ActivePlayer.Get(), Settings->RevealSeconds);

	BindCombatants();
	CreateHUD();
	Round = 0;
	HeroBonusActions = 0;
	bInBonusAction = false;
	ShowMessage(FText::Format(LOCTEXT("BattleStart", "{0}!"), Encounter && Encounter->GetFormation()
		? Encounter->GetFormation()->DisplayName : LOCTEXT("Battle", "Battle")));

	UE_LOG(LogSG, Log, TEXT("Battle START -> %s"), Encounter && Encounter->GetFormation() ? *Encounter->GetFormation()->Describe() : TEXT(""));
	OnBattleStarted.Broadcast(Encounter);

	// Once the stage is visible the beast erupts; the first turn starts when it has risen.
	GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::SummonBeast, Settings->RevealSeconds, false);
}

void USGBattleSubsystem::SummonBeast()
{
	ASGHeroCharacter* Hero = GetHero();
	ASGBeastActor* Beast = Hero ? Hero->GetBeast() : nullptr;
	float SummonSeconds = 0.0f;
	if (Beast)
	{
		// Anchored here, not at spawn: the hero has just been placed on its battle spot.
		Beast->AnchorToHero();
		SummonSeconds = Beast->Summon();
		ShowMessage(FText::Format(LOCTEXT("BeastRises", "The {0} rises from your shadow!"), Beast->GetBeastName()));
		UE_LOG(LogSG, Log, TEXT("Beast %s summoned (%.2fs)"), *Beast->GetName(), SummonSeconds);
	}
	if (SummonSeconds > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::StartRound, SummonSeconds, false);
	}
	else
	{
		StartRound();
	}
}

void USGBattleSubsystem::HideBeast()
{
	const ASGHeroCharacter* Hero = GetHero();
	if (ASGBeastActor* Beast = Hero ? Hero->GetBeast() : nullptr)
	{
		Beast->HideImmediately();
	}
}

void USGBattleSubsystem::FinishBattle()
{
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	Phase = ESGBattlePhase::CoveringOut;
	Transition->Cover(ActivePlayer.Get(), Settings->CoverSeconds);
	GetWorld()->GetTimerManager().SetTimer(FlowTimer, this, &USGBattleSubsystem::ReturnToExploration, Settings->CoverSeconds, false);
}

void USGBattleSubsystem::ReturnToExploration()
{
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	ASGPlayerController* Player = ActivePlayer.Get();
	ASGEncounter* Encounter = ActiveEncounter.Get();

	DestroyHUD();
	ClearTimedBuffs();
	UnbindCombatants();
	DestroyEnemies();
	HideBeast();
	ClearBattleEffects(); // nothing spawned in the fight follows the hero back
	Combatants.Reset();
	TurnQueue.Reset();
	TurnState = ESGTurnState::None;

	if (Player)
	{
		if (Player->PlayerCameraManager && ActiveCameraModifier.IsValid())
		{
			Player->PlayerCameraManager->RemoveCameraModifier(ActiveCameraModifier.Get());
		}
		if (ASGHeroCharacter* Hero = GetHero())
		{
			Hero->SetActorTransform(ReturnTransform, false, nullptr, ETeleportType::TeleportPhysics);
			Player->SetControlRotation(ReturnControlRotation);
			Player->SetViewTarget(Hero); // instant: the screen is covered
			if (Settings->bRestoreHeroAfterVictory)
			{
				Hero->ResetToStartingStats();
			}
			// A Perfect Defense earned on the last enemy turn doesn't carry into the next battle.
			Hero->GetAbilitySystemComponent()->SetLooseGameplayTagCount(SGTags::State_PerfectDefense, 0);
		}
	}

	if (StageStreaming)
	{
		StageStreaming->SetIsRequestingUnloadAndRemoval(true);
		StageStreaming = nullptr;
	}

	if (Encounter)
	{
		Encounter->MarkDefeated(); // only victories come back here; defeat goes to the Game Over menu
	}

	if (Player)
	{
		Transition->Reveal(Player, Settings->RevealSeconds);
		Player->SetPlayMode(ESGPlayMode::Exploration);
		if (Encounter && Encounter->IsFinalEncounter())
		{
			// The slice is over: a moment back in the (now quiet) dungeon, then the end screen.
			const TWeakObjectPtr<ASGPlayerController> WeakPlayer = Player;
			FTimerHandle EndTimer;
			GetWorld()->GetTimerManager().SetTimer(EndTimer, FTimerDelegate::CreateWeakLambda(this, [WeakPlayer]()
			{
				if (WeakPlayer.IsValid())
				{
					WeakPlayer->ShowEndScreen();
				}
			}), Settings->RevealSeconds + 1.5f, false);
		}
	}

	UE_LOG(LogSG, Log, TEXT("Battle END: victory. Back in exploration."));
	Phase = ESGBattlePhase::Idle;
	ActiveCameraModifier.Reset();
	ActiveArena.Reset();
	CurrentActor.Reset();
	ActivePlayer.Reset();
	ActiveEncounter.Reset();
	OnBattleEnded.Broadcast(Encounter);
}

void USGBattleSubsystem::RetryBattle()
{
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	TurnState = ESGTurnState::None;
	Phase = ESGBattlePhase::CoveringOut;
	RefreshHUD();
	Transition->Cover(ActivePlayer.Get(), Settings->CoverSeconds);
	GetWorld()->GetTimerManager().SetTimer(FlowTimer, this, &USGBattleSubsystem::RestageForRetry, Settings->CoverSeconds, false);
}

void USGBattleSubsystem::RestageForRetry()
{
	ClearTimedBuffs();
	UnbindCombatants();
	DestroyEnemies();
	HideBeast(); // it sank when the hero fell; BeginFight summons it again
	ClearBattleEffects();
	Combatants.Reset();
	TurnQueue.Reset();
	if (ASGHeroCharacter* Hero = GetHero())
	{
		Hero->ResetToStartingStats();
	}
	if (ASGBattleArena* Arena = ActiveArena.Get())
	{
		StageUnits(Arena);
	}
	UE_LOG(LogSG, Log, TEXT("Battle RETRY"));
	BeginFight();
}

void USGBattleSubsystem::Abort(const TCHAR* Reason)
{
	UE_LOG(LogSG, Error, TEXT("Battle aborted: %s"), Reason);
	DestroyHUD();
	ClearTimedBuffs();
	UnbindCombatants();
	DestroyEnemies();
	HideBeast();
	ClearBattleEffects();
	Combatants.Reset();
	if (StageStreaming)
	{
		StageStreaming->SetIsRequestingUnloadAndRemoval(true);
		StageStreaming = nullptr;
	}
	if (ASGPlayerController* Player = ActivePlayer.Get())
	{
		if (Transition)
		{
			Transition->Reveal(Player, GetDefault<USGBattleSettings>()->RevealSeconds);
		}
		Player->SetPlayMode(ESGPlayMode::Exploration);
	}
	if (ASGEncounter* Encounter = ActiveEncounter.Get())
	{
		// Not defeated: the player can try again once the setup problem is fixed.
		Encounter->SetActorHiddenInGame(false);
		Encounter->SetActorEnableCollision(true);
	}
	Phase = ESGBattlePhase::Idle;
	TurnState = ESGTurnState::None;
	ActivePlayer.Reset();
	ActiveEncounter.Reset();
}

// =============================================================================================
// Turn flow
// =============================================================================================

void USGBattleSubsystem::StartRound()
{
	if (Phase != ESGBattlePhase::Fighting || CheckBattleOver())
	{
		return;
	}

	++Round;
	TArray<ASGCombatUnit*> Living;
	for (ASGCombatUnit* Unit : Combatants)
	{
		if (Unit && !Unit->IsDead())
		{
			Living.Add(Unit);
		}
	}
	// Recomputed every round so Speed buffs/debuffs (M6) take effect. StableSort keeps the hero
	// ahead of enemies with equal Speed, and enemies in formation order among themselves.
	Living.StableSort([](const ASGCombatUnit& A, const ASGCombatUnit& B)
	{
		return A.GetAttributes()->GetSpeed() > B.GetAttributes()->GetSpeed();
	});

	TurnQueue.Reset();
	for (ASGCombatUnit* Unit : Living)
	{
		TurnQueue.Add(Unit);
	}
	UE_LOG(LogSG, Log, TEXT("Round %d: %d units"), Round, TurnQueue.Num());
	NextTurn();
}

void USGBattleSubsystem::NextTurn()
{
	if (Phase != ESGBattlePhase::Fighting || CheckBattleOver())
	{
		return;
	}

	// Skip anyone who died earlier this round.
	ASGCombatUnit* Next = nullptr;
	while (TurnQueue.Num() > 0 && !Next)
	{
		ASGCombatUnit* Candidate = TurnQueue[0].Get();
		TurnQueue.RemoveAt(0);
		if (Candidate && !Candidate->IsDead())
		{
			Next = Candidate;
		}
	}
	if (!Next)
	{
		StartRound();
		return;
	}

	CurrentActor = Next;
	OnTurnStarted.Broadcast(Next);

	// Perfect Defense (M5): the state set by the reaction component is consumed here, at the start of
	// the hero's next turn, and becomes one extra action (EndTurn gives the turn straight back).
	FText TurnPrefix;
	if (Next == GetHero())
	{
		UAbilitySystemComponent* ASC = Next->GetAbilitySystemComponent();
		if (!bInBonusAction && ASC->HasMatchingGameplayTag(SGTags::State_PerfectDefense))
		{
			ASC->SetLooseGameplayTagCount(SGTags::State_PerfectDefense, 0);
			HeroBonusActions = 1;
			TurnPrefix = LOCTEXT("PerfectDefenseTurn", "Perfect Defense - two actions!  ");
			UE_LOG(LogSG, Log, TEXT("Perfect Defense consumed: hero gets %d extra action(s)"), HeroBonusActions);
		}
		else if (bInBonusAction)
		{
			TurnPrefix = LOCTEXT("BonusAction", "Bonus action!  ");
		}
	}

	if (Next == GetHero() && SwapAccessory)
	{
		// Still changing gear: this turn goes to the swap.
		TurnState = ESGTurnState::Acting;
		ProgressGearSwap();
	}
	else if (Next == GetHero() && (GetDefault<USGBattleSettings>()->bDebugAutoBattle || USGUserSettings::GetData(this).bAutoBattle))
	{
		// Debug: play the hero's turn like an enemy turn (pause, then attack the first living enemy).
		TurnState = ESGTurnState::EnemyThinking;
		ShowMessage(FText::Format(LOCTEXT("AutoTurn", "{0}Your turn (auto battle)"), TurnPrefix));
		GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::PlayAutoTurn,
			ThinkSeconds(), false);
	}
	else if (Next == GetHero())
	{
		TurnState = ESGTurnState::AwaitingCommand;
		MenuIndex = AttackActionIndex;
		ShowMessage(FText::Format(LOCTEXT("YourTurn", "{0}Your turn"), TurnPrefix));
	}
	else
	{
		TurnState = ESGTurnState::EnemyThinking;
		ShowMessage(FText::Format(LOCTEXT("EnemyTurn", "{0}'s turn"), Next->GetUnitDisplayName()));
		GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::EnemyAct,
			ThinkSeconds(), false);
	}
}

void USGBattleSubsystem::EnemyAct()
{
	ASGCombatUnit* Enemy = CurrentActor.Get();
	ASGHeroCharacter* Hero = GetHero();
	if (!Enemy || !Hero || Enemy->IsDead())
	{
		EndTurn();
		return;
	}
	// Enemy "AI" for the slice: there is only one player unit, so always attack it.
	// M7 replaces this with a weighted choice from the enemy definition.
	// M7: each enemy picks one of its attacks (each with its own parry rhythm).
	ASGEnemyUnit* EnemyUnit = Cast<ASGEnemyUnit>(Enemy);
	const FText AttackName = EnemyUnit ? EnemyUnit->ChooseAttack() : FText::GetEmpty();
	if (Enemy->GetAttackMontage())
	{
		ShowMessage(AttackName.IsEmpty()
			? FText::Format(LOCTEXT("EnemyAttacks", "{0} attacks!     Parry: F / RB"), Enemy->GetUnitDisplayName())
			: FText::Format(LOCTEXT("EnemyAttacksNamed", "{0} - {1}!     Parry: F / RB"), Enemy->GetUnitDisplayName(), AttackName));
	}
	ExecuteAttack(Enemy, Hero);
}

void USGBattleSubsystem::ExecuteAttack(ASGCombatUnit* Attacker, ASGCombatUnit* Target, float AimMultiplier, FGameplayTag AimGrade)
{
	TurnState = ESGTurnState::Acting;
	RefreshHUD();

	FGameplayEventData Payload;
	Payload.EventTag = SGTags::Event_Action_Attack;
	Payload.Instigator = Attacker;
	Payload.Target = Target;
	// The aim result rides on the event (see USGAttackAbility): magnitude = multiplier, tag = grade.
	Payload.EventMagnitude = AimMultiplier;
	if (AimGrade.IsValid())
	{
		Payload.InstigatorTags.AddTag(AimGrade);
	}
	const int32 Activated = Attacker->GetAbilitySystemComponent()->HandleGameplayEvent(SGTags::Event_Action_Attack, &Payload);
	if (Activated == 0)
	{
		UE_LOG(LogSG, Warning, TEXT("%s has no ability for Event.Action.Attack; turn skipped."), *Attacker->GetName());
		EndTurn();
	}
}

// =============================================================================================
// Aim ring (M4): target confirmed -> ring -> attack event carrying the grade
// =============================================================================================

void USGBattleSubsystem::BeginHeroAttack(ASGCombatUnit* Target, bool bInAutoAim)
{
	ASGCombatUnit* Hero = CurrentActor.Get();
	if (!Hero || !Target)
	{
		return;
	}
	// A damage skill may bring its own ring (a Spirit Special's ring sequence); otherwise the hero's.
	const USGAimRingConfig* Config = PendingSkill && PendingSkill->AimRing ? PendingSkill->AimRing.Get() : Hero->GetAimRingConfig();
	if (!Config)
	{
		if (PendingSkill)
		{
			ExecuteSkill(GetSkillTargets(Target));
		}
		else
		{
			ExecuteAttack(Hero, Target); // no ring set up: a plain hit
		}
		return;
	}

	if (!AimRing)
	{
		AimRing = NewObject<USGAimRing>(this);
	}
	AimRing->Start(Config);
	AimTarget = Target;
	bAutoAim = bInAutoAim;
	AutoAimHeld = 0.0f;
	AimGradesShown = 0;
	bAimResolved = false;
	PendingGradeLabel = FText::GetEmpty();
	TurnState = ESGTurnState::Aiming;
	ShowMessage(LOCTEXT("AimPrompt", "Hold Confirm  -  release when the rings meet"));
	UE_LOG(LogSG, Log, TEXT("Aim ring up on %s (%d ring(s))"), *Target->GetName(), AimRing->GetNumSteps());
	PushAimView(false);
}

void USGBattleSubsystem::TickAim(float DeltaTime)
{
	if (!AimRing || bAimResolved)
	{
		return;
	}
	// Aim ring speed (player setting): the ring's whole clock runs slower, windows included.
	DeltaTime *= USGUserSettings::AimSpeedScale(this);

	if (bAutoAim)
	{
		// Debug: a virtual player who presses at once and releases near the aligned moment.
		if (AimRing->GetPhase() == USGAimRing::EPhase::WaitingForPress && AimRing->Press())
		{
			const FSGAimRingStep& Step = AimRing->GetConfig()->Rings[AimRing->GetStepIndex()];
			const float Jitter = GetDefault<USGBattleSettings>()->DebugAutoAimJitterSeconds;
			AutoAimHeld = 0.0f;
			AutoAimReleaseAt = Step.CloseSeconds + FMath::FRandRange(-Jitter, Jitter);
		}
		else if (AimRing->GetPhase() == USGAimRing::EPhase::Closing)
		{
			AutoAimHeld += DeltaTime;
			if (AutoAimHeld >= AutoAimReleaseAt)
			{
				AimRing->Release();
			}
		}
	}

	AimRing->Tick(DeltaTime);

	// One pop-up per graded ring (Release() or a timeout inside Tick() may have graded one).
	const int32 Graded = AimRing->GetStepIndex();
	const bool bNewGrade = Graded > AimGradesShown;
	AimGradesShown = Graded;
	PushAimView(bNewGrade);

	if (AimRing->IsFinished())
	{
		ResolveAim();
	}
}

void USGBattleSubsystem::ResolveAim()
{
	bAimResolved = true;
	const USGAimRingConfig* Config = AimRing->GetConfig();
	const ESGAimGrade Grade = AimRing->GetFinalGrade();
	const float Multiplier = AimRing->GetFinalMultiplier();
	PendingGradeLabel = Config ? Config->GetTuning(Grade).Label : FText::GetEmpty();
	UE_LOG(LogSG, Log, TEXT("Aim result: %s x%.2f"), *UEnum::GetValueAsString(Grade), Multiplier);

	const FGameplayTag GradeTag = Grade == ESGAimGrade::Perfect ? SGTags::AimGrade_Perfect
		: (Grade == ESGAimGrade::Good ? SGTags::AimGrade_Good : SGTags::AimGrade_Miss);

	// Let the grade register on screen, then attack. Still "Aiming" meanwhile, so menu input stays blocked.
	const float Hold = Config ? Config->ResultHoldSeconds : 0.0f;
	GetWorld()->GetTimerManager().SetTimer(TurnTimer, FTimerDelegate::CreateWeakLambda(this, [this, Multiplier, GradeTag]()
	{
		if (HUD)
		{
			HUD->SetAimRing(FSGAimRingView()); // hide the ring; the pop-up keeps fading on its own
		}
		if (CurrentActor.IsValid() && AimTarget.IsValid() && PendingSkill)
		{
			ExecuteSkill(GetSkillTargets(AimTarget.Get()), Multiplier, GradeTag);
		}
		else if (CurrentActor.IsValid() && AimTarget.IsValid())
		{
			ExecuteAttack(CurrentActor.Get(), AimTarget.Get(), Multiplier, GradeTag);
		}
		else
		{
			EndTurn();
		}
	}), FMath::Max(Hold, KINDA_SMALL_NUMBER), false);
}

void USGBattleSubsystem::PushAimView(bool bNewGrade)
{
	if (!HUD || !AimRing)
	{
		return;
	}
	const USGAimRingConfig* Config = AimRing->GetConfig();
	FSGAimRingView View;
	View.bVisible = Config != nullptr && !AimRing->IsFinished();
	View.InnerRadius = Config ? Config->InnerRadius : View.InnerRadius;
	View.OuterScale = AimRing->GetOuterScale();
	AimRing->GetBands(View.PerfectBand, View.GoodBand);
	View.bClosing = AimRing->GetPhase() == USGAimRing::EPhase::Closing;
	View.Step = FMath::Min(AimRing->GetStepIndex(), AimRing->GetNumSteps() - 1);
	View.NumSteps = AimRing->GetNumSteps();
	if (bNewGrade && Config && AimRing->HasLastGrade())
	{
		const FSGAimGradeTuning& Tuning = Config->GetTuning(AimRing->GetLastGrade());
		View.bNewGrade = true;
		View.GradeLabel = Tuning.Label;
		View.GradeColor = Tuning.Color;
	}
	HUD->SetAimRing(View);
}

void USGBattleSubsystem::HandleAbilityEnded(UGameplayAbility* Ability)
{
	if (TurnState != ESGTurnState::Acting || !Ability || Ability->GetAvatarActorFromActorInfo() != CurrentActor.Get())
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::EndTurn,
		GapSeconds(), false);
}

void USGBattleSubsystem::EndTurn()
{
	// Owed a bonus action (Perfect Defense): the same hero goes again before anyone else.
	ASGCombatUnit* Ended = CurrentActor.Get();
	TickTimedBuffs(Ended);
	PendingSkill = nullptr;
	bInBonusAction = false;
	if (Ended && Ended == GetHero() && !Ended->IsDead() && HeroBonusActions > 0)
	{
		--HeroBonusActions;
		bInBonusAction = true;
		TurnQueue.Insert(Ended, 0);
	}
	CurrentActor.Reset();
	AimTarget.Reset();
	PendingGradeLabel = FText::GetEmpty();
	TurnState = ESGTurnState::None;
	NextTurn();
}

bool USGBattleSubsystem::CheckBattleOver()
{
	if (TurnState == ESGTurnState::Victory || TurnState == ESGTurnState::GameOver)
	{
		return true;
	}

	const ASGHeroCharacter* Hero = GetHero();
	if (!Hero || Hero->IsDead())
	{
		TurnState = ESGTurnState::GameOver;
		MenuIndex = 0;
		ShowMessage(LOCTEXT("Defeated", "DEFEATED"));
		UE_LOG(LogSG, Log, TEXT("Battle LOST (round %d)"), Round);
		return true;
	}

	if (GetLivingEnemies().Num() == 0)
	{
		TurnState = ESGTurnState::Victory;
		ShowMessage(LOCTEXT("Victory", "VICTORY"));
		UE_LOG(LogSG, Log, TEXT("Battle WON (round %d)"), Round);
		// The beast sinks back into the shadow before the screen covers (at least VictoryHoldSeconds).
		float DismissSeconds = 0.0f;
		if (ASGBeastActor* Beast = Hero->GetBeast())
		{
			DismissSeconds = Beast->Dismiss();
		}
		const float LevelUpHold = AwardVictoryXP();
		GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::FinishBattle,
			FMath::Max(GetDefault<USGBattleSettings>()->VictoryHoldSeconds + LevelUpHold, DismissSeconds), false);
		return true;
	}
	return false;
}

void USGBattleSubsystem::HandleHealthChanged(const FOnAttributeChangeData& Change)
{
	// Only react to GameplayEffects (damage, healing). Initialization writes base values directly and
	// has no effect data, so it doesn't spam "takes 0 damage" at battle start.
	if (!Change.GEModData)
	{
		return;
	}
	ASGCombatUnit* Victim = Cast<ASGCombatUnit>(Change.GEModData->Target.GetAvatarActor());
	if (!Victim)
	{
		return;
	}

	const float Delta = Change.NewValue - Change.OldValue;
	const bool bCritical = Change.GEModData->EffectSpec.GetSetByCallerMagnitude(SGTags::Data_Critical, false, 0.0f) > 0.0f;
	const ASGCombatUnit* Attacker = CurrentActor.Get();

	if (Delta > 0.0f)
	{
		// Healing (a Support skill).
		const FText Healed = FText::Format(LOCTEXT("Healed", "{0} recovers {1} HP"), Victim->GetUnitDisplayName(),
			FText::AsNumber(FMath::RoundToInt(Delta)));
		UE_LOG(LogSG, Log, TEXT("%s (HP %.0f -> %.0f)"), *Healed.ToString(), Change.OldValue, Change.NewValue);
		ShowMessage(Healed);
		return;
	}
	const bool bReflected = Change.GEModData->EffectSpec.GetSetByCallerMagnitude(SGTags::Data_FlatDamage, false, -1.0f) >= 0.0f;
	FText Message = bReflected
		// The attacker hurt itself: a parried shot came back (M5 deflect).
		? FText::Format(LOCTEXT("Reflected", "{0}'s shot is sent back - {0} takes {1}"), Victim->GetUnitDisplayName(),
			FText::AsNumber(FMath::RoundToInt(-Delta)))
		: FText::Format(LOCTEXT("Hit", "{0} hits {1} for {2}{3}"),
			Attacker ? Attacker->GetUnitDisplayName() : FText::GetEmpty(), Victim->GetUnitDisplayName(),
			FText::AsNumber(FMath::RoundToInt(-Delta)), bCritical ? LOCTEXT("Crit", "  CRITICAL!") : FText::GetEmpty());
	if (!PendingGradeLabel.IsEmpty())
	{
		Message = FText::Format(LOCTEXT("GradedHit", "{0}   {1}"), PendingGradeLabel, Message);
	}
	UE_LOG(LogSG, Log, TEXT("%s (HP %.0f -> %.0f)"), *Message.ToString(), Change.OldValue, Change.NewValue);

	// Boss phase change (M7): announced after the hit's own message has been read.
	if (ASGEnemyUnit* Enemy = Cast<ASGEnemyUnit>(Victim); Enemy && Change.NewValue > 0.0f)
	{
		const FText Announcement = Enemy->TryEnterNextPhase();
		if (!Announcement.IsEmpty())
		{
			FTimerHandle PhaseTimer;
			const TWeakObjectPtr<ASGEnemyUnit> WeakEnemy = Enemy;
			GetWorld()->GetTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateWeakLambda(this, [this, Announcement, WeakEnemy]()
			{
				ShowMessage(Announcement);
				if (HUD && WeakEnemy.IsValid())
				{
					HUD->ShowPopup(LOCTEXT("PhaseTwo", "IT AWAKENS"), FLinearColor(1.0f, 0.2f, 0.1f), WeakEnemy.Get());
				}
			}), 0.9f, false);
			TArray<AActor*> Shaken;
			SGImpactFeedback::Play(this, Shaken, 0.0f, 2.5f, 0.6f);
		}
	}

	if (Change.NewValue <= 0.0f && !Victim->IsDead())
	{
		Victim->MarkDead();
		Message = FText::Format(LOCTEXT("Down", "{0} - {1} is down!"), Message, Victim->GetUnitDisplayName());
		UE_LOG(LogSG, Log, TEXT("%s is down"), *Victim->GetName());
	}
	ShowMessage(Message);
}

// =============================================================================================
// Player input
// =============================================================================================

void USGBattleSubsystem::HandleConfirm()
{
	switch (TurnState)
	{
	case ESGTurnState::AwaitingCommand:
		if (MenuIndex == AttackActionIndex)
		{
			PendingSkill = nullptr;
			TurnState = ESGTurnState::SelectingTarget;
			TargetIndex = 0;
			ShowMessage(LOCTEXT("PickTarget", "Choose a target"));
		}
		else if ((MenuIndex == BeastSkillActionIndex || MenuIndex == SpiritSpecialActionIndex) && IsActionAvailable(MenuIndex))
		{
			OpenSkillMenu(MenuIndex == SpiritSpecialActionIndex);
		}
		else if (MenuIndex == GearActionIndex && IsActionAvailable(MenuIndex))
		{
			OpenGearMenu();
		}
		else if (MenuIndex == WaitActionIndex && CurrentActor.IsValid())
		{
			// No ability runs, so end the turn on a timer. Acting blocks menu input meanwhile.
			TurnState = ESGTurnState::Acting;
			ShowMessage(FText::Format(LOCTEXT("Waits", "{0} waits"), CurrentActor->GetUnitDisplayName()));
			UE_LOG(LogSG, Log, TEXT("%s waits (turn passed)"), *CurrentActor->GetName());
			GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::EndTurn,
				ThinkSeconds(), false);
		}
		else
		{
			ShowMessage(FText::Format(LOCTEXT("Locked", "{0} isn't available yet"), ActionLabels[MenuIndex]));
		}
		break;

	case ESGTurnState::SelectingSkill:
		ConfirmSkill();
		break;

	case ESGTurnState::SelectingGear:
		ConfirmGear();
		break;

	case ESGTurnState::SelectingTarget:
	{
		const TArray<ASGEnemyUnit*> Targets = GetLivingEnemies();
		if (Targets.IsValidIndex(TargetIndex) && CurrentActor.IsValid())
		{
			BeginHeroAttack(Targets[TargetIndex], /*bAutoAim*/ false);
		}
		break;
	}

	case ESGTurnState::Aiming:
		// The press that starts the outer ring closing (one press per ring of a sequence).
		if (AimRing && !bAutoAim)
		{
			AimRing->Press();
		}
		break;

	case ESGTurnState::GameOver:
		if (MenuIndex == 0)
		{
			RetryBattle();
		}
		else
		{
			UKismetSystemLibrary::QuitGame(GetWorld(), ActivePlayer.Get(), EQuitPreference::Quit, false);
		}
		break;

	default:
		break;
	}
}

void USGBattleSubsystem::HandleConfirmReleased()
{
	if (TurnState == ESGTurnState::Aiming && AimRing && !bAutoAim)
	{
		AimRing->Release(); // the next Tick notices the grade and pops up its label
	}
}

void USGBattleSubsystem::HandleCancel()
{
	// Changed your mind before pressing: back to choosing a target. Once a ring is closing
	// (or one ring of a sequence has been graded) the attack is committed.
	if (TurnState == ESGTurnState::Aiming && AimRing && !bAutoAim && !bAimResolved
		&& AimRing->GetStepIndex() == 0 && AimRing->GetPhase() == USGAimRing::EPhase::WaitingForPress)
	{
		if (HUD)
		{
			HUD->SetAimRing(FSGAimRingView());
		}
		// An all-enemy skill had no target choice: back to the skill list instead.
		if (PendingSkill && PendingSkill->Targeting != ESGSkillTargeting::SingleEnemy)
		{
			OpenSkillMenu(bSkillMenuIsSpecials);
			return;
		}
		TurnState = ESGTurnState::SelectingTarget;
		ShowMessage(LOCTEXT("PickTargetAgain", "Choose a target"));
		return;
	}
	if (TurnState == ESGTurnState::SelectingTarget && PendingSkill)
	{
		OpenSkillMenu(bSkillMenuIsSpecials);
		return;
	}
	if (TurnState == ESGTurnState::SelectingTarget || TurnState == ESGTurnState::SelectingSkill
		|| TurnState == ESGTurnState::SelectingGear)
	{
		PendingSkill = nullptr;
		TurnState = ESGTurnState::AwaitingCommand;
		ShowMessage(LOCTEXT("YourTurnAgain", "Your turn"));
	}
}

void USGBattleSubsystem::HandleNavigate(const FVector2D& Direction)
{
	const int32 VerticalStep = Direction.Y > NavigateThreshold ? -1 : (Direction.Y < -NavigateThreshold ? 1 : 0); // up = previous entry
	const int32 HorizontalStep = Direction.X > NavigateThreshold ? 1 : (Direction.X < -NavigateThreshold ? -1 : 0);

	switch (TurnState)
	{
	case ESGTurnState::AwaitingCommand:
		MenuIndex = Wrap(MenuIndex + VerticalStep, NumActions);
		break;
	case ESGTurnState::SelectingTarget:
		TargetIndex = Wrap(TargetIndex + (HorizontalStep != 0 ? HorizontalStep : VerticalStep), GetLivingEnemies().Num());
		break;
	case ESGTurnState::SelectingSkill:
		SkillMenuIndex = Wrap(SkillMenuIndex + VerticalStep, SkillMenu.Num());
		if (SkillMenu.IsValidIndex(SkillMenuIndex))
		{
			ShowMessage(SkillMenu[SkillMenuIndex]->Description); // the highlighted skill explains itself
		}
		break;
	case ESGTurnState::SelectingGear:
		GearMenuIndex = Wrap(GearMenuIndex + VerticalStep, GearMenu.Num());
		if (GearMenu.IsValidIndex(GearMenuIndex))
		{
			ShowMessage(DescribeGear(GearMenu[GearMenuIndex]));
		}
		break;
	case ESGTurnState::GameOver:
		MenuIndex = Wrap(MenuIndex + VerticalStep, NumGameOverOptions);
		break;
	default:
		return;
	}
	RefreshHUD();
}

// =============================================================================================
// Skills (M6): Beast Skills and Spirit Specials
// =============================================================================================

bool USGBattleSubsystem::IsActionAvailable(int32 Index) const
{
	const ASGHeroCharacter* Hero = GetHero();
	switch (Index)
	{
	case AttackActionIndex:
	case WaitActionIndex:
		return true;
	case BeastSkillActionIndex:
		return Hero && Hero->GetLearnedSkills(false, true).Num() > 0;
	case SpiritSpecialActionIndex:
		return Hero && Hero->GetLearnedSkills(true, true).Num() > 0;
	case GearActionIndex:
		return Hero && Hero->GetOwnedAccessories().ContainsByPredicate([Hero](const USGAccessoryDefinition* A) { return !Hero->IsEquipped(A); });
	default:
		return false; // Item: stubbed for the slice (Bible)
	}
}

void USGBattleSubsystem::OpenSkillMenu(bool bSpiritSpecials)
{
	const ASGHeroCharacter* Hero = GetHero();
	if (!Hero)
	{
		return;
	}
	SkillMenu = Hero->GetLearnedSkills(bSpiritSpecials, /*bActiveOnly*/ true);
	bSkillMenuIsSpecials = bSpiritSpecials;
	SkillMenuIndex = FMath::Clamp(SkillMenuIndex, 0, FMath::Max(SkillMenu.Num() - 1, 0));
	PendingSkill = nullptr;
	TurnState = ESGTurnState::SelectingSkill;
	ShowMessage(SkillMenu.IsValidIndex(SkillMenuIndex) ? SkillMenu[SkillMenuIndex]->Description : FText::GetEmpty());
}

void USGBattleSubsystem::ConfirmSkill()
{
	ASGHeroCharacter* Hero = GetHero();
	if (!Hero || !SkillMenu.IsValidIndex(SkillMenuIndex))
	{
		return;
	}
	const USGSkillDefinition* Skill = SkillMenu[SkillMenuIndex];
	if (Hero->GetAttributes()->GetSpirit() + KINDA_SMALL_NUMBER < Skill->SpiritCost)
	{
		ShowMessage(FText::Format(LOCTEXT("NoSpirit", "Not enough Spirit for {0} - parry to fill the meter"), Skill->DisplayName));
		return;
	}
	PendingSkill = Skill;
	const TArray<ASGEnemyUnit*> Living = GetLivingEnemies();
	switch (Skill->Targeting)
	{
	case ESGSkillTargeting::SingleEnemy:
		TurnState = ESGTurnState::SelectingTarget;
		TargetIndex = 0;
		ShowMessage(FText::Format(LOCTEXT("PickSkillTarget", "{0}: choose a target"), Skill->DisplayName));
		break;
	case ESGSkillTargeting::AllEnemies:
		if (Living.Num() > 0)
		{
			// One ring for everyone, drawn on the middle enemy (the beast leaps there too).
			BeginHeroAttack(Living[Living.Num() / 2], /*bAutoAim*/ false);
		}
		break;
	case ESGSkillTargeting::Self:
		ExecuteSkill({ Hero });
		break;
	}
}

TArray<ASGCombatUnit*> USGBattleSubsystem::GetSkillTargets(ASGCombatUnit* Picked) const
{
	TArray<ASGCombatUnit*> Out;
	if (PendingSkill && PendingSkill->Targeting == ESGSkillTargeting::AllEnemies)
	{
		for (ASGEnemyUnit* Enemy : GetLivingEnemies())
		{
			Out.Add(Enemy);
		}
	}
	else if (Picked)
	{
		Out.Add(Picked);
	}
	return Out;
}

void USGBattleSubsystem::ExecuteSkill(const TArray<ASGCombatUnit*>& Targets, float AimMultiplier, FGameplayTag AimGrade)
{
	ASGHeroCharacter* Hero = GetHero();
	const USGSkillDefinition* Skill = PendingSkill;
	UAbilitySystemComponent* ASC = Hero ? Hero->GetAbilitySystemComponent() : nullptr;
	const FGameplayAbilitySpecHandle Spec = Hero && Skill ? Hero->GetSkillSpec(Skill) : FGameplayAbilitySpecHandle();
	TurnState = ESGTurnState::Acting;
	if (!ASC || !Spec.IsValid() || Targets.Num() == 0)
	{
		EndTurn();
		return;
	}

	TArray<AActor*> TargetActors;
	for (ASGCombatUnit* Target : Targets)
	{
		TargetActors.Add(Target);
	}
	FGameplayEventData Payload;
	Payload.EventTag = SGTags::Event_Action_Skill;
	Payload.Instigator = Hero;
	Payload.Target = TargetActors[0];
	Payload.TargetData = UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActorArray(TargetActors, /*OneTargetPerHandle*/ false);
	Payload.EventMagnitude = AimMultiplier;
	if (AimGrade.IsValid())
	{
		Payload.InstigatorTags.AddTag(AimGrade);
	}

	ShowMessage(FText::Format(LOCTEXT("UsesSkill", "{0}{1} - {2}!"), PendingGradeLabel.IsEmpty() ? FText::GetEmpty()
		: FText::Format(LOCTEXT("GradePrefix", "{0}   "), PendingGradeLabel), Hero->GetBeast() ? Hero->GetBeast()->GetBeastName() : Hero->GetUnitDisplayName(),
		Skill->DisplayName));
	// Runs THIS skill's spec only (an event trigger tag would fire every granted skill).
	const bool bStarted = ASC->TriggerAbilityFromGameplayEvent(Spec, ASC->AbilityActorInfo.Get(), SGTags::Event_Action_Skill, &Payload, *ASC);
	if (!bStarted)
	{
		UE_LOG(LogSG, Warning, TEXT("Skill %s did not start (cost or block)."), *Skill->GetName());
		ShowMessage(FText::Format(LOCTEXT("SkillFailed", "{0} can't be used now"), Skill->DisplayName));
		GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::EndTurn, GapSeconds(), false);
	}
}

void USGBattleSubsystem::RegisterTimedBuff(ASGCombatUnit* Owner, FActiveGameplayEffectHandle Effect, int32 Turns, const FText& Label,
	UNiagaraComponent* Aura)
{
	if (!Owner || !Effect.IsValid())
	{
		StopEffect(Aura);
		return;
	}
	Turns = FMath::Clamp(Turns, 1, FMath::Max(GetDefault<USGBattleSettings>()->MaxBuffTurns, 1));
	FSGTimedBuff& Buff = TimedBuffs.AddDefaulted_GetRef();
	Buff.Owner = Owner;
	Buff.Effect = Effect;
	Buff.Aura = Aura;
	// +1: the turn the buff is cast on ends right after it, and that one shouldn't count.
	Buff.TurnsLeft = Turns + 1;
	Buff.Label = Label;
	UE_LOG(LogSG, Log, TEXT("Buff %s on %s for %d turn(s)"), *Label.ToString(), *Owner->GetName(), Turns);
}

void USGBattleSubsystem::TickTimedBuffs(ASGCombatUnit* TurnOwner)
{
	for (int32 Index = TimedBuffs.Num() - 1; Index >= 0; --Index)
	{
		FSGTimedBuff& Buff = TimedBuffs[Index];
		if (Buff.Owner.Get() != TurnOwner)
		{
			continue;
		}
		if (--Buff.TurnsLeft <= 0)
		{
			if (UAbilitySystemComponent* ASC = TurnOwner ? TurnOwner->GetAbilitySystemComponent() : nullptr)
			{
				ASC->RemoveActiveGameplayEffect(Buff.Effect);
			}
			UE_LOG(LogSG, Log, TEXT("Buff %s on %s wore off"), *Buff.Label.ToString(), *GetNameSafe(TurnOwner));
			StopEffect(Buff.Aura.Get());
			TimedBuffs.RemoveAt(Index);
		}
	}
}

void USGBattleSubsystem::ClearTimedBuffs()
{
	for (const FSGTimedBuff& Buff : TimedBuffs)
	{
		if (ASGCombatUnit* Owner = Buff.Owner.Get())
		{
			Owner->GetAbilitySystemComponent()->RemoveActiveGameplayEffect(Buff.Effect);
		}
		StopEffect(Buff.Aura.Get());
	}
	TimedBuffs.Reset();
}

// =============================================================================================
// Battle VFX: every effect ends (post-slice fix: looping pack systems outlived the battle)
// =============================================================================================

UNiagaraComponent* USGBattleSubsystem::SpawnEffect(const UObject* WorldContext, UNiagaraSystem* System, const FVector& Location,
	const FRotator& Rotation, USceneComponent* AttachTo, float MaxSeconds)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!System || !World)
	{
		return nullptr;
	}
	UNiagaraComponent* Effect = AttachTo
		? UNiagaraFunctionLibrary::SpawnSystemAttached(System, AttachTo, NAME_None, Location, Rotation,
			EAttachLocation::KeepWorldPosition, /*bAutoDestroy*/ true)
		: UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System, Location, Rotation, FVector(1.0), /*bAutoDestroy*/ true);
	USGBattleSubsystem* Battle = World->GetSubsystem<USGBattleSubsystem>();
	if (!Effect || !Battle)
	{
		return Effect;
	}
	Battle->BattleEffects.RemoveAll([](const TObjectPtr<UNiagaraComponent>& Existing) { return !IsValid(Existing); });
	Battle->BattleEffects.Add(Effect);
	const float Limit = MaxSeconds < 0.0f ? GetDefault<USGBattleSettings>()->MaxEffectSeconds : MaxSeconds;
	if (Limit > 0.0f)
	{
		const TWeakObjectPtr<UNiagaraComponent> WeakEffect = Effect;
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Battle, [Battle, WeakEffect]()
		{
			Battle->StopEffect(WeakEffect.Get());
		}), Limit, false);
	}
	return Effect;
}

void USGBattleSubsystem::StopEffect(UNiagaraComponent* Effect)
{
	if (!IsValid(Effect))
	{
		return;
	}
	// Deactivate: no new particles, the live ones finish. Destroy shortly after in case the system
	// keeps something alive (an infinite-lifetime emitter would otherwise never finish).
	Effect->Deactivate();
	const TWeakObjectPtr<UNiagaraComponent> WeakEffect = Effect;
	FTimerHandle Handle;
	GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [WeakEffect]()
	{
		if (WeakEffect.IsValid())
		{
			WeakEffect->DestroyComponent();
		}
	}), 1.0f, false);
}

void USGBattleSubsystem::ClearBattleEffects()
{
	int32 Removed = 0;
	for (UNiagaraComponent* Effect : BattleEffects)
	{
		if (IsValid(Effect))
		{
			Effect->DestroyComponent();
			++Removed;
		}
	}
	BattleEffects.Reset();
	SwapAccessory = nullptr; // a gear change still in progress is called off
	SwapTurnsLeft = 0;
	UE_LOG(LogSG, Log, TEXT("Battle effects cleared (%d still alive)"), Removed);
}

float USGBattleSubsystem::ThinkSeconds() const
{
	return GetDefault<USGBattleSettings>()->EnemyThinkSeconds * USGUserSettings::PaceScale(this);
}

float USGBattleSubsystem::GapSeconds() const
{
	return GetDefault<USGBattleSettings>()->TurnGapSeconds * USGUserSettings::PaceScale(this);
}

// =============================================================================================
// Gear: change an accessory mid-battle (post-slice). Costs the hero's turns: the beast's gear is quicker.
// =============================================================================================

FText USGBattleSubsystem::DescribeGear(const USGAccessoryDefinition* Accessory) const
{
	const ASGHeroCharacter* Hero = GetHero();
	if (!Accessory || !Hero)
	{
		return FText::GetEmpty();
	}
	const USGAccessoryDefinition* Current = Hero->GetEquipped(Accessory->Slot);
	const int32 Turns = Accessory->GetBattleSwapTurns();
	return FText::Format(LOCTEXT("GearDescribe", "{0} ({1}): {2}   replaces {3}   -   takes {4} {4}|plural(one=turn,other=turns)"),
		USGAccessoryDefinition::GetSlotLabel(Accessory->Slot),
		Accessory->IsBeastSlot() ? LOCTEXT("GearBeast", "Rougarou") : LOCTEXT("GearHero", "Hero"),
		Accessory->DescribeBonus(),
		Current ? Current->DisplayName : LOCTEXT("GearNothing", "nothing"),
		Turns);
}

void USGBattleSubsystem::OpenGearMenu()
{
	GearMenu.Reset();
	if (const ASGHeroCharacter* Hero = GetHero())
	{
		for (const USGAccessoryDefinition* Accessory : Hero->GetOwnedAccessories())
		{
			if (Accessory && !Hero->IsEquipped(Accessory))
			{
				GearMenu.Add(Accessory);
			}
		}
	}
	GearMenuIndex = FMath::Clamp(GearMenuIndex, 0, FMath::Max(GearMenu.Num() - 1, 0));
	TurnState = ESGTurnState::SelectingGear;
	ShowMessage(GearMenu.IsValidIndex(GearMenuIndex) ? DescribeGear(GearMenu[GearMenuIndex]) : FText::GetEmpty());
}

void USGBattleSubsystem::ConfirmGear()
{
	if (!GetHero() || !GearMenu.IsValidIndex(GearMenuIndex))
	{
		return;
	}
	SwapAccessory = GearMenu[GearMenuIndex];
	SwapTurnsLeft = SwapAccessory->GetBattleSwapTurns();
	UE_LOG(LogSG, Log, TEXT("Gear change: %s (%d turn(s))"), *SwapAccessory->GetName(), SwapTurnsLeft);
	TurnState = ESGTurnState::Acting;
	ProgressGearSwap();
}

void USGBattleSubsystem::ProgressGearSwap()
{
	ASGHeroCharacter* Hero = GetHero();
	if (!Hero || !SwapAccessory)
	{
		SwapAccessory = nullptr;
		EndTurn();
		return;
	}
	--SwapTurnsLeft;
	const FText Who = SwapAccessory->IsBeastSlot() && Hero->GetBeast() ? Hero->GetBeast()->GetBeastName() : Hero->GetUnitDisplayName();
	if (SwapTurnsLeft <= 0)
	{
		Hero->Equip(SwapAccessory);
		ShowMessage(FText::Format(LOCTEXT("GearOn", "{0} puts on {1}   {2}"), Who, SwapAccessory->DisplayName, SwapAccessory->DescribeBonus()));
		if (HUD)
		{
			HUD->ShowPopup(LOCTEXT("GearOnPopup", "GEAR ON"), FLinearColor(0.62f, 0.85f, 0.72f), Hero);
		}
		UE_LOG(LogSG, Log, TEXT("Gear change done: %s"), *SwapAccessory->GetName());
		SwapAccessory = nullptr;
	}
	else
	{
		ShowMessage(FText::Format(LOCTEXT("GearChanging", "{0} is changing into {1}...   {2} more {2}|plural(one=turn,other=turns)"),
			Who, SwapAccessory->DisplayName, SwapTurnsLeft));
	}
	RefreshHUD();
	GetWorld()->GetTimerManager().SetTimer(TurnTimer, this, &USGBattleSubsystem::EndTurn, ThinkSeconds() * 2.0f + 0.4f, false);
}

void USGBattleSubsystem::PlayAutoTurn()
{
	ASGHeroCharacter* Hero = GetHero();
	const TArray<ASGEnemyUnit*> Living = GetLivingEnemies();
	if (!Hero || !CurrentActor.IsValid() || Living.Num() == 0)
	{
		EndTurn();
		return;
	}
	// A simple player: Spirit Special when affordable, heal when hurt, otherwise alternate a beast attack
	// skill (if affordable) with plain attacks. Exercises every path with the real rules.
	const float Spirit = Hero->GetAttributes()->GetSpirit();
	const float HealthShare = Hero->GetAttributes()->GetHealth() / FMath::Max(Hero->GetAttributes()->GetMaxHealth(), 1.0f);
	const USGSkillDefinition* Choice = nullptr;
	for (const USGSkillDefinition* Skill : Hero->GetLearnedSkills(true, true))
	{
		if (Spirit >= Skill->SpiritCost)
		{
			Choice = Skill;
		}
	}
	for (const USGSkillDefinition* Skill : Hero->GetLearnedSkills(false, true))
	{
		if (Choice || Spirit < Skill->SpiritCost)
		{
			continue;
		}
		const bool bHeal = Skill->Effect == ESGSkillEffect::Heal && HealthShare < 0.6f;
		const bool bBuff = Skill->Effect == ESGSkillEffect::Buff
			&& !TimedBuffs.ContainsByPredicate([Hero](const FSGTimedBuff& B) { return B.Owner.Get() == Hero; });
		const bool bStrike = Skill->Effect == ESGSkillEffect::Damage && Round % 2 == 0;
		if (bHeal || bBuff || bStrike)
		{
			Choice = Skill;
		}
	}
	PendingSkill = Choice;
	if (!Choice)
	{
		BeginHeroAttack(Living[0], /*bAutoAim*/ true);
		return;
	}
	UE_LOG(LogSG, Log, TEXT("Auto battle uses %s"), *Choice->GetName());
	if (Choice->Targeting == ESGSkillTargeting::Self)
	{
		ExecuteSkill({ Hero });
	}
	else
	{
		BeginHeroAttack(Living[Choice->Targeting == ESGSkillTargeting::AllEnemies ? Living.Num() / 2 : 0], /*bAutoAim*/ true);
	}
}

float USGBattleSubsystem::AwardVictoryXP()
{
	ASGHeroCharacter* Hero = GetHero();
	if (!Hero)
	{
		return 0.0f;
	}
	int32 Earned = 0;
	for (const ASGEnemyUnit* Enemy : SpawnedEnemies)
	{
		if (Enemy && Enemy->GetDefinition())
		{
			Earned += Enemy->GetDefinition()->XPRewardPerLevel * Enemy->GetUnitLevel();
		}
	}
	const FSGLevelUpReport Report = Hero->AddXP(Earned);
	// Accessories this fight was guarding (worn at once if the slot is empty, otherwise in the bag).
	FString Found;
	if (const ASGEncounter* Encounter = ActiveEncounter.Get())
	{
		for (const USGAccessoryDefinition* Reward : Encounter->GetRewards())
		{
			if (Reward && !Hero->GetOwnedAccessories().Contains(Reward))
			{
				Hero->AddAccessory(Reward, /*bEquipIfFree*/ true);
				Found += (Found.IsEmpty() ? TEXT("") : TEXT(", ")) + Reward->DisplayName.ToString();
				UE_LOG(LogSG, Log, TEXT("Victory reward: %s"), *Reward->GetName());
			}
		}
	}
	ShowMessage(Found.IsEmpty()
		? FText::Format(LOCTEXT("VictoryXP", "VICTORY     +{0} XP"), FText::AsNumber(Earned))
		: FText::Format(LOCTEXT("VictoryXPFound", "VICTORY     +{0} XP     Found: {1}"), FText::AsNumber(Earned), FText::FromString(Found)));
	if (!Report.LeveledUp())
	{
		return 0.0f;
	}
	FString Learned;
	for (const USGSkillDefinition* Skill : Report.NewSkills)
	{
		Learned += (Learned.IsEmpty() ? TEXT("") : TEXT(", ")) + Skill->DisplayName.ToString();
	}
	const FText LevelText = Learned.IsEmpty()
		? FText::Format(LOCTEXT("LevelUp", "LEVEL UP!  Lv{0}"), FText::AsNumber(Report.NewLevel))
		: FText::Format(LOCTEXT("LevelUpSkills", "LEVEL UP!  Lv{0}  -  learned {1}"), FText::AsNumber(Report.NewLevel), FText::FromString(Learned));
	const float Delay = GetDefault<USGBattleSettings>()->VictoryHoldSeconds * 0.6f;
	GetWorld()->GetTimerManager().SetTimer(FlowTimer, FTimerDelegate::CreateWeakLambda(this, [this, LevelText]()
	{
		ShowMessage(LevelText);
		if (HUD && GetHero())
		{
			HUD->ShowPopup(LOCTEXT("LevelUpPopup", "LEVEL UP!"), FLinearColor(1.0f, 0.82f, 0.25f), GetHero());
		}
	}), Delay, false);
	return GetDefault<USGBattleSettings>()->LevelUpHoldSeconds;
}

void USGBattleSubsystem::HandleReaction(const FGameplayTag& ReactionType)
{
	// Reactions only mean something while an enemy's turn is running; elsewhere the button is ignored
	// (it must not trigger the parry lockout during the hero's own menu).
	const ASGHeroCharacter* Hero = GetHero();
	const bool bEnemyTurn = CurrentActor.IsValid() && CurrentActor.Get() != Hero
		&& (TurnState == ESGTurnState::Acting || TurnState == ESGTurnState::EnemyThinking);
	if (Phase != ESGBattlePhase::Fighting || !bEnemyTurn || !Hero || Hero->IsDead())
	{
		return;
	}
	if (USGReactionComponent* Reactions = Hero->GetReactions())
	{
		Reactions->HandleReactionInput(ReactionType);
	}
}

void USGBattleSubsystem::HandleReactionNotice(const FSGReactionNotice& Notice)
{
	ASGHeroCharacter* Hero = GetHero();
	if (!Hero)
	{
		return;
	}
	const FText Spirit = Notice.SpiritGained > 0.0f
		? FText::Format(LOCTEXT("SpiritGain", "   +{0} Spirit"), FText::AsNumber(FMath::RoundToInt(Notice.SpiritGained)))
		: FText::GetEmpty();
	const AActor* Attacker = Notice.Attacker.Get();
	const ASGCombatUnit* AttackerUnit = Cast<ASGCombatUnit>(Attacker);
	switch (Notice.Result)
	{
	case ESGReactionResult::Success:
		ShowMessage(FText::Format(LOCTEXT("Parried", "{0}  {1} deflects {2}'s blow{3}"), Notice.Label,
			Hero->GetUnitDisplayName(), AttackerUnit ? AttackerUnit->GetUnitDisplayName() : FText::GetEmpty(), Spirit));
		break;
	case ESGReactionResult::PerfectDefense:
		ShowMessage(FText::Format(LOCTEXT("PerfectDefenseMsg", "{0}  Next turn: two actions{1}"), Notice.Label, Spirit));
		break;
	default:
		break; // a mistimed press only gets the pop-up; the message line keeps the attack's text
	}
	if (HUD)
	{
		HUD->ShowPopup(Notice.Label, Notice.Color, Hero);
	}
	UE_LOG(LogSG, Log, TEXT("Reaction notice: %s (%s)%s"), *Notice.Label.ToString(),
		*UEnum::GetValueAsString(Notice.Result), *Spirit.ToString());
}

void USGBattleSubsystem::HandleReactionWindowsChanged(bool bAnyOpen)
{
	if (HUD && GetDefault<USGBattleSettings>()->bShowReactionWindows && USGUserSettings::GetData(this).bShowParryCue)
	{
		HUD->SetReactionCue(bAnyOpen ? GetHero() : nullptr);
	}
}

void USGBattleSubsystem::HandleSpiritChanged(const FOnAttributeChangeData& Change)
{
	RefreshHUD(); // the Spirit bar
}

// =============================================================================================
// Staging
// =============================================================================================

ASGBattleArena* USGBattleSubsystem::FindArenaInStage() const
{
	const ULevel* StageLevel = StageStreaming ? StageStreaming->GetLoadedLevel() : nullptr;
	if (!StageLevel)
	{
		return nullptr;
	}
	for (AActor* Actor : StageLevel->Actors)
	{
		if (ASGBattleArena* Arena = Cast<ASGBattleArena>(Actor))
		{
			return Arena;
		}
	}
	return nullptr;
}

void USGBattleSubsystem::StageUnits(ASGBattleArena* Arena)
{
	ASGPlayerController* Player = ActivePlayer.Get();
	ASGEncounter* Encounter = ActiveEncounter.Get();
	ASGHeroCharacter* Hero = GetHero();
	if (!Player || !Encounter || !Hero)
	{
		return;
	}

	// The free-roam enemy steps aside while we're away (it is marked defeated on a win).
	Encounter->SetActorHiddenInGame(true);
	Encounter->SetActorEnableCollision(false);

	PlaceUnitOnSpot(Hero, Arena->GetHeroSpot());
	Player->SetControlRotation(Arena->GetHeroSpot().Rotator());
	Combatants.Reset();
	Combatants.Add(Hero);

	const USGBattleFormation* Formation = Encounter->GetFormation();
	for (const FSGFormationSlot& Slot : Formation->Enemies)
	{
		FTransform Spot;
		if (!Arena->GetEnemySpot(Slot.ArenaSlot, Spot))
		{
			UE_LOG(LogSG, Warning, TEXT("Arena %s has no position for ArenaSlot %d; enemy skipped."), *Arena->GetName(), Slot.ArenaSlot);
			continue;
		}
		SpawnEnemy(Slot, Spot);
	}
	if (Formation->bHasBoss)
	{
		SpawnEnemy(Formation->Boss, Arena->GetBossSpot());
	}
	for (ASGEnemyUnit* Enemy : SpawnedEnemies)
	{
		Combatants.Add(Enemy);
	}

	// Camera: cut (the screen is covered) to the arena camera and layer the battle sway on top.
	Player->SetViewTarget(Arena);
	if (!ActiveCameraModifier.IsValid() && USGUserSettings::GetData(this).bScreenShake)
	{
		if (UClass* ModifierClass = GetDefault<USGBattleSettings>()->BattleCameraModifierClass.LoadSynchronous())
		{
			if (Player->PlayerCameraManager)
			{
				ActiveCameraModifier = Player->PlayerCameraManager->AddNewCameraModifier(ModifierClass);
			}
		}
	}
}

void USGBattleSubsystem::SpawnEnemy(const FSGFormationSlot& Slot, const FTransform& Spot)
{
	if (!Slot.Enemy)
	{
		return;
	}

	UClass* UnitClass = GetDefault<USGBattleSettings>()->EnemyUnitClass.LoadSynchronous();
	if (!UnitClass)
	{
		UnitClass = ASGEnemyUnit::StaticClass();
	}

	FActorSpawnParameters Params;
	// Spots are authored; never let collision with the stage cancel or nudge a spawn.
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASGEnemyUnit* Unit = GetWorld()->SpawnActor<ASGEnemyUnit>(UnitClass, Spot, Params);
	if (!Unit)
	{
		return;
	}

	Unit->InitFromDefinition(Slot.Enemy, Slot.Level);
	PlaceUnitOnSpot(Unit, Spot);
	SpawnedEnemies.Add(Unit);
}

void USGBattleSubsystem::DestroyEnemies()
{
	for (ASGEnemyUnit* Unit : SpawnedEnemies)
	{
		if (Unit)
		{
			Unit->Destroy();
		}
	}
	SpawnedEnemies.Reset();
}

void USGBattleSubsystem::BindCombatants()
{
	for (ASGCombatUnit* Unit : Combatants)
	{
		if (UAbilitySystemComponent* ASC = Unit ? Unit->GetAbilitySystemComponent() : nullptr)
		{
			ASC->GetGameplayAttributeValueChangeDelegate(USGAttributeSet::GetHealthAttribute()).AddUObject(this, &USGBattleSubsystem::HandleHealthChanged);
			ASC->GetGameplayAttributeValueChangeDelegate(USGAttributeSet::GetSpiritAttribute()).AddUObject(this, &USGBattleSubsystem::HandleSpiritChanged);
			ASC->AbilityEndedCallbacks.AddUObject(this, &USGBattleSubsystem::HandleAbilityEnded);
		}
	}
	if (USGReactionComponent* Reactions = GetHero() ? GetHero()->GetReactions() : nullptr)
	{
		Reactions->OnReaction.AddUObject(this, &USGBattleSubsystem::HandleReactionNotice);
		Reactions->OnWindowsChanged.AddUObject(this, &USGBattleSubsystem::HandleReactionWindowsChanged);
	}
}

void USGBattleSubsystem::UnbindCombatants()
{
	for (ASGCombatUnit* Unit : Combatants)
	{
		if (UAbilitySystemComponent* ASC = Unit ? Unit->GetAbilitySystemComponent() : nullptr)
		{
			ASC->GetGameplayAttributeValueChangeDelegate(USGAttributeSet::GetHealthAttribute()).RemoveAll(this);
			ASC->GetGameplayAttributeValueChangeDelegate(USGAttributeSet::GetSpiritAttribute()).RemoveAll(this);
			ASC->AbilityEndedCallbacks.RemoveAll(this);
		}
	}
	if (USGReactionComponent* Reactions = GetHero() ? GetHero()->GetReactions() : nullptr)
	{
		Reactions->OnReaction.RemoveAll(this);
		Reactions->OnWindowsChanged.RemoveAll(this);
	}
}

void USGBattleSubsystem::PlaceUnitOnSpot(ASGCombatUnit* Unit, const FTransform& Spot)
{
	const float HalfHeight = Unit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Location = Spot.GetLocation() + FVector(0.0, 0.0, HalfHeight);
	Unit->SetActorLocationAndRotation(Location, Spot.Rotator(), /*bSweep*/ false, nullptr, ETeleportType::TeleportPhysics);
}

// =============================================================================================
// UI
// =============================================================================================

void USGBattleSubsystem::CreateHUD()
{
	if (HUD || !ActivePlayer.IsValid())
	{
		return;
	}
	UClass* HUDClass = GetDefault<USGBattleSettings>()->BattleHUDClass.LoadSynchronous();
	HUD = CreateWidget<USGBattleHUD>(ActivePlayer.Get(), HUDClass ? HUDClass : USGBattleHUD::StaticClass());
	if (HUD)
	{
		HUD->AddToViewport();
	}
}

void USGBattleSubsystem::DestroyHUD()
{
	if (HUD)
	{
		HUD->RemoveFromParent();
		HUD = nullptr;
	}
}

void USGBattleSubsystem::ShowMessage(const FText& Message)
{
	LastMessage = Message;
	RefreshHUD();
}

void USGBattleSubsystem::RefreshHUD()
{
	if (!HUD)
	{
		return;
	}

	// Turn order: who acts now, then who is still to act this round.
	FString Order = FString::Printf(TEXT("Round %d    "), Round);
	if (const ASGCombatUnit* Current = CurrentActor.Get())
	{
		Order += FString::Printf(TEXT("[ %s%s ]"), *Current->GetUnitDisplayName().ToString(),
			(Current == GetHero() && HeroBonusActions > 0) ? TEXT(" x2") : TEXT(""));
	}
	for (const TWeakObjectPtr<ASGCombatUnit>& Next : TurnQueue)
	{
		if (Next.IsValid() && !Next->IsDead())
		{
			Order += FString::Printf(TEXT("  >  %s"), *Next->GetUnitDisplayName().ToString());
		}
	}
	HUD->SetTurnOrder(FText::FromString(Order));
	HUD->SetMessage(LastMessage);

	if (const ASGHeroCharacter* Hero = GetHero())
	{
		const USGAttributeSet* A = Hero->GetAttributes();
		HUD->SetHeroStatus(FText::Format(LOCTEXT("HeroLevel", "{0}  Lv{1}"), Hero->GetUnitDisplayName(), FText::AsNumber(Hero->GetHeroLevel())),
			A->GetHealth(), A->GetMaxHealth(), A->GetSpirit(), A->GetMaxSpirit());
	}

	// Enemy list, with the target marker while choosing.
	const TArray<ASGEnemyUnit*> Living = GetLivingEnemies();
	ASGEnemyUnit* Targeted = (TurnState == ESGTurnState::SelectingTarget && Living.IsValidIndex(TargetIndex)) ? Living[TargetIndex] : nullptr;
	// The chevron follows the highlighted enemy while choosing; during the ring it marks the chosen one.
	HUD->SetTargetActor(TurnState == ESGTurnState::Aiming ? AimTarget.Get() : Targeted);
	FString Enemies;
	for (const ASGEnemyUnit* Enemy : SpawnedEnemies)
	{
		if (!Enemy)
		{
			continue;
		}
		const USGAttributeSet* A = Enemy->GetAttributes();
		Enemies += FString::Printf(TEXT("%s%s Lv%d   %s\n"),
			Enemy == Targeted ? TEXT(">  ") : TEXT("    "),
			*Enemy->GetUnitDisplayName().ToString(), Enemy->GetUnitLevel(),
			Enemy->IsDead() ? TEXT("down") : *FString::Printf(TEXT("HP %.0f/%.0f"), A->GetHealth(), A->GetMaxHealth()));
	}
	HUD->SetEnemyList(FText::FromString(Enemies.TrimEnd()));

	// Menu for the current state.
	TArray<FSGMenuEntry> Entries;
	FText Title;
	if (TurnState == ESGTurnState::AwaitingCommand)
	{
		Title = LOCTEXT("Actions", "Actions");
		for (int32 Index = 0; Index < NumActions; ++Index)
		{
			Entries.Add(MakeEntry(ActionLabels[Index], IsActionAvailable(Index)));
		}
		HUD->SetMenu(Title, Entries, MenuIndex);
	}
	else if (TurnState == ESGTurnState::SelectingSkill)
	{
		const float Spirit = GetHero() ? GetHero()->GetAttributes()->GetSpirit() : 0.0f;
		for (const USGSkillDefinition* Skill : SkillMenu)
		{
			Entries.Add(MakeEntry(Skill->GetMenuLabel(), Spirit + KINDA_SMALL_NUMBER >= Skill->SpiritCost));
		}
		HUD->SetMenu(bSkillMenuIsSpecials ? LOCTEXT("SpecialsTitle", "Spirit Specials") : LOCTEXT("SkillsTitle", "Beast Skills"),
			Entries, SkillMenuIndex);
	}
	else if (TurnState == ESGTurnState::SelectingGear)
	{
		for (const USGAccessoryDefinition* Accessory : GearMenu)
		{
			const int32 Turns = Accessory->GetBattleSwapTurns();
			Entries.Add(MakeEntry(FText::Format(LOCTEXT("GearEntry", "{0}   [{1}, {2} {2}|plural(one=turn,other=turns)]"),
				Accessory->DisplayName, USGAccessoryDefinition::GetSlotLabel(Accessory->Slot), Turns), true));
		}
		HUD->SetMenu(LOCTEXT("GearTitle", "Gear  -  change an accessory"), Entries, GearMenuIndex);
	}
	else if (TurnState == ESGTurnState::SelectingTarget)
	{
		HUD->SetMenu(LOCTEXT("TargetHelp", "Left / Right: target     Confirm: attack     Cancel: back"),
			{ MakeEntry(PendingSkill ? PendingSkill->DisplayName : LOCTEXT("Attack", "Attack"), true) }, 0);
	}
	else if (TurnState == ESGTurnState::GameOver)
	{
		for (int32 Index = 0; Index < NumGameOverOptions; ++Index)
		{
			Entries.Add(MakeEntry(GameOverLabels[Index], true));
		}
		HUD->SetMenu(LOCTEXT("GameOver", "Game Over"), Entries, MenuIndex);
	}
	else
	{
		HUD->SetMenu(FText::GetEmpty(), TArray<FSGMenuEntry>(), -1);
	}
}

#undef LOCTEXT_NAMESPACE
