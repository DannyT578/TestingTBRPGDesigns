#pragma once

#include "NativeGameplayTags.h"

/**
 * Gameplay tags used by C++. Declared natively (not only in the editor's tag list) so code can use
 * them without string lookups and a typo is a compile error. They still appear in the editor's tag
 * picker like any other tag.
 */
namespace SGTags
{
	// Sent to a unit's ASC to trigger its attack ability. Payload.Target = who is attacked.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Action_Attack);

	// SetByCaller magnitudes on damage effects.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_DamageMultiplier); // aim-ring grade, crit (M4)
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Critical);         // 1 = this hit was a crit

	// Aim-ring grade of a player attack (M4). Sent in the attack event's InstigatorTags so the ability
	// can pick the matching hit feel (hitstop, shake). No tag = no ring (enemies).
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Perfect);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Good);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Miss);

	// Unit states.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
}
