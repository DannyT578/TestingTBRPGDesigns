#include "SG/Abilities/SGAttributeSet.h"

#include "GameplayEffectExtension.h"

void USGAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetSpiritAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxSpirit());
	}
	else if (Attribute == GetMaxHealthAttribute() || Attribute == GetMaxSpiritAttribute()
		|| Attribute == GetAttackAttribute() || Attribute == GetDefenseAttribute()
		|| Attribute == GetSpeedAttribute() || Attribute == GetLuckAttribute())
	{
		// A big enough debuff must not push a stat negative (negative Defense would ADD damage).
		NewValue = FMath::Max(NewValue, 0.0f);
	}
}

void USGAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// PreAttributeChange only sees CURRENT values; instant effects write the BASE value, so the
	// clamp has to be repeated here or damage could leave Health's base at -37.
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetSpiritAttribute())
	{
		SetSpirit(FMath::Clamp(GetSpirit(), 0.0f, GetMaxSpirit()));
	}
}
