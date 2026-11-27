#include "SG/Progression/SGAccessoryDefinition.h"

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
