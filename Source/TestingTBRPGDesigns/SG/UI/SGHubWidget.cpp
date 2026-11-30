#include "SG/UI/SGHubWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "SG/Abilities/SGAttributeSet.h"
#include "SG/Beasts/SGBeastActor.h"
#include "SG/Characters/SGHeroCharacter.h"
#include "SG/Core/SGBattleSettings.h"
#include "SG/Core/SGLog.h"
#include "SG/Core/SGUserSettings.h"
#include "SG/Progression/SGAccessoryDefinition.h"
#include "SG/Progression/SGHeroProgression.h"
#include "SG/Progression/SGSkillDefinition.h"

#define LOCTEXT_NAMESPACE "SGHub"

namespace
{
	const FLinearColor VeilColor(0.01f, 0.012f, 0.02f, 0.88f);
	const FLinearColor TitleColor(1.0f, 0.78f, 0.38f);    // candle gold
	const FLinearColor DimColor(0.55f, 0.55f, 0.55f);
	const FLinearColor TextColor(0.95f, 0.90f, 0.78f);
	const FLinearColor JadeColor(0.62f, 0.85f, 0.72f);

	const TCHAR* TabNames[] = { TEXT("SKILLS"), TEXT("INVENTORY"), TEXT("ACCESSORIES"), TEXT("SETTINGS") };

	FString OnOff(bool bValue) { return bValue ? TEXT("On") : TEXT("Off"); }

	UGameUserSettings* GetDisplaySettings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	void ApplyDisplay(UGameUserSettings* Display)
	{
		Display->ApplyNonResolutionSettings();
		// In the editor, window mode changes would resize the editor's PIE window: only apply them in a build.
		if (!GIsEditor)
		{
			Display->ApplyResolutionSettings(false);
		}
		Display->SaveSettings();
	}

	FString SkillDetail(const USGSkillDefinition* Skill)
	{
		FString Effect;
		switch (Skill->Effect)
		{
		case ESGSkillEffect::Damage:
			Effect = FString::Printf(TEXT("Damage x%.1f%s"), Skill->DamageMultiplier,
				Skill->Targeting == ESGSkillTargeting::AllEnemies ? TEXT(" to every enemy") : TEXT(" to one enemy"));
			break;
		case ESGSkillEffect::Heal:
			Effect = FString::Printf(TEXT("Heals %.0f%% of max HP"), Skill->HealFraction * 100.0f);
			break;
		case ESGSkillEffect::Buff:
		{
			static const TCHAR* Stats[] = { TEXT("ATK"), TEXT("DEF"), TEXT("SPD") };
			Effect = FString::Printf(TEXT("+%.0f %s for %d turns"), Skill->BuffAmount, Stats[(int32)Skill->BuffStat],
				FMath::Min(Skill->BuffTurns, GetDefault<USGBattleSettings>()->MaxBuffTurns));
			break;
		}
		}
		return FString::Printf(TEXT("%s\n\n%s\n\nCost: %s\nLearned at Lv%d"), *Skill->DisplayName.ToString(), *Skill->Description.ToString(),
			Skill->SpiritCost > 0.0f ? *FString::Printf(TEXT("%.0f Spirit"), Skill->SpiritCost) : TEXT("free"), Skill->UnlockLevel)
			+ TEXT("\n") + Effect;
	}
}

// =============================================================================================
// Layout
// =============================================================================================

TSharedRef<SWidget> USGHubWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		UImage* Veil = WidgetTree->ConstructWidget<UImage>(); // first, so the text draws over it
		Veil->SetColorAndOpacity(VeilColor);
		UCanvasPanelSlot* VeilSlot = Root->AddChildToCanvas(Veil);
		VeilSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		VeilSlot->SetOffsets(FMargin(0.0f));

		for (int32 Index = 0; Index < (int32)ETab::Count; ++Index)
		{
			TabTexts.Add(MakeText(26, FVector2D(0.2 + 0.2 * Index, 0.07), FVector2D(0.5, 0.5), FVector2D::ZeroVector, DimColor));
		}
		HeaderText = MakeText(18, FVector2D(0.5, 0.13), FVector2D(0.5, 0.5), FVector2D::ZeroVector, JadeColor);
		ListText   = MakeText(20, FVector2D(0.08, 0.20), FVector2D(0.0, 0.0), FVector2D::ZeroVector, TextColor);
		ValueText  = MakeText(20, FVector2D(0.50, 0.20), FVector2D(1.0, 0.0), FVector2D::ZeroVector, JadeColor);
		DetailText = MakeText(20, FVector2D(0.56, 0.20), FVector2D(0.0, 0.0), FVector2D::ZeroVector, TextColor, 640.0f);
		StatusText = MakeText(20, FVector2D(0.5, 0.86), FVector2D(0.5, 0.5), FVector2D::ZeroVector, TitleColor);
		FooterText = MakeText(16, FVector2D(0.5, 0.93), FVector2D(0.5, 0.5), FVector2D::ZeroVector, DimColor);
		Refresh();
	}
	return Super::RebuildWidget();
}

