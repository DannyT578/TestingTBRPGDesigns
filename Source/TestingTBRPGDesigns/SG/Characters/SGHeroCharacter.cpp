#include "SG/Characters/SGHeroCharacter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "SG/Beasts/SGBeastActor.h"
#include "SG/Combat/SGAimRingConfig.h"
#include "SG/Combat/SGReactionComponent.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

ASGHeroCharacter::ASGHeroCharacter()
{
	// Values below are starting DEFAULTS, matching the UE third-person template so movement feels
	// familiar. All of them are editable on the components in BP_SGHero; tune there, not here.

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// The hero has no attack animation yet (Manny placeholder): it lunges at the target instead.
	LungeDistance = 250.0f;
	AttackImpactSeconds = 0.25f;
	AttackTotalSeconds = 0.6f;

	// The camera orbits freely with the controller; the body turns toward where it moves
	// (classic third-person action-RPG feel), instead of strafing with the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	Movement->JumpZVelocity = 500.0f;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = 500.0f;
	Movement->MinAnalogWalkSpeed = 20.0f;
	Movement->BrakingDecelerationWalking = 2000.0f;
	Movement->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true; // the boom follows the controller's look rotation

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false; // the boom already rotates; don't rotate twice

	Reactions = CreateDefaultSubobject<USGReactionComponent>(TEXT("Reactions"));
}

void ASGHeroCharacter::BeginPlay()
{
	Super::BeginPlay(); // ASGCombatUnit initializes the ASC first

	InitializeStats(BaseStats, StatGrowthPerLevel, StartingLevel);

	if (BeastClass)
	{
		// Spawned once and kept for the hero's lifetime; it stays hidden until a battle summons it.
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Beast = GetWorld()->SpawnActor<ASGBeastActor>(BeastClass, GetActorTransform(), Params);
		if (Beast)
		{
			Beast->BindToHero(this);
		}
	}
	else
	{
		UE_LOG(LogSG, Warning, TEXT("%s has no BeastClass: battles will run without a beast."), *GetName());
	}

	Reactions->OnReaction.AddUObject(this, &ASGHeroCharacter::HandleReactionNotice);
	Reactions->OnIncomingAttackEnded.AddUObject(this, &ASGHeroCharacter::HandleIncomingAttackEnded);
}

void ASGHeroCharacter::HandleReactionNotice(const FSGReactionNotice& Notice)
{
	// Only a parry is a block; a future dodge would move the hero instead.
	if (Beast && Notice.Result == ESGReactionResult::Success && Notice.Type == SGTags::Reaction_Parry)
	{
		Beast->CoverBlock(Notice.Attacker.Get());
	}
}

void ASGHeroCharacter::HandleIncomingAttackEnded(AActor* Attacker)
{
	if (Beast)
	{
		Beast->EndCover();
	}
}

void ASGHeroCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Beast)
	{
		Beast->Destroy();
		Beast = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ASGHeroCharacter::BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds)
{
	if (!Beast)
	{
		Super::BeginAttackPresentation(Target, OutImpactSeconds, OutTotalSeconds); // no beast: the hero lunges
		return;
	}

	// With a beast, the hero stays put and motions it to attack; the beast does the fighting.
	OutImpactSeconds = AttackImpactSeconds;
	OutTotalSeconds = FMath::Max(AttackTotalSeconds, AttackImpactSeconds);
	if (CommandBeastAnim && GetMesh() && GetMesh()->GetAnimInstance())
	{
		// Plays in the Anim Blueprint's DefaultSlot (ABP_Unarmed has one), over the idle. Root motion is
		// ignored so a clip that steps forward (MM_Attack_01 does) still keeps the hero on its spot.
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
		AnimInstance->PlaySlotAnimationAsDynamicMontage(CommandBeastAnim, CommandBeastSlot,
			0.15f, 0.25f, CommandBeastPlayRate);
	}

	// The beast's leap-and-strike sets the timing: the hit lands with its claws.
	Beast->JoinAttack(Target, OutImpactSeconds, OutTotalSeconds);
}

const USGAimRingConfig* ASGHeroCharacter::GetAimRingConfig() const
{
	return AimRing;
}

void ASGHeroCharacter::GetStrikingActors(TArray<AActor*>& OutActors)
{
	Super::GetStrikingActors(OutActors);
	if (Beast)
	{
		OutActors.Add(Beast); // the beast's claws are what actually connect
	}
}

void ASGHeroCharacter::PlayHitReaction()
{
	if (Beast)
	{
		Beast->PlayHitReaction();
	}
}

void ASGHeroCharacter::PlayDeath()
{
	if (Beast)
	{
		Beast->Dismiss(); // the unit is down: the beast sinks back into the hero's shadow
	}
}

void ASGHeroCharacter::ResetToStartingStats()
{
	ClearDead();
	AbilitySystem->SetLooseGameplayTagCount(SGTags::State_PerfectDefense, 0); // a retry starts clean
	InitializeStats(BaseStats, StatGrowthPerLevel, StartingLevel);
}

void ASGHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		// Happens only if Project Settings > Input > Default Input Component Class isn't Enhanced Input.
		UE_LOG(LogSG, Error, TEXT("%s: input component is not an EnhancedInputComponent; no bindings made."), *GetName());
		return;
	}

	// BindAction with a null action asserts, so each binding is guarded and missing setup is reported.
	auto BindIfSet = [this, Input](UInputAction* Action, ETriggerEvent Event, auto Func, const TCHAR* Name)
	{
		if (Action)
		{
			Input->BindAction(Action, Event, this, Func);
		}
		else
		{
			UE_LOG(LogSG, Warning, TEXT("%s: %s is not assigned in the Blueprint defaults."), *GetName(), Name);
		}
	};

	// Triggered fires every frame the action is active, giving continuous movement and look.
	BindIfSet(MoveAction, ETriggerEvent::Triggered, &ASGHeroCharacter::Move, TEXT("MoveAction"));
	BindIfSet(LookAction, ETriggerEvent::Triggered, &ASGHeroCharacter::Look, TEXT("LookAction"));
	BindIfSet(MouseLookAction, ETriggerEvent::Triggered, &ASGHeroCharacter::MouseLook, TEXT("MouseLookAction"));
	// Started/Completed rather than Triggered, so a held button starts one jump and releasing it
	// ends the jump early (variable jump height).
	BindIfSet(JumpAction, ETriggerEvent::Started, &ACharacter::Jump, TEXT("JumpAction"));
	BindIfSet(JumpAction, ETriggerEvent::Completed, &ACharacter::StopJumping, TEXT("JumpAction"));
}

void ASGHeroCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}

	// Move relative to where the CAMERA faces (yaw only), so "forward" always means into the screen.
	const FRotator YawRotation(0.0, Controller->GetControlRotation().Yaw, 0.0);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

void ASGHeroCharacter::Look(const FInputActionValue& Value)
{
	ApplyLook(Value.Get<FVector2D>(), StickLookSensitivity);
}

void ASGHeroCharacter::MouseLook(const FInputActionValue& Value)
{
	ApplyLook(Value.Get<FVector2D>(), MouseLookSensitivity);
}

void ASGHeroCharacter::ApplyLook(const FVector2D& LookAxis, const FVector2D& Sensitivity)
{
	AddControllerYawInput(LookAxis.X * Sensitivity.X);
	AddControllerPitchInput(LookAxis.Y * Sensitivity.Y);
}
