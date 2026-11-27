#include "SG/Progression/SGSkillDefinition.h"

#define LOCTEXT_NAMESPACE "SGSkill"

FText USGSkillDefinition::GetCategoryLabel(ESGSkillCategory InCategory)
{
	switch (InCategory)
	{
	case ESGSkillCategory::BeastSupport: return LOCTEXT("Support", "Support");
	case ESGSkillCategory::BeastDefend:  return LOCTEXT("Defend", "Defend");
	case ESGSkillCategory::BeastAttack:  return LOCTEXT("Attack", "Attack");
	default:                             return LOCTEXT("Spirit", "Spirit");
	}
}

FText USGSkillDefinition::GetMenuLabel() const
{
	const FText Cost = SpiritCost > 0.0f
		? FText::Format(LOCTEXT("Cost", "  ({0} SR)"), FText::AsNumber(FMath::RoundToInt(SpiritCost)))
		: FText::GetEmpty();
	if (IsSpiritSpecial())
	{
		return FText::Format(LOCTEXT("SpecialLabel", "{0}{1}"), DisplayName, Cost);
	}
	return FText::Format(LOCTEXT("BeastLabel", "[{0}] {1}{2}"), GetCategoryLabel(Category), DisplayName, Cost);
}

#undef LOCTEXT_NAMESPACE
