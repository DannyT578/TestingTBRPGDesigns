#include "SG/UI/SGToastWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> USGToastWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		Text = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = 26;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.86f, 0.55f)));
		Text->SetShadowOffset(FVector2D(2.0, 2.0));
		Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Text);
		CanvasSlot->SetAnchors(FAnchors(0.5, 0.0));
		CanvasSlot->SetAlignment(FVector2D(0.5, 0.0));
		CanvasSlot->SetPosition(FVector2D(0.0, 120.0));
		CanvasSlot->SetAutoSize(true);
	}
	return Super::RebuildWidget();
}

void USGToastWidget::Show(const FText& Message, float Seconds)
{
	if (Text)
	{
		Text->SetText(Message);
	}
	Duration = FMath::Max(Seconds, 0.1f);
	Remaining = Duration;
	SetRenderOpacity(1.0f);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USGToastWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Remaining <= 0.0f)
	{
		return;
	}
	Remaining -= InDeltaTime;
	// Full for most of its life, fading over the last 0.6 s.
	SetRenderOpacity(FMath::Clamp(Remaining / 0.6f, 0.0f, 1.0f));
	if (Remaining <= 0.0f)
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
}
