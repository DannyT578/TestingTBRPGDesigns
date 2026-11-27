#include "SG/Core/SGGameplayTags.h"

namespace SGTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Action_Attack, "Event.Action.Attack", "Triggers a unit's attack ability; payload Target = victim.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_DamageMultiplier, "Data.DamageMultiplier", "SetByCaller: multiplies damage (crit, aim-ring grade).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Critical, "Data.Critical", "SetByCaller: 1 when the hit was a critical.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Perfect, "AimGrade.Perfect", "The attack's aim ring was timed perfectly.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Good, "AimGrade.Good", "The attack's aim ring was timed well.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Miss, "AimGrade.Miss", "The attack's aim ring was missed (weak hit).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "The unit has 0 HP and takes no more turns.");
}