UTextBlock* USGHubWidget::MakeText(int32 Size, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset,
	const FLinearColor& Color, float WrapWidth)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(FVector2D(2.0, 2.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));
	UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(Text);
	CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
	CanvasSlot->SetAlignment(Alignment);
	CanvasSlot->SetPosition(Offset);
	if (WrapWidth > 0.0f)
	{
		Text->SetAutoWrapText(true);
		CanvasSlot->SetAutoSize(false);
		CanvasSlot->SetSize(FVector2D(WrapWidth, 600.0f));
	}
	else
	{
		CanvasSlot->SetAutoSize(true);
	}
	return Text;
}

// =============================================================================================
// Input
// =============================================================================================

void USGHubWidget::Open(ASGHeroCharacter* InHero)
{
	Hero = InHero;
	bEditing = false;
	bPicking = false;
	Status.Reset();
	Rows = BuildRows();
	MoveCursor(0);
	Refresh();
}

void USGHubWidget::Navigate(const FVector2D& Direction)
{
	const int32 Vertical = Direction.Y > 0.5f ? -1 : (Direction.Y < -0.5f ? 1 : 0); // up = previous
	const int32 Horizontal = Direction.X > 0.5f ? 1 : (Direction.X < -0.5f ? -1 : 0);
	if (bPicking)
	{
		const int32 Count = PickerOptions().Num();
		PickerIndex = Count > 0 ? ((PickerIndex + Vertical) % Count + Count) % Count : 0;
	}
	else if (bEditing)
	{
		if (Horizontal != 0 && Rows.IsValidIndex(RowIndex) && Rows[RowIndex].OnAdjust)
		{
			Rows[RowIndex].OnAdjust(Horizontal);
		}
	}
	else if (Horizontal != 0)
	{
		const int32 Count = (int32)ETab::Count;
		Tab = (ETab)((((int32)Tab + Horizontal) % Count + Count) % Count);
		Status.Reset();
		Rows = BuildRows();
		RowIndex = 0;
		MoveCursor(0);
	}
	else if (Vertical != 0)
	{
		MoveCursor(Vertical);
	}
	Refresh();
}

void USGHubWidget::Confirm()
{
	if (bPicking)
	{
		ASGHeroCharacter* H = Hero.Get();
		const TArray<const USGAccessoryDefinition*> Options = PickerOptions();
		if (H && Options.IsValidIndex(PickerIndex))
		{
			if (const USGAccessoryDefinition* Choice = Options[PickerIndex])
			{
				H->Equip(Choice);
				SetStatus(FString::Printf(TEXT("Wearing %s"), *Choice->DisplayName.ToString()));
			}
			else
			{
				H->Unequip((ESGAccessorySlot)PickerSlot);
				SetStatus(TEXT("Slot emptied"));
			}
		}
		bPicking = false;
	}
	else if (bEditing)
	{
		bEditing = false;
	}
	else if (Rows.IsValidIndex(RowIndex) && Rows[RowIndex].OnConfirm)
	{
		Rows[RowIndex].OnConfirm();
	}
	Rows = BuildRows();
	Refresh();
}

bool USGHubWidget::Back()
{
	if (bPicking || bEditing)
	{
		bPicking = false;
		bEditing = false;
		Rows = BuildRows();
		Refresh();
		return true;
	}
	return false;
}

