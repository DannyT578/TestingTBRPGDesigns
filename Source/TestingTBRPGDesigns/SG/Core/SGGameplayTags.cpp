#include "SG/Core/SGGameplayTags.h"

namespace SGTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Action_Attack, "Event.Action.Attack", "Triggers a unit's attack ability; payload Target = victim.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Action_Skill, "Event.Action.Skill", "Runs one granted skill ability (payload: targets, aim result).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Heal, "Data.Heal", "SetByCaller: HP restored by a heal effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_BuffMagnitude, "Data.BuffMagnitude", "SetByCaller: amount added to the buffed stat.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_MaxHealth, "Data.Stat.MaxHealth", "SetByCaller: accessory bonus to MaxHealth.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_Attack, "Data.Stat.Attack", "SetByCaller: accessory bonus to Attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_Defense, "Data.Stat.Defense", "SetByCaller: accessory bonus to Defense.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_Speed, "Data.Stat.Speed", "SetByCaller: accessory bonus to Speed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_Luck, "Data.Stat.Luck", "SetByCaller: accessory bonus to Luck.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Stat_MaxSpirit, "Data.Stat.MaxSpirit", "SetByCaller: accessory bonus to MaxSpirit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_DamageMultiplier, "Data.DamageMultiplier", "SetByCaller: multiplies damage (crit, aim-ring grade).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Critical, "Data.Critical", "SetByCaller: 1 when the hit was a critical.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_FlatDamage, "Data.FlatDamage", "SetByCaller: exact damage, bypassing the Attack/Defense formula (deflected shots).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Perfect, "AimGrade.Perfect", "The attack's aim ring was timed perfectly.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Good, "AimGrade.Good", "The attack's aim ring was timed well.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AimGrade_Miss, "AimGrade.Miss", "The attack's aim ring was missed (weak hit).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Reaction, "Reaction", "Parent of all reaction-window types.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Reaction_Parry, "Reaction.Parry", "Reaction window answered by the Parry button; success negates the hit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Reaction, "Event.Reaction", "Parent of reaction-window events.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Reaction_WindowOpen, "Event.Reaction.WindowOpen", "A reaction window on the attacker's montage opened.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Reaction_WindowClose, "Event.Reaction.WindowClose", "A reaction window closed: the hit resolves now.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Attack_FireProjectile, "Event.Attack.FireProjectile", "A projectile notify fired: the attack ability spawns the projectile.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_SpiritGain, "Data.SpiritGain", "SetByCaller: Spirit added by the Spirit gain effect.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "The unit has 0 HP and takes no more turns.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_PerfectDefense, "State.PerfectDefense", "Defended every hit of the last attack: next turn has two actions.");
}
