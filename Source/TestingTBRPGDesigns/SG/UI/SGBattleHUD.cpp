#include "SG/UI/SGBattleHUD.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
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

	// Greybox ring look. The guide bands hint where to release without giving the timing away.
	const FLinearColor RingShadow(0.0f, 0.0f, 0.0f, 0.55f);
	const FLinearColor InnerRingColor(0.95f, 0.90f, 0.78f, 0.95f);
	const FLinearColor OuterRingColor(1.0f, 1.0f, 1.0f, 0.9f);
	const FLinearColor GoodBandColor(0.35f, 0.85f, 0.65f, 0.25f);
	const FLinearColor PerfectBandColor(1.0f, 0.82f, 0.25f, 0.45f);
	constexpr int32 CircleSegments = 72;
	constexpr float MarkerBobHeight = 7.0f; // Slate units
	constexpr float MarkerBobSpeed = 4.0f;  // radians per second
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

void USGBattleHUD::SetTargetActor(AActor* Target)
{
	TargetActor = Target;
}

void USGBattleHUD::SetAimRing(const FSGAimRingView& View)
{
	AimView = View;
	if (View.bNewGrade)
	{
		PopupLabel = View.GradeLabel;
		PopupColor = View.GradeColor;
		// Above the ring: anchored where the ring was when scored (the target may be cleared, or the
		// beast may leap in front of it, while the label is still fading).
		PopupPosition = RingPosition - FVector2D(0.0, View.InnerRadius + 70.0);
		PopupAge = 0.0f;
	}
}

bool USGBattleHUD::ProjectAboveHead(const AActor* Actor, FVector2D& OutPosition) const
{
	if (!Actor)
	{
		return false;
	}
	float HalfHeight = 90.0f;
	if (const ACharacter* Character = Cast<ACharacter>(Actor))
	{
		HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	return UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),
		Actor->GetActorLocation() + FVector(0.0, 0.0, HalfHeight + MarkerHeightOffset), OutPosition, false);
}

void USGBattleHUD::ShowPopup(const FText& Label, const FLinearColor& Color, AActor* Over)
{
	FVector2D At;
	if (!ProjectAboveHead(Over, At))
	{
		return;
	}
	PopupLabel = Label;
	PopupColor = Color;
	PopupPosition = At - FVector2D(0.0, 30.0);
	PopupAge = 0.0f;
}

void USGBattleHUD::SetReactionCue(AActor* Defender)
{
	if (Defender != CueActor.Get())
	{
		CueAge = 0.0f;
	}
	CueActor = Defender;
}

void USGBattleHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	HudTime += InDeltaTime;
	if (PopupAge >= 0.0f)
	{
		PopupAge += InDeltaTime;
		if (PopupAge > GradePopupSeconds)
		{
			PopupAge = -1.0f;
		}
	}

	CueAge += InDeltaTime;
	bCueOnScreen = ProjectAboveHead(CueActor.Get(), CuePosition);

	// Projected here, not in NativePaint: paint is const and the camera sways, so redo it every tick.
	bTargetOnScreen = false;
	const AActor* Target = TargetActor.Get();
	if (!Target)
	{
		return;
	}
	float HalfHeight = 90.0f;
	if (const ACharacter* Character = Cast<ACharacter>(Target))
	{
		HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	const FVector Center = Target->GetActorLocation();
	// "WidgetPosition" = already divided by the DPI scale, so it is in this full-screen widget's units.
	const bool bHead = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),
		Center + FVector(0.0, 0.0, HalfHeight + MarkerHeightOffset), MarkerPosition, false);
	const bool bBody = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), Center, RingPosition, false);
	bTargetOnScreen = bHead && bBody;
}