void USGHubWidget::MoveCursor(int32 Step)
{
	if (Rows.Num() == 0)
	{
		RowIndex = 0;
		return;
	}
	RowIndex = FMath::Clamp(RowIndex, 0, Rows.Num() - 1);
	const int32 Direction = Step >= 0 ? 1 : -1;
	int32 Moves = FMath::Abs(Step);
	// Step 0 = settle on the nearest selectable row at or after the cursor.
	int32 Guard = Rows.Num() * 2;
	if (Moves == 0)
	{
		while (Rows[RowIndex].bHeader && Guard-- > 0)
		{
			RowIndex = (RowIndex + 1) % Rows.Num();
		}
		return;
	}
	while (Moves-- > 0)
	{
		do
		{
			RowIndex = ((RowIndex + Direction) % Rows.Num() + Rows.Num()) % Rows.Num();
		}
		while (Rows[RowIndex].bHeader && Guard-- > 0);
	}
}

void USGHubWidget::SetStatus(const FString& Message)
{
	Status = Message;
	UE_LOG(LogSG, Log, TEXT("Menu: %s"), *Message);
}

// =============================================================================================
// Rows per tab
// =============================================================================================

TArray<USGHubWidget::FRow> USGHubWidget::BuildRows()
{
	TArray<FRow> Out;
	switch (Tab)
	{
	case ETab::Skills:      BuildSkillRows(Out); break;
	case ETab::Inventory:   BuildInventoryRows(Out); break;
	case ETab::Accessories: BuildAccessoryRows(Out); break;
	default:                BuildSettingsRows(Out); break;
	}
	return Out;
}

void USGHubWidget::BuildSkillRows(TArray<FRow>& Out)
{
	ASGHeroCharacter* H = Hero.Get();
	const USGHeroProgression* Progression = H ? H->GetProgression() : nullptr;
	if (!Progression)
	{
		return;
	}
	for (const bool bSpecials : { false, true })
	{
		FRow& Header = Out.AddDefaulted_GetRef();
		Header.bHeader = true;
		Header.Label = bSpecials ? TEXT("SPIRIT SPECIALS")
			: FString::Printf(TEXT("BEAST SKILLS  (battle menu %d / %d)"), H->GetLearnedSkills(false, true).Num(), H->GetMaxActiveBeastSkills());
		for (const USGSkillDefinition* Skill : Progression->Skills)
		{
			if (!Skill || Skill->IsSpiritSpecial() != bSpecials)
			{
				continue;
			}
			FRow& Row = Out.AddDefaulted_GetRef();
			const bool bLearned = H->GetSkillSpec(Skill).IsValid();
			Row.Label = FString::Printf(TEXT("%s  [%s]"), *Skill->DisplayName.ToString(), *USGSkillDefinition::GetCategoryLabel(Skill->Category).ToString());
			Row.Value = !bLearned ? FString::Printf(TEXT("Lv%d"), Skill->UnlockLevel) : (H->IsSkillActive(Skill) ? TEXT("In menu") : TEXT("Benched"));
			Row.Detail = SkillDetail(Skill) + (bLearned
				? (bSpecials ? TEXT("") : TEXT("\n\nConfirm: put in / take out of the battle menu"))
				: TEXT("\n\nNot learned yet"));
			if (bLearned && !bSpecials)
			{
				TWeakObjectPtr<ASGHeroCharacter> WeakHero = H;
				Row.OnConfirm = [this, WeakHero, Skill]()
				{
					ASGHeroCharacter* Owner = WeakHero.Get();
					if (!Owner)
					{
						return;
					}
					const bool bWant = !Owner->IsSkillActive(Skill);
					if (Owner->SetSkillActive(Skill, bWant))
					{
						SetStatus(FString::Printf(TEXT("%s %s"), *Skill->DisplayName.ToString(), bWant ? TEXT("is in the battle menu") : TEXT("is benched")));
					}
					else
					{
						SetStatus(FString::Printf(TEXT("The battle menu holds %d Beast Skills: bench one first"), Owner->GetMaxActiveBeastSkills()));
					}
				};
			}
		}
	}
}

