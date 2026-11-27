#include "SG/Abilities/SGStatEffects.h"

#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Core/SGGameplayTags.h"

namespace
{
	FGameplayModifierInfo SetByCallerModifier(const FGameplayAttribute& Attribute, const FGameplayTag& DataTag)
	{
		FSetByCallerFloat Amount;
		Amount.DataTag = DataTag;
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Amount);
		return Modifier;
	}
}

USGHealEffect::USGHealEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetHealthAttribute(), SGTags::Data_Heal));
}

void USGStatBuffEffect::Init(const FGameplayAttribute& Attribute)
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Modifiers.Add(SetByCallerModifier(Attribute, SGTags::Data_BuffMagnitude));
}

USGBuffAttackEffect::USGBuffAttackEffect() { Init(USGAttributeSet::GetAttackAttribute()); }
USGBuffDefenseEffect::USGBuffDefenseEffect() { Init(USGAttributeSet::GetDefenseAttribute()); }
USGBuffSpeedEffect::USGBuffSpeedEffect() { Init(USGAttributeSet::GetSpeedAttribute()); }

USGAccessoryEffect::USGAccessoryEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetMaxHealthAttribute(), SGTags::Data_Stat_MaxHealth));
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetAttackAttribute(), SGTags::Data_Stat_Attack));
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetDefenseAttribute(), SGTags::Data_Stat_Defense));
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetSpeedAttribute(), SGTags::Data_Stat_Speed));
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetLuckAttribute(), SGTags::Data_Stat_Luck));
	Modifiers.Add(SetByCallerModifier(USGAttributeSet::GetMaxSpiritAttribute(), SGTags::Data_Stat_MaxSpirit));
}
