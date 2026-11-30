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
#include "Components/StaticMeshComponent.h"
#include "SG/Abilities/SGSkillAbility.h"
#include "SG/Abilities/SGStatEffects.h"
#include "SG/Progression/SGAccessoryDefinition.h"
#include "SG/Core/SGUserSettings.h"
#include "SG/Progression/SGHeroProgression.h"
#include "SG/Progression/SGSkillDefinition.h"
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

	HeroLevel = FMath::Max(StartingLevel, 1);
	InitializeStats(BaseStats, StatGrowthPerLevel, HeroLevel);
	GrantUnlockedSkills();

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

	// After the beast exists: beast accessories attach to its mesh. Then refill HP so the bonuses count.
	for (const USGAccessoryDefinition* Accessory : StartingAccessories)
	{
		Equip(Accessory);
	}
	for (const USGAccessoryDefinition* Accessory : StartingInventory)
	{
		AddAccessory(Accessory, /*bEquipIfFree*/ false);
	}
	InitializeStats(BaseStats, StatGrowthPerLevel, HeroLevel);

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

void ASGHeroCharacter::BeginSupportPresentation(UAnimationAsset* BeastAnimation, float& OutImpactSeconds, float& OutTotalSeconds)
{
	OutImpactSeconds = AttackImpactSeconds;
	OutTotalSeconds = FMath::Max(AttackTotalSeconds, AttackImpactSeconds);
	if (CommandBeastAnim && GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(CommandBeastAnim, CommandBeastSlot, 0.15f, 0.25f, CommandBeastPlayRate);
	}
	const float Length = Beast ? Beast->PlaySupportAnimation(BeastAnimation) : 0.0f;
	if (Length > 0.0f)
	{
		// The skill takes hold at the peak of the roar.
		OutImpactSeconds = Length * 0.45f;
		OutTotalSeconds = Length;
	}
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
	InitializeStats(BaseStats, StatGrowthPerLevel, HeroLevel);
}

// =============================================================================================
// Progression (M6)
// =============================================================================================

int32 ASGHeroCharacter::GetXPToNext() const
{
	return Progression ? Progression->GetXPToNext(HeroLevel) : 0;
}

FSGLevelUpReport ASGHeroCharacter::AddXP(int32 Amount)
{
	FSGLevelUpReport Report;
	Report.OldLevel = HeroLevel;
	XP += FMath::Max(Amount, 0);
	while (Progression && HeroLevel < Progression->GetMaxLevel() && XP >= GetXPToNext())
	{
		XP -= GetXPToNext();
		++HeroLevel;
		Report.NewSkills.Append(GrantUnlockedSkills());
	}
	if (Progression && HeroLevel >= Progression->GetMaxLevel())
	{
		XP = 0; // capped
	}
	Report.NewLevel = HeroLevel;
	if (Report.LeveledUp())
	{
		// New stats at the new level, full HP (a level-up heals).
		InitializeStats(BaseStats, StatGrowthPerLevel, HeroLevel);
		UE_LOG(LogSG, Log, TEXT("%s LEVEL UP %d -> %d (%d new skill(s))"), *GetName(), Report.OldLevel, Report.NewLevel, Report.NewSkills.Num());
	}
	UE_LOG(LogSG, Log, TEXT("%s +%d XP -> Lv%d, %d/%d"), *GetName(), Amount, HeroLevel, XP, GetXPToNext());
	return Report;
}

TArray<const USGSkillDefinition*> ASGHeroCharacter::GrantUnlockedSkills()
{
	TArray<const USGSkillDefinition*> Granted;
	if (!Progression)
	{
		return Granted;
	}
	for (const USGSkillDefinition* Skill : Progression->Skills)
	{
		if (Skill && Skill->UnlockLevel <= HeroLevel && !SkillSpecs.Contains(Skill))
		{
			// One spec per skill; the skill asset rides on the spec as its SourceObject (see USGSkillAbility).
			FGameplayAbilitySpec Spec(USGSkillAbility::StaticClass(), HeroLevel, INDEX_NONE, const_cast<USGSkillDefinition*>(Skill));
			SkillSpecs.Add(Skill, AbilitySystem->GiveAbility(Spec));
			Granted.Add(Skill);
			// A full Beast Skill menu: the new skill waits on the bench until the player swaps it in.
			if (!Skill->IsSpiritSpecial() && GetLearnedSkills(false, true).Num() > MaxActiveBeastSkills)
			{
				InactiveSkills.Add(Skill);
			}
			UE_LOG(LogSG, Log, TEXT("%s learned %s (Lv%d)"), *GetName(), *Skill->GetName(), Skill->UnlockLevel);
		}
	}
	return Granted;
}

TArray<const USGSkillDefinition*> ASGHeroCharacter::GetLearnedSkills(bool bSpiritSpecials, bool bActiveOnly) const
{
	TArray<const USGSkillDefinition*> Out;
	if (Progression)
	{
		for (const USGSkillDefinition* Skill : Progression->Skills)
		{
			if (Skill && SkillSpecs.Contains(Skill) && Skill->IsSpiritSpecial() == bSpiritSpecials
				&& (!bActiveOnly || !InactiveSkills.Contains(Skill)))
			{
				Out.Add(Skill);
			}
		}
	}
	return Out;
}

bool ASGHeroCharacter::IsSkillActive(const USGSkillDefinition* Skill) const
{
	return Skill && SkillSpecs.Contains(Skill) && !InactiveSkills.Contains(Skill);
}

