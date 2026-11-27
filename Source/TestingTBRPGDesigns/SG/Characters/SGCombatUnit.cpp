#include "SG/Characters/SGCombatUnit.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "SG/Abilities/SGAttackAbility.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

ASGCombatUnit::ASGCombatUnit()
{
	// Nothing ticks on combat units yet. Turn it on per subclass when something needs it,
	// rather than paying for Tick on every enemy by default.
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	// Single-player: nothing to replicate. Minimal mode would matter only with networking.
	AbilitySystem->SetIsReplicated(false);

	Attributes = CreateDefaultSubobject<USGAttributeSet>(TEXT("Attributes"));

	DefaultAbilities.Add(USGAttackAbility::StaticClass());
}

UAbilitySystemComponent* ASGCombatUnit::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ASGCombatUnit::BeginPlay()
{
	Super::BeginPlay();

	// Tells the ASC who owns it (this actor) and whose body acts (also this actor). Every GAS call
	// silently fails before this runs - the most common GAS setup bug.
	AbilitySystem->InitAbilityActorInfo(this, this);

	for (const TSubclassOf<UGameplayAbility>& Ability : DefaultAbilities)
	{
		if (Ability)
		{
			AbilitySystem->GiveAbility(FGameplayAbilitySpec(Ability, 1));
		}
	}
}

void ASGCombatUnit::InitializeStats(const FSGUnitStats& BaseStats, const FSGUnitStats& GrowthPerLevel, int32 Level)
{
	const FSGUnitStats Stats = BaseStats.AtLevel(GrowthPerLevel, Level);

	// Initialization writes base values directly. This is the one sanctioned exception to "change
	// attributes only through GameplayEffects": there is nothing to undo or stack yet.
	// (Alternative: an instant GE_InitStats with SetByCaller magnitudes. Same result, more assets.)
	// Max values first, so the Health/Spirit clamps in USGAttributeSet see the right maximum.
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetMaxHealthAttribute(), Stats.MaxHealth);
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetMaxSpiritAttribute(), Stats.MaxSpirit);
	// Full health = the CURRENT MaxHealth, which includes active bonuses (equipped accessories, M6).
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetHealthAttribute(),
		AbilitySystem->GetNumericAttribute(USGAttributeSet::GetMaxHealthAttribute()));
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetSpiritAttribute(), 0.0f);
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetAttackAttribute(), Stats.Attack);
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetDefenseAttribute(), Stats.Defense);
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetSpeedAttribute(), Stats.Speed);
	AbilitySystem->SetNumericAttributeBase(USGAttributeSet::GetLuckAttribute(), Stats.Luck);

	UE_LOG(LogSG, Log, TEXT("%s stats @Lv%d: HP %.0f ATK %.0f DEF %.0f SPD %.0f LCK %.0f SR %.0f"),
		*GetName(), Level, Stats.MaxHealth, Stats.Attack, Stats.Defense, Stats.Speed, Stats.Luck, Stats.MaxSpirit);
}

FText ASGCombatUnit::GetUnitDisplayName() const
{
	return FText::FromString(GetName());
}

bool ASGCombatUnit::IsDead() const
{
	return AbilitySystem->HasMatchingGameplayTag(SGTags::State_Dead);
}

void ASGCombatUnit::MarkDead()
{
	if (IsDead())
	{
		return;
	}
	// A LOOSE tag: set directly by code, not granted by an effect. Fine for a state the battle flow owns.
	AbilitySystem->AddLooseGameplayTag(SGTags::State_Dead);
	PlayDeath();
}

void ASGCombatUnit::ClearDead()
{
	AbilitySystem->SetLooseGameplayTagCount(SGTags::State_Dead, 0);
}

void ASGCombatUnit::BeginAttackPresentation(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds)
{
	OutImpactSeconds = AttackImpactSeconds;
	OutTotalSeconds = FMath::Max(AttackTotalSeconds, AttackImpactSeconds);

	if (LungeDistance > 0.0f && Target)
	{
		// Greybox "attack animation": step toward the target, stopping short of it, and back afterwards.
		AttackStartLocation = GetActorLocation();
		FVector ToTarget = Target->GetActorLocation() - AttackStartLocation;
		ToTarget.Z = 0.0;
		const double Step = FMath::Min<double>(LungeDistance, FMath::Max(ToTarget.Size() - 150.0, 0.0));
		SetActorLocation(AttackStartLocation + ToTarget.GetSafeNormal() * Step);
		bLunging = true;
	}
}

void ASGCombatUnit::EndAttackPresentation()
{
	if (bLunging)
	{
		SetActorLocation(AttackStartLocation);
		bLunging = false;
	}
}
