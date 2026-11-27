#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SGScreenWidget.generated.h"

class UTextBlock;

/**
 * A full-screen menu card (M8): the title screen and the end screen. A dark veil over the world, a big
 * title, a subtitle, a vertical menu and a footer hint. It only DISPLAYS; ASGPlayerController owns the
 * choice (menu mode routes Confirm / Navigate to it).
 *
 * C++-built like the battle HUD so it works without a WBP; a styled WBP subclass can replace it later.
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FText& Title, const FText& Subtitle, const TArray<FText>& Entries, const FText& Footer);
	void SetSelected(int32 Index);
	int32 GetNumEntries() const { return Entries.Num(); }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditDefaultsOnly, Category = "Screen")
	FLinearColor VeilColor = FLinearColor(0.01f, 0.012f, 0.02f, 0.82f);

private:
	void Refresh();
	UTextBlock* MakeText(int32 Size, float Y, const FLinearColor& Color);

	UPROPERTY() TObjectPtr<UTextBlock> TitleText;
	UPROPERTY() TObjectPtr<UTextBlock> SubtitleText;
	UPROPERTY() TObjectPtr<UTextBlock> MenuText;
	UPROPERTY() TObjectPtr<UTextBlock> FooterText;

	FText Title;
	FText Subtitle;
	FText Footer;
	TArray<FText> Entries;
	int32 Selected = 0;
};
