#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SGHubWidget.generated.h"

class ASGHeroCharacter;
class UTextBlock;

/**
 * The Tab menu (post-slice): Skills, Inventory, Accessories and Settings, opened while exploring.
 *
 * - Skills: every skill (learned or not). Confirm puts a learned Beast Skill in or out of the battle menu,
 *   which holds MaxActiveBeastSkills at a time.
 * - Inventory: everything owned. Confirm wears or takes off the highlighted accessory.
 * - Accessories: the hero's and the Rougarou's three slots each. Confirm opens a picker for that slot.
 * - Settings: gameplay, assists, feel, controls, audio, display. Confirm toggles a switch or starts
 *   editing a value (Left / Right change it, Confirm or Cancel is done). Saved at once.
 *
 * Input (from ASGPlayerController, menu mode): Left / Right switch tabs, Up / Down move, Confirm acts,
 * Cancel backs out (closing the menu from the top level). Swapping here is free; in battle it costs turns.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGHubWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Open(ASGHeroCharacter* InHero);

	void Navigate(const FVector2D& Direction);
	void Confirm();
	/** Returns false when already at the top level (the caller closes the menu). */
	bool Back();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	enum class ETab : uint8 { Skills, Inventory, Accessories, Settings, Count };

	/** One line of the left list. Headers are skipped by the cursor. */
	struct FRow
	{
		FString Label;
		FString Value;   // right-aligned part (settings value, slot, state)
		FString Detail;  // the right panel while highlighted
		bool bHeader = false;
		TFunction<void()> OnConfirm;       // null = nothing to do
		TFunction<void(int32)> OnAdjust;   // settings with a value: Left/Right while editing
	};

	void Refresh();
	TArray<FRow> BuildRows();
	void BuildSkillRows(TArray<FRow>& Rows);
	void BuildInventoryRows(TArray<FRow>& Rows);
	void BuildAccessoryRows(TArray<FRow>& Rows);
	void BuildSettingsRows(TArray<FRow>& Rows);
	void MoveCursor(int32 Step);
	void SetStatus(const FString& Message);

	// Accessory slot picker: the options for PickerSlot, the cursor in it.
	void OpenPicker(uint8 InSlot);
	TArray<const class USGAccessoryDefinition*> PickerOptions() const;

	UTextBlock* MakeText(int32 Size, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset,
		const FLinearColor& Color, float WrapWidth = 0.0f);

	TWeakObjectPtr<ASGHeroCharacter> Hero;
	ETab Tab = ETab::Skills;
	int32 RowIndex = 0;
	bool bEditing = false;   // a settings value is being changed
	bool bPicking = false;   // the accessory picker is open
	uint8 PickerSlot = 0;
	int32 PickerIndex = 0;
	FString Status;          // last result ("Menu full: take one out first")
	TArray<FRow> Rows;

	UPROPERTY() TArray<TObjectPtr<UTextBlock>> TabTexts;
	UPROPERTY() TObjectPtr<UTextBlock> HeaderText;
	UPROPERTY() TObjectPtr<UTextBlock> ListText;
	UPROPERTY() TObjectPtr<UTextBlock> ValueText;
	UPROPERTY() TObjectPtr<UTextBlock> DetailText;
	UPROPERTY() TObjectPtr<UTextBlock> StatusText;
	UPROPERTY() TObjectPtr<UTextBlock> FooterText;
};
