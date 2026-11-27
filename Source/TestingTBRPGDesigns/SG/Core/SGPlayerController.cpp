#include "SG/Core/SGPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "SG/Battle/SGBattleSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputMappingContext.h"
#include "SG/Core/SGLog.h"
#include "SG/UI/SGToastWidget.h"
#include "SG/UI/SGScreenWidget.h"
#include "SG/Core/SGBattleSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem(const APlayerController* PC)
	{
		// Contexts live on the LocalPlayer's Enhanced Input subsystem, not on the controller itself,
		// so only a locally controlled player has one.
		return PC && PC->IsLocalController()
			? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer())
			: nullptr;
	}
}

void ASGPlayerController::BeginPlay()
{
	Super::BeginPlay();
	AddContexts(ContextsFor(PlayMode));
	if (IsLocalController() && !GetDefault<USGBattleSettings>()->bSkipTitleScreen)
	{
		ShowTitleScreen();
	}
}

void ASGPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		return;
	}
	// Started (not Triggered): one menu step per press, not one per frame while held.
	if (ConfirmAction)
	{
		Input->BindAction(ConfirmAction, ETriggerEvent::Started, this, &ASGPlayerController::HandleConfirm);
		// Completed = the button was let go. The aim ring is "hold, then release on time" (M4).
		Input->BindAction(ConfirmAction, ETriggerEvent::Completed, this, &ASGPlayerController::HandleConfirmReleased);
	}
	if (CancelAction)   { Input->BindAction(CancelAction, ETriggerEvent::Started, this, &ASGPlayerController::HandleCancel); }
	if (NavigateAction) { Input->BindAction(NavigateAction, ETriggerEvent::Started, this, &ASGPlayerController::HandleNavigate); }

	// Started: the press itself is the timing. Reacting on release would add the hold time as lag.
	for (const FSGReactionInput& Reaction : ReactionInputs)
	{
		if (Reaction.Action && Reaction.ReactionType.IsValid())
		{
			const FGameplayTag Type = Reaction.ReactionType;
			Input->BindActionValueLambda(Reaction.Action, ETriggerEvent::Started,
				[this, Type](const FInputActionValue&) { HandleReaction(Type); });
		}
	}
}

void ASGPlayerController::HandleConfirm()
{
	if (PlayMode == ESGPlayMode::Menu)
	{
		ConfirmScreen();
		return;
	}
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->HandleConfirm();
	}
}

void ASGPlayerController::HandleConfirmReleased()
{
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->HandleConfirmReleased();
	}
}

void ASGPlayerController::HandleReaction(FGameplayTag ReactionType)
{
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->HandleReaction(ReactionType);
	}
}

void ASGPlayerController::HandleCancel()
{
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->HandleCancel();
	}
}

void ASGPlayerController::HandleNavigate(const FInputActionValue& Value)
{
	if (PlayMode == ESGPlayMode::Menu)
	{
		const float Y = Value.Get<FVector2D>().Y;
		if (Screen && FMath::Abs(Y) > 0.5f)
		{
			ScreenIndex += Y > 0.0f ? -1 : 1; // up = previous entry
			ScreenIndex = (ScreenIndex % Screen->GetNumEntries() + Screen->GetNumEntries()) % Screen->GetNumEntries();
			Screen->SetSelected(ScreenIndex);
		}
		return;
	}
	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->HandleNavigate(Value.Get<FVector2D>());
	}
}

void ASGPlayerController::SetPlayMode(ESGPlayMode NewMode)
{
	if (NewMode == PlayMode)
	{
		return;
	}

	RemoveContexts(ContextsFor(PlayMode));
	PlayMode = NewMode;
	AddContexts(ContextsFor(PlayMode));

	if (NewMode == ESGPlayMode::Battle)
	{
		// Removing the movement context stops NEW input, but the body would still slide on its
		// current velocity. Stop it so the hero holds position when the battle begins.
		if (ACharacter* Hero = GetCharacter())
		{
			Hero->GetCharacterMovement()->StopMovementImmediately();
		}
	}

	UE_LOG(LogSG, Log, TEXT("%s: play mode -> %s"), *GetName(), *UEnum::GetValueAsString(PlayMode));
}

