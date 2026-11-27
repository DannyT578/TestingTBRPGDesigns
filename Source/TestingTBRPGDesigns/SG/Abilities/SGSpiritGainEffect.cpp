#include "SG/Abilities/SGSpiritGainEffect.h"

#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Core/SGGameplayTags.h"

USGSpiritGainEffect::USGSpiritGainEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat Amount;
	Amount.DataTag = SGTags::Data_SpiritGain;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = USGAttributeSet::GetSpiritAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Amount);
	Modifiers.Add(Modifier);
}