bool ASGHeroCharacter::SetSkillActive(const USGSkillDefinition* Skill, bool bActive)
{
	if (!Skill || !SkillSpecs.Contains(Skill))
	{
		return false;
	}
	if (!bActive)
	{
		InactiveSkills.Add(Skill);
		return true;
	}
	if (!Skill->IsSpiritSpecial() && !IsSkillActive(Skill) && GetLearnedSkills(false, true).Num() >= MaxActiveBeastSkills)
	{
		return false; // the menu is full: take one out first
	}
	InactiveSkills.Remove(Skill);
	return true;
}

FGameplayAbilitySpecHandle ASGHeroCharacter::GetSkillSpec(const USGSkillDefinition* Skill) const
{
	const FGameplayAbilitySpecHandle* Handle = SkillSpecs.Find(Skill);
	return Handle ? *Handle : FGameplayAbilitySpecHandle();
}

// =============================================================================================
// Accessories (M6)
// =============================================================================================

const USGAccessoryDefinition* ASGHeroCharacter::GetEquipped(ESGAccessorySlot Slot) const
{
	const FSGEquippedAccessory* Entry = Equipped.Find(Slot);
	return Entry ? Entry->Definition.Get() : nullptr;
}

bool ASGHeroCharacter::IsEquipped(const USGAccessoryDefinition* Accessory) const
{
	return Accessory && GetEquipped(Accessory->Slot) == Accessory;
}

TArray<const USGAccessoryDefinition*> ASGHeroCharacter::GetOwnedAccessories() const
{
	TArray<const USGAccessoryDefinition*> Out;
	for (const USGAccessoryDefinition* Accessory : OwnedAccessories)
	{
		Out.Add(Accessory);
	}
	return Out;
}

bool ASGHeroCharacter::AddAccessory(const USGAccessoryDefinition* Accessory, bool bEquipIfFree)
{
	if (!Accessory)
	{
		return false;
	}
	OwnedAccessories.AddUnique(const_cast<USGAccessoryDefinition*>(Accessory));
	if (bEquipIfFree && !GetEquipped(Accessory->Slot))
	{
		Equip(Accessory);
		return true;
	}
	return IsEquipped(Accessory);
}

void ASGHeroCharacter::Unequip(ESGAccessorySlot Slot)
{
	// Take off its stats and its mesh. The accessory itself stays owned.
	if (FSGEquippedAccessory* Old = Equipped.Find(Slot))
	{
		AbilitySystem->RemoveActiveGameplayEffect(Old->Effect);
		if (Old->MeshComponent)
		{
			Old->MeshComponent->DestroyComponent();
		}
		Equipped.Remove(Slot);
		UE_LOG(LogSG, Log, TEXT("%s unequipped slot %s"), *GetName(), *UEnum::GetValueAsString(Slot));
	}
}

void ASGHeroCharacter::Equip(const USGAccessoryDefinition* Accessory)
{
	if (!Accessory)
	{
		return;
	}
	OwnedAccessories.AddUnique(const_cast<USGAccessoryDefinition*>(Accessory));
	// Take off whatever is in the slot first.
	Unequip(Accessory->Slot);

	FSGEquippedAccessory Entry;
	Entry.Definition = const_cast<USGAccessoryDefinition*>(Accessory);

	// Stats: one infinite effect per accessory, so unequipping is just removing it.
	FGameplayEffectSpecHandle Spec = AbilitySystem->MakeOutgoingSpec(USGAccessoryEffect::StaticClass(), 1.0f, AbilitySystem->MakeEffectContext());
	if (Spec.IsValid())
	{
		const FSGUnitStats& B = Accessory->StatBonus;
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_MaxHealth, B.MaxHealth);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_Attack, B.Attack);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_Defense, B.Defense);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_Speed, B.Speed);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_Luck, B.Luck);
		Spec.Data->SetSetByCallerMagnitude(SGTags::Data_Stat_MaxSpirit, B.MaxSpirit);
		Entry.Effect = AbilitySystem->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}

	// Visual: a static mesh on a bone of the hero or the beast. Attached to the beast, it hides and
	// rises with it (the beast hides its whole actor).
	USkeletalMeshComponent* Body = Accessory->IsBeastSlot() ? (Beast ? Beast->GetMesh() : nullptr) : GetMesh();
	if (Accessory->Mesh && Body)
	{
		UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(Accessory->IsBeastSlot() ? static_cast<AActor*>(Beast) : this);
		MeshComponent->SetStaticMesh(Accessory->Mesh);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetupAttachment(Body, Accessory->AttachBone);
		MeshComponent->SetRelativeTransform(Accessory->AttachOffset);
		MeshComponent->RegisterComponent();
		Entry.MeshComponent = MeshComponent;
	}
	Equipped.Add(Accessory->Slot, Entry);
	UE_LOG(LogSG, Log, TEXT("%s equipped %s (%s) on %s"), *GetName(), *Accessory->GetName(), *Accessory->DescribeBonus().ToString(),
		*Accessory->AttachBone.ToString());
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
	ApplyLook(Value.Get<FVector2D>(), StickLookSensitivity, /*bMouse*/ false);
}

void ASGHeroCharacter::MouseLook(const FInputActionValue& Value)
{
	ApplyLook(Value.Get<FVector2D>(), MouseLookSensitivity, /*bMouse*/ true);
}

void ASGHeroCharacter::ApplyLook(const FVector2D& LookAxis, const FVector2D& Sensitivity, bool bMouse)
{
	// The player's own scale and invert (Tab menu > Settings) on top of the Blueprint's tuning.
	const FSGUserSettingsData& User = USGUserSettings::GetData(this);
	const float Scale = bMouse ? User.MouseSensitivity : User.StickSensitivity;
	AddControllerYawInput(LookAxis.X * Sensitivity.X * Scale);
	AddControllerPitchInput(LookAxis.Y * Sensitivity.Y * Scale * (User.bInvertY ? -1.0f : 1.0f));
}