const TArray<FSGInputContextEntry>& ASGPlayerController::ContextsFor(ESGPlayMode Mode) const
{
	// Menus use the battle contexts: they already map Confirm / Cancel / Navigate on keyboard and pad.
	return Mode == ESGPlayMode::Exploration ? ExplorationContexts : BattleContexts;
}

// =============================================================================================
// Title / end screens (M8)
// =============================================================================================

#define LOCTEXT_NAMESPACE "SGScreens"

void ASGPlayerController::ShowTitleScreen()
{
	OpenScreen(EScreen::Title);
}

void ASGPlayerController::ShowEndScreen()
{
	OpenScreen(EScreen::End);
}

void ASGPlayerController::OpenScreen(EScreen Which)
{
	if (!Screen)
	{
		Screen = CreateWidget<USGScreenWidget>(this, USGScreenWidget::StaticClass());
		if (!Screen)
		{
			return;
		}
	}
	const FText Footer = LOCTEXT("Footer", "Up / Down  -  Confirm (Space / Enter / A)");
	if (Which == EScreen::Title)
	{
		Screen->Setup(LOCTEXT("Title", "SHADOWBOUND GULF"),
			LOCTEXT("Subtitle", "Beneath the bayou, the old machines wake.  Your shadow answers."),
			{ LOCTEXT("Begin", "Begin"), LOCTEXT("QuitTitle", "Quit") }, Footer);
	}
	else
	{
		Screen->Setup(LOCTEXT("EndTitle", "THE ENGINE FALLS SILENT"),
			LOCTEXT("EndSubtitle", "The Rougarou sinks back into your shadow.  The Gulf is quiet... for now.\nThanks for playing the Shadowbound Gulf slice."),
			{ LOCTEXT("Again", "Play again"), LOCTEXT("QuitEnd", "Quit") }, Footer);
	}
	ActiveScreen = Which;
	ScreenIndex = 0;
	if (!Screen->IsInViewport())
	{
		Screen->AddToViewport(/*ZOrder*/ 100);
	}
	SetPlayMode(ESGPlayMode::Menu);
	UE_LOG(LogSG, Log, TEXT("Screen opened: %s"), Which == EScreen::Title ? TEXT("title") : TEXT("end"));
}

void ASGPlayerController::CloseScreen()
{
	if (Screen)
	{
		Screen->RemoveFromParent();
	}
	ActiveScreen = EScreen::None;
	SetPlayMode(ESGPlayMode::Exploration);
}

void ASGPlayerController::ConfirmScreen()
{
	const bool bQuit = ScreenIndex == 1;
	if (bQuit)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		return;
	}
	if (ActiveScreen == EScreen::Title)
	{
		CloseScreen();
		ShowToast(LOCTEXT("Intro", "Touch a machine to fight.  Walk into charms to wear them."), 6.0f);
	}
	else
	{
		// Play again: reload the level (fresh hero, enemies back).
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
	}
}

#undef LOCTEXT_NAMESPACE

void ASGPlayerController::AddContexts(const TArray<FSGInputContextEntry>& Contexts)
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem(this);
	if (!InputSubsystem)
	{
		return;
	}

	for (const FSGInputContextEntry& Entry : Contexts)
	{
		if (Entry.Context)
		{
			InputSubsystem->AddMappingContext(Entry.Context, Entry.Priority);
		}
		else
		{
			// A null entry is a setup mistake in the Blueprint defaults; say so instead of failing silently.
			UE_LOG(LogSG, Warning, TEXT("%s: an input context entry has no Context assigned."), *GetName());
		}
	}
}

void ASGPlayerController::RemoveContexts(const TArray<FSGInputContextEntry>& Contexts)
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem(this);
	if (!InputSubsystem)
	{
		return;
	}

	for (const FSGInputContextEntry& Entry : Contexts)
	{
		if (Entry.Context)
		{
			InputSubsystem->RemoveMappingContext(Entry.Context);
		}
	}
}

void ASGPlayerController::ShowToast(const FText& Message, float Seconds)
{
	if (!Toast)
	{
		Toast = CreateWidget<USGToastWidget>(this, USGToastWidget::StaticClass());
		if (!Toast)
		{
			return;
		}
		Toast->AddToViewport(/*ZOrder*/ 50);
	}
	Toast->Show(Message, Seconds);
	UE_LOG(LogSG, Log, TEXT("Toast: %s"), *Message.ToString());
}