void USGHubWidget::BuildInventoryRows(TArray<FRow>& Out)
{
	ASGHeroCharacter* H = Hero.Get();
	if (!H)
	{
		return;
	}
	const TArray<const USGAccessoryDefinition*> Owned = H->GetOwnedAccessories();
	FRow& Header = Out.AddDefaulted_GetRef();
	Header.bHeader = true;
	Header.Label = FString::Printf(TEXT("ACCESSORIES  (%d)"), Owned.Num());
	for (const USGAccessoryDefinition* Accessory : Owned)
	{
		FRow& Row = Out.AddDefaulted_GetRef();
		const bool bWorn = H->IsEquipped(Accessory);
		const FString Owner = Accessory->IsBeastSlot() ? TEXT("Rougarou") : TEXT("Hero");
		Row.Label = Accessory->DisplayName.ToString();
		Row.Value = bWorn ? FString::Printf(TEXT("worn (%s)"), *Owner) : TEXT("bag");
		const USGAccessoryDefinition* Current = H->GetEquipped(Accessory->Slot);
		Row.Detail = FString::Printf(TEXT("%s\n\n%s - %s\n%s\n\nIn battle (Gear): %d turn(s) to put on\n\n%s"),
			*Accessory->DisplayName.ToString(), *Owner, *USGAccessoryDefinition::GetSlotLabel(Accessory->Slot).ToString(),
			*Accessory->DescribeBonus().ToString(), Accessory->GetBattleSwapTurns(),
			bWorn ? TEXT("Confirm: take it off")
				: *FString::Printf(TEXT("Confirm: wear it (replaces %s)"), Current ? *Current->DisplayName.ToString() : TEXT("nothing")));
		TWeakObjectPtr<ASGHeroCharacter> WeakHero = H;
		Row.OnConfirm = [this, WeakHero, Accessory]()
		{
			ASGHeroCharacter* Owner = WeakHero.Get();
			if (!Owner)
			{
				return;
			}
			if (Owner->IsEquipped(Accessory))
			{
				Owner->Unequip(Accessory->Slot);
				SetStatus(FString::Printf(TEXT("Took off %s"), *Accessory->DisplayName.ToString()));
			}
			else
			{
				Owner->Equip(Accessory);
				SetStatus(FString::Printf(TEXT("Wearing %s"), *Accessory->DisplayName.ToString()));
			}
		};
	}
	FRow& Items = Out.AddDefaulted_GetRef();
	Items.bHeader = true;
	Items.Label = TEXT("ITEMS  (none yet - consumables come after the slice)");
}

void USGHubWidget::BuildAccessoryRows(TArray<FRow>& Out)
{
	ASGHeroCharacter* H = Hero.Get();
	if (!H)
	{
		return;
	}
	const FString BeastName = H->GetBeast() ? H->GetBeast()->GetBeastName().ToString() : TEXT("Rougarou");
	for (const bool bBeast : { false, true })
	{
		FRow& Header = Out.AddDefaulted_GetRef();
		Header.bHeader = true;
		Header.Label = bBeast ? BeastName.ToUpper() + TEXT("  (quick to swap in battle)") : TEXT("HERO");
		const ESGAccessorySlot First = bBeast ? ESGAccessorySlot::BeastHorn : ESGAccessorySlot::HeroPiercing;
		for (int32 Offset = 0; Offset < 3; ++Offset)
		{
			const ESGAccessorySlot SlotKind = (ESGAccessorySlot)((uint8)First + Offset);
			const USGAccessoryDefinition* Worn = H->GetEquipped(SlotKind);
			FRow& Row = Out.AddDefaulted_GetRef();
			Row.Label = USGAccessoryDefinition::GetSlotLabel(SlotKind).ToString();
			Row.Value = Worn ? Worn->DisplayName.ToString() : TEXT("(empty)");
			Row.Detail = Worn ? FString::Printf(TEXT("%s\n%s\n\nConfirm: choose what to wear here"), *Worn->DisplayName.ToString(),
				*Worn->DescribeBonus().ToString()) : TEXT("Nothing worn.\n\nConfirm: choose what to wear here");
			Row.OnConfirm = [this, SlotKind]() { OpenPicker((uint8)SlotKind); };
		}
	}
}

void USGHubWidget::OpenPicker(uint8 InSlot)
{
	bPicking = true;
	PickerSlot = InSlot;
	PickerIndex = 0;
	const TArray<const USGAccessoryDefinition*> Options = PickerOptions();
	const ASGHeroCharacter* H = Hero.Get();
	for (int32 Index = 0; H && Index < Options.Num(); ++Index)
	{
		if (Options[Index] && H->IsEquipped(Options[Index]))
		{
			PickerIndex = Index; // start on what's worn
		}
	}
}

TArray<const USGAccessoryDefinition*> USGHubWidget::PickerOptions() const
{
	TArray<const USGAccessoryDefinition*> Options;
	Options.Add(nullptr); // (empty)
	if (const ASGHeroCharacter* H = Hero.Get())
	{
		for (const USGAccessoryDefinition* Accessory : H->GetOwnedAccessories())
		{
			if (Accessory && (uint8)Accessory->Slot == PickerSlot)
			{
				Options.Add(Accessory);
			}
		}
	}
	return Options;
}

