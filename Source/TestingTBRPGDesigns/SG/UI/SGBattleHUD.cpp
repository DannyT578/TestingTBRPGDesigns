#include "SG/UI/SGBattleHUD.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

namespace
{
	// Greybox palette: warm candlelight text on the dark stage, jade for Spirit (Bible tone).
	const FLinearColor TextColor(0.95f, 0.90f, 0.78f);
	const FLinearColor HealthColor(0.75f, 0.15f, 0.12f);
	const FLinearColor SpiritColor(0.20f, 0.75f, 0.55f);
	const FVector2D ShadowOffset(2.0, 2.0);
}

TSharedRef<SWidget> USGBattleHUD::RebuildWidget()
{
	// A native UUserWidget has an empty WidgetTree; build the layout the first time Slate asks for it.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
	return Super::RebuildWidget();
}

UTextBlock* USGBattleHUD::MakeText(int32 FontSize, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(TextColor));
	Text->SetShadowOffset(ShadowOffset);
	Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));

	// "CanvasSlot", not "Slot": UWidget already has a member called Slot.
	UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Text);
	CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
	CanvasSlot->SetAlignment(Alignment);
	CanvasSlot->SetPosition(Offset);
	CanvasSlot->SetAutoSize(true);
	return Text;
}

void USGBattleHUD::BuildLayout()
{
	Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	TurnOrderText = MakeText(20, FVector2D(0.5, 0.0), FVector2D(0.5, 0.0), FVector2D(0.0, 24.0));
	MessageText   = MakeText(28, FVector2D(0.5, 0.0), FVector2D(0.5, 0.0), FVector2D(0.0, 64.0));
	HeroText      = MakeText(22, FVector2D(0.0, 1.0), FVector2D(0.0, 1.0), FVector2D(40.0, -96.0));
	EnemyText     = MakeText(20, FVector2D(1.0, 0.0), FVector2D(1.0, 0.0), FVector2D(-40.0, 140.0));
	MenuText      = MakeText(24, FVector2D(0.5, 1.0), FVector2D(0.5, 1.0), FVector2D(0.0, -48.0));

	auto MakeBar = [this](const FLinearColor& Color, float OffsetY)
	{
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
		Bar->SetFillColorAndOpacity(Color);
		Bar->SetPercent(1.0f);
		UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Bar);
		CanvasSlot->SetAnchors(FAnchors(0.0, 1.0));
		CanvasSlot->SetAlignment(FVector2D(0.0, 1.0));
		CanvasSlot->SetPosition(FVector2D(40.0, OffsetY));
		CanvasSlot->SetSize(FVector2D(320.0, 14.0));
		return Bar;
	};
	HeroHealthBar = MakeBar(HealthColor, -64.0f);
	HeroSpiritBar = MakeBar(SpiritColor, -40.0f);
}

void USGBattleHUD::SetTurnOrder(const FText& Text)
{
	if (TurnOrderText) { TurnOrderText->SetText(Text); }
}

void USGBattleHUD::SetMessage(const FText& Text)
{
	if (MessageText) { MessageText->SetText(Text); }
}

void USGBattleHUD::SetHeroStatus(const FText& Name, float Health, float MaxHealth, float Spirit, float MaxSpirit)
{
	if (HeroText)
	{
		HeroText->SetText(FText::Format(NSLOCTEXT("SG", "HeroStatus", "{0}   HP {1}/{2}   SR {3}/{4}"),
			Name, FText::AsNumber(FMath::RoundToInt(Health)), FText::AsNumber(FMath::RoundToInt(MaxHealth)),
			FText::AsNumber(FMath::RoundToInt(Spirit)), FText::AsNumber(FMath::RoundToInt(MaxSpirit))));
	}
	if (HeroHealthBar) { HeroHealthBar->SetPercent(MaxHealth > 0.0f ? Health / MaxHealth : 0.0f); }
	if (HeroSpiritBar) { HeroSpiritBar->SetPercent(MaxSpirit > 0.0f ? Spirit / MaxSpirit : 0.0f); }
}

void USGBattleHUD::SetEnemyList(const FText& Text)
{
	if (EnemyText) { EnemyText->SetText(Text); }
}

void USGBattleHUD::SetMenu(const FText& Title, const TArray<FSGMenuEntry>& Entries, int32 SelectedIndex)
{
	if (!MenuText)
	{
		return;
	}
	if (Entries.Num() == 0)
	{
		MenuText->SetText(FText::GetEmpty());
		return;
	}

	FString Lines = Title.ToString() + TEXT("\n");
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const FSGMenuEntry& Entry = Entries[Index];
		const TCHAR* Marker = Index == SelectedIndex ? TEXT(">  ") : TEXT("    ");
		Lines += FString::Printf(TEXT("%s%s%s\n"), Marker, *Entry.Label.ToString(), Entry.bEnabled ? TEXT("") : TEXT("   (locked)"));
	}
	MenuText->SetText(FText::FromString(Lines.TrimEnd()));
}
