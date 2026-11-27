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

	// Sent to the hero's ASC to run ONE granted skill (M6): TriggerAbilityFromGameplayEvent picks the spec.
	// Payload: TargetData = targets, EventMagnitude = aim multiplier, InstigatorTags = AimGrade.*.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Action_Skill);

	// SetByCaller magnitudes for skills and accessories (M6).
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Heal);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BuffMagnitude);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_MaxHealth);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Attack);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Defense);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Speed);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Luck);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_MaxSpirit);

	// SetByCaller magnitudes on damage effects.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_DamageMultiplier); // aim-ring grade, crit (M4)
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Critical);         // 1 = this hit was a crit
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_FlatDamage);       // set = deal exactly this much (deflected shots)

	// Aim-ring grade of a player attack (M4). Sent in the attack event's InstigatorTags so the ability
	// can pick the matching hit feel (hitstop, shake). No tag = no ring (enemies).
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Perfect);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Good);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AimGrade_Miss);

	// Reaction windows (M5). A window's TYPE is a Reaction.* tag; a new type (dodge, jump, QTE) is a
	// new tag + a USGReactionHandler subclass that claims it. Nothing else changes.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reaction);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reaction_Parry);

	// Sent by USGReactionWindowNotifyState to the ATTACKER's ASC when a window opens / closes.
	// Payload: OptionalObject = the notify (type, hit id, damage scale), EventMagnitude = window length.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Reaction);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Reaction_WindowOpen);
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Reaction_WindowClose);

	// Sent by USGProjectileNotify to the attacker's ASC: fire a projectile now (payload OptionalObject = the notify).
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack_FireProjectile);

	// SetByCaller magnitude on the Spirit gain effect.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_SpiritGain);

	// Unit states.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	// Every hit of the last incoming attack was defended: the unit's next turn has two actions.
	TESTINGTBRPGDESIGNS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_PerfectDefense);
}