void USGBattleHUD::DrawCircle(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2D& Center,
	float Radius, const FLinearColor& Color, float Thickness) const
{
	if (Radius <= 1.0f)
	{
		return;
	}
	TArray<FVector2D> Points;
	Points.Reserve(CircleSegments + 1);
	for (int32 Index = 0; Index <= CircleSegments; ++Index)
	{
		const float Angle = 2.0f * UE_PI * Index / CircleSegments;
		Points.Add(Center + Radius * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
	}
	FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
}

int32 USGBattleHUD::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	++Layer;

	// ---- Target chevron: a "V" bobbing over the enemy's head, with a dark outline for contrast. ----
	if (bTargetOnScreen && !AimView.bVisible)
	{
		const FVector2D Tip = MarkerPosition + FVector2D(0.0, MarkerBobHeight * FMath::Sin(HudTime * MarkerBobSpeed));
		const TArray<FVector2D> Chevron = { Tip + FVector2D(-16.0, -20.0), Tip, Tip + FVector2D(16.0, -20.0) };
		FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Chevron,
			ESlateDrawEffect::None, RingShadow, true, 10.0f);
		FSlateDrawElement::MakeLines(OutDrawElements, Layer + 1, AllottedGeometry.ToPaintGeometry(), Chevron,
			ESlateDrawEffect::None, MarkerColor, true, 5.0f);
	}

	// ---- Aim ring around the target's body. ----
	const float R = AimView.InnerRadius;
	if (bTargetOnScreen && AimView.bVisible)
	{
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R * (1.0f + AimView.GoodBand), GoodBandColor, 2.0f);
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R * (1.0f - AimView.GoodBand), GoodBandColor, 2.0f);
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R * (1.0f + AimView.PerfectBand), PerfectBandColor, 2.0f);
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R * (1.0f - AimView.PerfectBand), PerfectBandColor, 2.0f);
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R, RingShadow, 8.0f);
		DrawCircle(OutDrawElements, Layer + 1, AllottedGeometry, RingPosition, R, InnerRingColor, 4.0f);

		// The outer ring pulses while it waits for the press, then closes steadily.
		const float Pulse = AimView.bClosing ? 1.0f : 0.6f + 0.4f * FMath::Sin(HudTime * 6.0f);
		const FLinearColor Outer(OuterRingColor.R, OuterRingColor.G, OuterRingColor.B, OuterRingColor.A * Pulse);
		DrawCircle(OutDrawElements, Layer, AllottedGeometry, RingPosition, R * AimView.OuterScale, RingShadow, 7.0f);
		DrawCircle(OutDrawElements, Layer + 1, AllottedGeometry, RingPosition, R * AimView.OuterScale, Outer, 3.0f);

		if (AimView.NumSteps > 1)
		{
			const FText StepText = FText::FromString(FString::Printf(TEXT("%d / %d"), AimView.Step + 1, AimView.NumSteps));
			FSlateDrawElement::MakeText(OutDrawElements, Layer + 1,
				AllottedGeometry.ToPaintGeometry(FVector2f(80.0f, 30.0f), FSlateLayoutTransform(FVector2f(RingPosition + FVector2D(-20.0, R + 14.0)))),
				StepText, FCoreStyle::GetDefaultFontStyle("Bold", 16), ESlateDrawEffect::None, InnerRingColor);
		}
	}

	// ---- Reaction-window cue: a diamond that snaps in big and shrinks (reads as "NOW"). ----
	if (bCueOnScreen)
	{
		const float Size = 14.0f + 16.0f * FMath::Exp(-CueAge * 10.0f);
		const FVector2D C = CuePosition - FVector2D(0.0, 10.0);
		const TArray<FVector2D> Diamond = { C + FVector2D(0.0, -Size), C + FVector2D(Size, 0.0), C + FVector2D(0.0, Size),
			C + FVector2D(-Size, 0.0), C + FVector2D(0.0, -Size) };
		FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Diamond,
			ESlateDrawEffect::None, RingShadow, true, 9.0f);
		FSlateDrawElement::MakeLines(OutDrawElements, Layer + 1, AllottedGeometry.ToPaintGeometry(), Diamond,
			ESlateDrawEffect::None, ReactionCueColor, true, 4.0f);
	}

	// ---- Grade pop-up: rises and fades over GradePopupSeconds. ----
	if (PopupAge >= 0.0f)
	{
		const float T = PopupAge / GradePopupSeconds;
		const float Alpha = 1.0f - T * T;
		const FVector2D At = PopupPosition + FVector2D(-70.0, -30.0 * T);
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 34);
		const FVector2f Size(300.0f, 60.0f);
		FSlateDrawElement::MakeText(OutDrawElements, Layer + 1,
			AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2f(At + ShadowOffset))),
			PopupLabel, Font, ESlateDrawEffect::None, FLinearColor(0.0f, 0.0f, 0.0f, Alpha * 0.85f));
		FSlateDrawElement::MakeText(OutDrawElements, Layer + 2,
			AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(FVector2f(At))),
			PopupLabel, Font, ESlateDrawEffect::None, FLinearColor(PopupColor.R, PopupColor.G, PopupColor.B, Alpha));
	}
	return Layer + 2;
}