void USGHubWidget::BuildSettingsRows(TArray<FRow>& Out)
{
	USGUserSettings* Settings = USGUserSettings::Get(this);
	if (!Settings)
	{
		return;
	}
	FSGUserSettingsData& D = Settings->Edit();
	auto Header = [&Out](const TCHAR* Label)
	{
		FRow& Row = Out.AddDefaulted_GetRef();
		Row.bHeader = true;
		Row.Label = Label;
	};
	auto Toggle = [&Out, Settings](const TCHAR* Label, bool& Value, const TCHAR* Detail)
	{
		FRow& Row = Out.AddDefaulted_GetRef();
		Row.Label = Label;
		Row.Value = OnOff(Value);
		Row.Detail = FString::Printf(TEXT("%s\n\nConfirm: switch"), Detail);
		bool* Ptr = &Value;
		Row.OnConfirm = [Ptr, Settings]() { *Ptr = !*Ptr; Settings->SaveAndApply(); };
	};
	// A value changed with Left / Right while editing (Confirm starts and ends editing).
	auto Choice = [&Out, this](const TCHAR* Label, const FString& Value, const TCHAR* Detail, TFunction<void(int32)> Adjust)
	{
		FRow& Row = Out.AddDefaulted_GetRef();
		Row.Label = Label;
		Row.Value = Value;
		Row.Detail = FString::Printf(TEXT("%s\n\nConfirm, then Left / Right to change"), Detail);
		Row.OnConfirm = [this]() { bEditing = true; };
		Row.OnAdjust = MoveTemp(Adjust);
	};
	auto Step = [](int32 Value, int32 Delta, int32 Min, int32 Max) { return FMath::Clamp(Value + Delta, Min, Max); };

	Header(TEXT("GAMEPLAY"));
	Choice(TEXT("Difficulty"), USGUserSettings::DifficultyLabel(D.Difficulty).ToString(),
		TEXT("Story: enemies hit 40% softer and fall faster.\nNormal: as designed.\nHard: enemies hit 35% harder and take a little less."),
		[&D, Settings, Step](int32 Delta) { D.Difficulty = Step(D.Difficulty, Delta, 0, 2); Settings->SaveAndApply(); });
	Choice(TEXT("Battle speed"), USGUserSettings::BattleSpeedLabel(D.BattleSpeed).ToString(),
		TEXT("Shortens the pauses between turns."),
		[&D, Settings, Step](int32 Delta) { D.BattleSpeed = Step(D.BattleSpeed, Delta, 0, 2); Settings->SaveAndApply(); });
	Toggle(TEXT("Auto battle"), D.bAutoBattle, TEXT("The hero chooses its own actions and aims by itself. You still parry."));

	Header(TEXT("ASSISTS"));
	Choice(TEXT("Aim ring speed"), D.AimRingSpeed == 0 ? TEXT("Slow") : TEXT("Normal"),
		TEXT("Slow runs the aim ring 30% slower, timing windows included."),
		[&D, Settings, Step](int32 Delta) { D.AimRingSpeed = Step(D.AimRingSpeed, Delta, 0, 1); Settings->SaveAndApply(); });
	Toggle(TEXT("Parry assist"), D.bParryAssist, TEXT("Orb windows open earlier, and a mistimed parry has no lockout."));
	Toggle(TEXT("Parry cue"), D.bShowParryCue, TEXT("Shows a cue over the hero while a parry window is open."));

	Header(TEXT("FEEL"));
	Toggle(TEXT("Camera shake and sway"), D.bScreenShake, TEXT("The battle camera's drift and the shake on big hits. Applies from the next battle."));
	Toggle(TEXT("Hit stop"), D.bHitStop, TEXT("The short freeze when a strong hit lands."));

	Header(TEXT("CONTROLS"));
	Choice(TEXT("Mouse sensitivity"), FString::Printf(TEXT("%.2f"), D.MouseSensitivity), TEXT("Camera speed with the mouse."),
		[&D, Settings](int32 Delta) { D.MouseSensitivity = FMath::Clamp(D.MouseSensitivity + 0.25f * Delta, 0.25f, 3.0f); Settings->SaveAndApply(); });
	Choice(TEXT("Stick sensitivity"), FString::Printf(TEXT("%.2f"), D.StickSensitivity), TEXT("Camera speed with the right stick."),
		[&D, Settings](int32 Delta) { D.StickSensitivity = FMath::Clamp(D.StickSensitivity + 0.25f * Delta, 0.25f, 3.0f); Settings->SaveAndApply(); });
	Toggle(TEXT("Invert camera Y"), D.bInvertY, TEXT("Up looks down."));

	Header(TEXT("AUDIO"));
	Choice(TEXT("Master volume"), FString::Printf(TEXT("%d%%"), D.MasterVolume), TEXT("Overall volume. (The slice has no sound yet.)"),
		[&D, Settings, Step](int32 Delta) { D.MasterVolume = Step(D.MasterVolume, Delta * 10, 0, 100); Settings->SaveAndApply(); });

	if (UGameUserSettings* Display = GetDisplaySettings())
	{
		static const TCHAR* Qualities[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };
		static const TCHAR* Modes[] = { TEXT("Fullscreen"), TEXT("Borderless"), TEXT("Windowed") };
		static const int32 Limits[] = { 30, 60, 120, 0 };
		Header(TEXT("DISPLAY"));
		const int32 Quality = Display->GetOverallScalabilityLevel();
		Choice(TEXT("Graphics quality"), Quality >= 0 ? Qualities[FMath::Clamp(Quality, 0, 3)] : TEXT("Custom"),
			TEXT("Overall quality (shadows, effects, view distance).\nIn the editor this also changes the editor viewport."),
			[Display, Quality](int32 Delta) { Display->SetOverallScalabilityLevel(FMath::Clamp(FMath::Max(Quality, 0) + Delta, 0, 3)); ApplyDisplay(Display); });
		const int32 Mode = (int32)Display->GetFullscreenMode();
		Choice(TEXT("Window mode"), Modes[FMath::Clamp(Mode, 0, 2)], TEXT("Applies in a packaged build (not in the editor)."),
			[Display, Mode](int32 Delta) { Display->SetFullscreenMode((EWindowMode::Type)FMath::Clamp(Mode + Delta, 0, 2)); ApplyDisplay(Display); });
		const bool bVSync = Display->IsVSyncEnabled();
		FRow& VSync = Out.AddDefaulted_GetRef();
		VSync.Label = TEXT("VSync");
		VSync.Value = OnOff(bVSync);
		VSync.Detail = TEXT("Syncs frames to the monitor (no tearing, a little more input delay).\n\nConfirm: switch");
		VSync.OnConfirm = [Display, bVSync]() { Display->SetVSyncEnabled(!bVSync); ApplyDisplay(Display); };
		int32 LimitIndex = 3;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (FMath::IsNearlyEqual(Display->GetFrameRateLimit(), (float)Limits[Index]))
			{
				LimitIndex = Index;
			}
		}
		Choice(TEXT("Frame rate limit"), Limits[LimitIndex] > 0 ? FString::Printf(TEXT("%d"), Limits[LimitIndex]) : TEXT("Unlimited"),
			TEXT("Caps the frame rate (saves power and heat)."),
			[Display, LimitIndex](int32 Delta) { Display->SetFrameRateLimit((float)Limits[FMath::Clamp(LimitIndex + Delta, 0, 3)]); ApplyDisplay(Display); });
	}

	Header(TEXT(""));
	FRow& Reset = Out.AddDefaulted_GetRef();
	Reset.Label = TEXT("Reset to defaults");
	Reset.Detail = TEXT("Puts every gameplay, assist, feel, control and audio setting back.\n(Display settings are kept.)\n\nConfirm: reset");
	Reset.OnConfirm = [this, Settings]() { Settings->ResetToDefaults(); SetStatus(TEXT("Settings reset")); };
}

