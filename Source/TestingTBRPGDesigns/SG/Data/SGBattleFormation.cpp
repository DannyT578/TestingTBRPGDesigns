#include "SG/Data/SGBattleFormation.h"

#include "SG/Data/SGEnemyDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "SGBattleFormation"

namespace
{
	FString DescribeSlot(const FSGFormationSlot& Slot)
	{
		const FString Name = Slot.Enemy ? Slot.Enemy->DisplayName.ToString() : TEXT("<missing enemy>");
		return FString::Printf(TEXT("%s Lv%d"), *Name, Slot.Level);
	}
}

FString USGBattleFormation::Describe() const
{
	TArray<FString> Parts;
	for (const FSGFormationSlot& Slot : Enemies)
	{
		Parts.Add(DescribeSlot(Slot));
	}
	if (bHasBoss)
	{
		Parts.Add(FString::Printf(TEXT("BOSS %s"), *DescribeSlot(Boss)));
	}
	return FString::Printf(TEXT("%s: %s"), *DisplayName.ToString(), *FString::Join(Parts, TEXT(", ")));
}

#if WITH_EDITOR
EDataValidationResult USGBattleFormation::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (Enemies.Num() == 0 && !bHasBoss)
	{
		Context.AddError(LOCTEXT("Empty", "Formation has no enemies and no boss."));
		Result = EDataValidationResult::Invalid;
	}
	if (Enemies.Num() > MaxRegularEnemies)
	{
		Context.AddError(FText::Format(LOCTEXT("TooMany", "Formation has {0} enemies; the limit is {1} (+ boss)."),
			Enemies.Num(), MaxRegularEnemies));
		Result = EDataValidationResult::Invalid;
	}

	TSet<int32> UsedSlots;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FSGFormationSlot& Slot = Enemies[Index];
		if (!Slot.Enemy)
		{
			Context.AddError(FText::Format(LOCTEXT("NoEnemy", "Enemies[{0}] has no Enemy definition."), Index));
			Result = EDataValidationResult::Invalid;
		}
		if (Slot.ArenaSlot >= MaxRegularEnemies)
		{
			// Arenas have exactly MaxRegularEnemies enemy positions (0..7).
			Context.AddError(FText::Format(LOCTEXT("SlotRange", "Enemies[{0}] uses ArenaSlot {1}; valid slots are 0-{2}."),
				Index, Slot.ArenaSlot, MaxRegularEnemies - 1));
			Result = EDataValidationResult::Invalid;
		}
		bool bAlreadyUsed = false;
		UsedSlots.Add(Slot.ArenaSlot, &bAlreadyUsed);
		if (bAlreadyUsed)
		{
			// Two enemies on one arena position would spawn inside each other.
			Context.AddError(FText::Format(LOCTEXT("DupSlot", "Enemies[{0}] reuses ArenaSlot {1}."), Index, Slot.ArenaSlot));
			Result = EDataValidationResult::Invalid;
		}
	}
	if (bHasBoss && !Boss.Enemy)
	{
		Context.AddError(LOCTEXT("NoBoss", "bHasBoss is set but Boss has no Enemy definition."));
		Result = EDataValidationResult::Invalid;
	}

	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
