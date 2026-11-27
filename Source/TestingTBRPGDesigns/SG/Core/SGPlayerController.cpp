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
	return Mode == ESGPlayMode::Battle ? BattleContexts : ExplorationContexts;
}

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
