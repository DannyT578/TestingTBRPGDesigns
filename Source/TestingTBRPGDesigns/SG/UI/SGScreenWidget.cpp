#include "SG/UI/SGScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

namespace
{
	const FLinearColor TitleColor(1.0f, 0.78f, 0.38f);    // candle gold
	const FLinearColor SubtitleColor(0.62f, 0.85f, 0.72f); // jade
	const FLinearColor MenuColor(0.95f, 0.90f, 0.78f);
	const FLinearColor FooterColor(0.6f, 0.6f, 0.6f);
}

TSharedRef<SWidget> USGScreenWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		// The veil: a full-screen tinted image added FIRST, so everything after it draws on top.
		// (Painting it in NativePaint put it over the children, which dimmed the text.)
		UImage* Veil = WidgetTree->ConstructWidget<UImage>();
		Veil->SetColorAndOpacity(VeilColor);
		UCanvasPanelSlot* VeilSlot = Root->AddChildToCanvas(Veil);
		VeilSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		VeilSlot->SetOffsets(FMargin(0.0f));
		TitleText = MakeText(72, 0.28f, TitleColor);
		SubtitleText = MakeText(22, 0.40f, SubtitleColor);
		MenuText = MakeText(30, 0.56f, MenuColor);
		FooterText = MakeText(16, 0.90f, FooterColor);
		Refresh();
	}
	return Super::RebuildWidget();
}

UTextBlock* USGScreenWidget::MakeText(int32 Size, float Y, const FLinearColor& Color)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetJustification(ETextJustify::Center);
	Text->SetShadowOffset(FVector2D(2.0, 2.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(Text);
	CanvasSlot->SetAnchors(FAnchors(0.5f, Y));
	CanvasSlot->SetAlignment(FVector2D(0.5, 0.5));
	CanvasSlot->SetAutoSize(true);
	return Text;
}

void USGScreenWidget::Setup(const FText& InTitle, const FText& InSubtitle, const TArray<FText>& InEntries, const FText& InFooter)
{
	Title = InTitle;
	Subtitle = InSubtitle;
	Entries = InEntries;
	Footer = InFooter;
	Selected = 0;
	Refresh();
}

void USGScreenWidget::SetSelected(int32 Index)
{
	Selected = Entries.Num() > 0 ? (Index % Entries.Num() + Entries.Num()) % Entries.Num() : 0;
	Refresh();
}

void USGScreenWidget::Refresh()
{
	if (!TitleText)
	{
		return; // not built yet; RebuildWidget calls Refresh
	}
	TitleText->SetText(Title);
	SubtitleText->SetText(Subtitle);
	FooterText->SetText(Footer);
	FString Menu;
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		Menu += FString::Printf(TEXT("%s%s%s\n"), Index == Selected ? TEXT(">  ") : TEXT("   "), *Entries[Index].ToString(),
			Index == Selected ? TEXT("  <") : TEXT("   "));
	}
	MenuText->SetText(FText::FromString(Menu.TrimEnd()));
}
