#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SGToastWidget.generated.h"

class UTextBlock;

/**
 * A one-line notice near the top of the screen that fades out (M6): "Saint's Medal found and equipped".
 * Exploration has no HUD, so pickups and other world events announce themselves here.
 * Built in C++ like the battle HUD (no WBP needed).
 */
UCLASS()
class TESTINGTBRPGDESIGNS_API USGToastWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Show(const FText& Message, float Seconds);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY() TObjectPtr<UTextBlock> Text;
	float Remaining = 0.0f;
	float Duration = 1.0f;
};
