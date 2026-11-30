#include "SG/Progression/SGAccessoryDefinition.h"

#include "SG/Core/SGBattleSettings.h"

#define LOCTEXT_NAMESPACE "SGAccessory"

int32 USGAccessoryDefinition::GetBattleSwapTurns() const
{
	if (BattleSwapTurns > 0)
	{
		return BattleSwapTurns;
	}
	const USGBattleSettings* Settings = GetDefault<USGBattleSettings>();
	return FMath::Max(IsBeastSlot() ? Settings->BeastSwapTurns : Settings->HeroSwapTurns, 1);
}

FText USGAccessoryDefinition::GetSlotLabel(ESGAccessorySlot InSlot)
{
	switch (InSlot)
	{
	case ESGAccessorySlot::HeroPiercing: return LOCTEXT("Piercing", "Piercing");
	case ESGAccessorySlot::HeroNecklace: return LOCTEXT("Necklace", "Necklace");
	case ESGAccessorySlot::HeroBracelet: return LOCTEXT("Bracelet", "Bracelet");
	case ESGAccessorySlot::BeastHorn:    return LOCTEXT("HornRing", "Horn Ring");
	case ESGAccessorySlot::BeastCollar:  return LOCTEXT("Collar", "Collar");
	default:                             return LOCTEXT("SpineCharm", "Spine Charm");
	}
}

FText USGAccessoryDefinition::DescribeBonus() const
{
	FString Out;
	auto Add = [&Out](float Value, const TCHAR* Label)
	{
		if (!FMath::IsNearlyZero(Value))
		{
			Out += FString::Printf(TEXT("%s%+.0f %s"), Out.IsEmpty() ? TEXT("") : TEXT("  "), Value, Label);
		}
	};
	Add(StatBonus.MaxHealth, TEXT("HP"));
	Add(StatBonus.Attack, TEXT("ATK"));
	Add(StatBonus.Defense, TEXT("DEF"));
	Add(StatBonus.Speed, TEXT("SPD"));
	Add(StatBonus.Luck, TEXT("LCK"));
	Add(StatBonus.MaxSpirit, TEXT("SR"));
	return FText::FromString(Out);
}

#undef LOCTEXT_NAMESPACE