// =============================================================================================
// Drawing
// =============================================================================================

void USGHubWidget::Refresh()
{
	if (!ListText)
	{
		return; // not built yet
	}
	for (int32 Index = 0; Index < TabTexts.Num(); ++Index)
	{
		const bool bActive = Index == (int32)Tab;
		TabTexts[Index]->SetText(FText::FromString(bActive ? FString::Printf(TEXT("[ %s ]"), TabNames[Index]) : FString(TabNames[Index])));
		TabTexts[Index]->SetColorAndOpacity(FSlateColor(bActive ? TitleColor : DimColor));
	}

	if (const ASGHeroCharacter* H = Hero.Get())
	{
		const USGAttributeSet* A = H->GetAttributes();
		HeaderText->SetText(FText::FromString(FString::Printf(
			TEXT("%s  Lv%d   XP %d/%d      HP %.0f/%.0f   ATK %.0f   DEF %.0f   SPD %.0f   LCK %.0f   Spirit %.0f/%.0f"),
			*H->GetUnitDisplayName().ToString(), H->GetHeroLevel(), H->GetXP(), H->GetXPToNext(), A->GetHealth(), A->GetMaxHealth(),
			A->GetAttack(), A->GetDefense(), A->GetSpeed(), A->GetLuck(), A->GetSpirit(), A->GetMaxSpirit())));
	}

	// One entry per screen line (a header gets a blank line above it). Long tabs (Settings) scroll: only a
	// window of lines around the cursor is drawn, so the list never runs into the footer.
	TArray<FString> ListLines;
	TArray<FString> ValueLines;
	int32 SelectedLine = 0;
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FRow& Row = Rows[Index];
		if (Row.bHeader)
		{
			if (Index > 0)
			{
				ListLines.Add(FString());
				ValueLines.Add(FString());
			}
			ListLines.Add(Row.Label);
			ValueLines.Add(FString());
			continue;
		}
		const bool bSelected = Index == RowIndex;
		if (bSelected)
		{
			SelectedLine = ListLines.Num();
		}
		ListLines.Add(FString::Printf(TEXT("%s%s"), bSelected ? TEXT(">  ") : TEXT("    "), *Row.Label));
		ValueLines.Add((bSelected && bEditing) ? FString::Printf(TEXT("<  %s  >"), *Row.Value) : Row.Value);
	}
	constexpr int32 MaxLines = 18;
	int32 First = 0;
	if (ListLines.Num() > MaxLines)
	{
		// Keep the cursor a few lines from the edges while there is more to see.
		First = FMath::Clamp(SelectedLine - MaxLines / 2, 0, ListLines.Num() - MaxLines);
	}
	const int32 Last = FMath::Min(First + MaxLines, ListLines.Num());
	FString List = First > 0 ? TEXT("    ...\n") : TEXT("\n");
	FString Values = TEXT("\n");
	for (int32 Line = First; Line < Last; ++Line)
	{
		List += ListLines[Line] + TEXT("\n");
		Values += ValueLines[Line] + TEXT("\n");
	}
	if (Last < ListLines.Num())
	{
		List += TEXT("    ...");
	}
	ListText->SetText(FText::FromString(List.TrimEnd()));
	ValueText->SetText(FText::FromString(Values.TrimEnd()));

	FString Detail = Rows.IsValidIndex(RowIndex) ? Rows[RowIndex].Detail : FString();
	if (bPicking)
	{
		Detail = FString::Printf(TEXT("Wear in %s:\n\n"), *USGAccessoryDefinition::GetSlotLabel((ESGAccessorySlot)PickerSlot).ToString());
		const TArray<const USGAccessoryDefinition*> Options = PickerOptions();
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			const USGAccessoryDefinition* Option = Options[Index];
			Detail += FString::Printf(TEXT("%s%s%s\n"), Index == PickerIndex ? TEXT(">  ") : TEXT("    "),
				Option ? *Option->DisplayName.ToString() : TEXT("(empty)"),
				Option ? *FString::Printf(TEXT("   %s%s"), *Option->DescribeBonus().ToString(),
					Hero.IsValid() && Hero->IsEquipped(Option) ? TEXT("   (worn)") : TEXT("")) : TEXT(""));
		}
		if (Options.Num() == 1)
		{
			Detail += TEXT("\nNothing in the bag for this slot yet.");
		}
	}
	DetailText->SetText(FText::FromString(Detail));
	StatusText->SetText(FText::FromString(Status));

	const TCHAR* Footer = bPicking ? TEXT("Up / Down: choose     Confirm: wear     Cancel (Backspace / B): back")
		: bEditing ? TEXT("Left / Right: change     Confirm or Cancel: done")
		: TEXT("Left / Right: tabs     Up / Down: move     Confirm (Space / Enter / A)     Cancel or Tab: close");
	FooterText->SetText(FText::FromString(Footer));
}

#undef LOCTEXT_NAMESPACE
