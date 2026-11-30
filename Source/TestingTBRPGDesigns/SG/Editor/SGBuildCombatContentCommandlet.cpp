#include "SG/Editor/SGBuildCombatContentCommandlet.h"

#if WITH_EDITOR
#include "AnimationBlueprintLibrary.h"
#include "AnimPose.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "NiagaraSystem.h"
#include "SG/Combat/SGProjectile.h"
#include "SG/Combat/SGProjectileNotify.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "SG/Animation/SGClipAnimInstance.h"
#include "SG/Combat/SGReactionWindowNotifyState.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"
#include "SG/Data/SGEnemyDefinition.h"
#endif

USGBuildCombatContentCommandlet::USGBuildCombatContentCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

#if WITH_EDITOR
namespace
{
	// ---- First-draft tuning (the montages are hand-tuned in the editor afterwards) ----
	constexpr float WindowSeconds = 0.30f;   // parry window length, ending at the impact
	constexpr float TailSeconds = 0.30f;     // a combo cuts each non-final clip this long after its impact
	constexpr float SampleRate = 60.0f;      // impact search resolution
	constexpr float SearchFrom = 0.15f;      // impact search range, as a fraction of the clip...
	constexpr float SearchTo = 0.85f;        // ...skipping the wind-up and recovery poses at the ends
	const FName ReactionTrack(TEXT("Reactions"));

	const TCHAR* EnemyDir = TEXT("/Game/_SG/Enemies/Definitions/");
	const TCHAR* MontageDir = TEXT("/Game/_SG/Enemies/Montages/");
	const TCHAR* MinionAnims = TEXT("/Game/ParagonMinions/Characters/Minions/Down_Minions/Animations/");

	// A hit is either a melee blow (a reaction window ending at the impact) or a SHOT (a fire-projectile
	// notify at the impact frame; the projectile then times the parry window itself).
	// PlayRate < 1 slows a clip (a longer wind-up = a later, harder-to-read hit); > 1 speeds it up.
	struct FComboHit { const TCHAR* Clip; float DamageScale; bool bProjectile = false; float PlayRate = 1.0f; };
	struct FComboSpec { const TCHAR* Enemy; const TCHAR* Montage; TArray<FComboHit> Hits; };

	// One combo per enemy type, each with its own rhythm (M7 makes these per-definition data).
	// A combo's clips must all be FULL-BODY or all ADDITIVE (Siege Fire_* are additive over Idle): the engine
	// treats a montage track as additive or not from its FIRST clip only, so a full-body clip after an additive
	// one gets added on top of the base pose (every bone offset doubles: the "giant minion" bug).
	TArray<FComboSpec> GetCombos()
	{
		return {
			{ TEXT("DA_Enemy_SiegeMinion"),  TEXT("AM_SG_Siege_Combo"),  { { TEXT("Siege/Fire_A"), 0.5f, true }, { TEXT("Siege/Fire_B"), 0.5f, true }, { TEXT("Siege/Fire_C"), 0.7f, true } } },
			{ TEXT("DA_Enemy_MeleeMinion"),  TEXT("AM_SG_Melee_Combo"),  { { TEXT("Melee/Attack_A"), 0.6f }, { TEXT("Melee/Attack_B"), 0.6f } } },
			{ TEXT("DA_Enemy_RangedMinion"), TEXT("AM_SG_Ranged_Shot"),  { { TEXT("Ranged/Fire_A"), 1.0f, true } } },
			{ TEXT("DA_Enemy_SuperMinion"),  TEXT("AM_SG_Super_Combo"),  { { TEXT("Super/Attack_A_Dusk"), 0.5f }, { TEXT("Super/Attack_B_Dusk"), 0.5f }, { TEXT("Super/Attack_C_Dusk"), 0.7f } } },
			// M7 rhythms (assigned to enemies through their Attacks lists, not here: Enemy = null).
			{ nullptr, TEXT("AM_SG_Lancer_Feint"),   { { TEXT("Melee/Attack_C"), 0.5f }, { TEXT("Melee/Attack_A_SetA"), 0.4f, false, 1.3f }, { TEXT("Melee/Attack_D"), 0.9f, false, 0.55f } } },
			{ nullptr, TEXT("AM_SG_Slinger_Volley"), { { TEXT("Ranged/Fire_A_1"), 0.6f, true, 1.4f }, { TEXT("Ranged/Fire_A_2"), 0.6f, true, 1.4f } } },
			{ nullptr, TEXT("AM_SG_Bulwark_Slam"),   { { TEXT("Siege/MeleeAttack_A"), 1.2f } } },
			{ nullptr, TEXT("AM_SG_Boss_Combo"),     { { TEXT("Super/Attack_D_Dusk"), 0.4f }, { TEXT("Super/Attack_E_Dusk"), 0.4f }, { TEXT("Super/Attack_F_Dusk"), 0.4f }, { TEXT("Super/Attack_G_Dusk"), 0.7f, false, 0.7f } } },
			{ nullptr, TEXT("AM_SG_Boss_Fury"),      { { TEXT("Super/Attack_A_Dusk"), 0.35f, false, 1.3f }, { TEXT("Super/Attack_B_Dusk"), 0.35f, false, 1.3f }, { TEXT("Super/Attack_C_Dusk"), 0.35f, false, 1.3f }, { TEXT("Super/Attack_E_Dusk"), 0.35f, false, 1.4f }, { TEXT("Super/Attack_G_Dusk"), 0.8f, false, 0.8f } } },
		};
	}

	const TCHAR* OrbPath = TEXT("/Game/_SG/Combat/Projectiles/BP_SGProjectile_Orb");

	/** First bone whose name contains "muzzle" (the shot's start point), or None. */
	FName FindMuzzle(const USkeleton* Skeleton)
	{
		if (!Skeleton)
		{
			return NAME_None;
		}
		// Paragon minions have no muzzle bones; their gun barrels are gun_slide (Siege) / weapon_gun_r (Ranged).
		const FReferenceSkeleton& Ref = Skeleton->GetReferenceSkeleton();
		for (const TCHAR* Preferred : { TEXT("muzzle"), TEXT("gun_slide"), TEXT("weapon_gun_r") })
		{
			for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
			{
				if (Ref.GetBoneName(Index).ToString().Contains(Preferred))
				{
					return Ref.GetBoneName(Index);
				}
			}
		}
		return NAME_None;
	}

	template <typename T>
	T* LoadAsset(const FString& PackagePath)
	{
		const FString Name = FPackageName::GetShortName(PackagePath);
		return LoadObject<T>(nullptr, *FString::Printf(TEXT("%s.%s"), *PackagePath, *Name));
	}

	bool SaveAsset(UObject* Asset)
	{
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const bool bSaved = UPackage::SavePackage(Package, Asset, *File, Args);
		UE_LOG(LogSG, Display, TEXT("  %s %s"), bSaved ? TEXT("saved") : TEXT("FAILED to save"), *Package->GetName());
		return bSaved;
	}

	/** Seconds into Clip where the fastest-moving bone peaks (see the class comment). */
	float EstimateImpact(const UAnimSequenceBase* Clip, FName& OutBone)
	{
		const float Length = Clip->GetPlayLength();
		const float Step = 1.0f / SampleRate;
		FAnimPoseEvaluationOptions Options;
		Options.bExtractRootMotion = false;

		FAnimPose Pose;
		UAnimPoseExtensions::GetAnimPoseAtTime(Clip, Length * SearchFrom - Step, Options, Pose);
		TArray<FName> Bones;
		UAnimPoseExtensions::GetBoneNames(Pose, Bones);
		Bones.RemoveAll([](const FName& Bone)
		{
			const FString S = Bone.ToString();
			// Fingers, twist helpers and debris pieces flick fast without meaning "the blow lands".
			static const TCHAR* Ignored[] = { TEXT("ik_"), TEXT("frag"), TEXT("twist"), TEXT("index"), TEXT("middle"),
				TEXT("ring"), TEXT("pinky"), TEXT("thumb") };
			for (const TCHAR* Word : Ignored)
			{
				if (S.Contains(Word))
				{
					return true;
				}
			}
			return S.Equals(TEXT("root"), ESearchCase::IgnoreCase);
		});

		TArray<FVector> Previous;
		for (const FName& Bone : Bones)
		{
			Previous.Add(UAnimPoseExtensions::GetBonePose(Pose, Bone, EAnimPoseSpaces::World).GetLocation());
		}

		float BestTime = Length * 0.5f;
		float BestSpeed = -1.0f;
		for (float Time = Length * SearchFrom; Time <= Length * SearchTo; Time += Step)
		{
			UAnimPoseExtensions::GetAnimPoseAtTime(Clip, Time, Options, Pose);
			for (int32 Index = 0; Index < Bones.Num(); ++Index)
			{
				const FVector Location = UAnimPoseExtensions::GetBonePose(Pose, Bones[Index], EAnimPoseSpaces::World).GetLocation();
				const float Speed = FVector::Dist(Location, Previous[Index]) / Step;
				Previous[Index] = Location;
				if (Speed > BestSpeed)
				{
					BestSpeed = Speed;
					BestTime = Time;
					OutBone = Bones[Index];
				}
			}
		}
		return BestTime;
	}

	void Report()
	{
		for (const FComboSpec& Combo : GetCombos())
		{
			for (const FComboHit& Hit : Combo.Hits)
			{
				const UAnimSequenceBase* Clip = LoadAsset<UAnimSequenceBase>(FString(MinionAnims) + Hit.Clip);
				if (!Clip)
				{
					UE_LOG(LogSG, Error, TEXT("%s: clip not found"), Hit.Clip);
					continue;
				}
				FName Bone;
				const float Impact = EstimateImpact(Clip, Bone);
				UE_LOG(LogSG, Display, TEXT("%-24s len %.2fs  impact ~%.2fs (%s)  rootmotion %d"), Hit.Clip, Clip->GetPlayLength(),
					Impact, *Bone.ToString(), Cast<UAnimSequence>(Clip) ? Cast<UAnimSequence>(Clip)->bEnableRootMotion : 0);
				const FReferenceSkeleton& Ref = Clip->GetSkeleton()->GetReferenceSkeleton();
				for (int32 Index = 0; Index < Ref.GetNum(); ++Index)
				{
					const FString BoneName = Ref.GetBoneName(Index).ToString();
					if (BoneName.Contains(TEXT("muzzle")) || BoneName.Contains(TEXT("barrel")) || BoneName.Contains(TEXT("gun")))
					{
						UE_LOG(LogSG, Display, TEXT("      bone %s"), *BoneName);
					}
				}
				for (const FAnimNotifyEvent& Event : Clip->Notifies)
				{
					UE_LOG(LogSG, Display, TEXT("      notify %-20s at %.2fs (dur %.2f)"), *Event.NotifyName.ToString(),
						Event.GetTriggerTime(), Event.GetDuration());
				}
			}
		}
	}

	UAnimMontage* BuildMontage(const FComboSpec& Combo, bool bForce, UClass* ProjectileClass)
	{
		const FString PackagePath = FString(MontageDir) + Combo.Montage;
		if (UAnimMontage* Existing = LoadAsset<UAnimMontage>(PackagePath))
		{
			if (!bForce)
			{
				UE_LOG(LogSG, Display, TEXT("%s exists, kept (use -force to rebuild)"), Combo.Montage);
				return Existing;
			}
		}

		UPackage* Package = CreatePackage(*PackagePath);
		Package->FullyLoad();
		UAnimMontage* Montage = FindObject<UAnimMontage>(Package, Combo.Montage);
		if (Montage)
		{
			// -force: wipe the old timeline, keep the asset (and everything that references it).
			Montage->SlotAnimTracks[0].AnimTrack.AnimSegments.Reset();
			Montage->Notifies.Reset();
			Montage->AnimNotifyTracks.Reset();
			Montage->CompositeSections.Reset();
		}
		else
		{
			Montage = NewObject<UAnimMontage>(Package, Combo.Montage, RF_Public | RF_Standalone | RF_Transactional);
			FAssetRegistryModule::AssetCreated(Montage);
		}
		Montage->SlotAnimTracks[0].SlotName = USGClipAnimInstance::MontageSlotName;

		struct FWindow { float Start; float Duration; int32 HitId; float DamageScale; bool bProjectile; };
		TArray<FWindow> Windows;
		float Cursor = 0.0f;
		bool bFirstAdditive = false;
		USkeleton* Skeleton = nullptr;
		for (int32 Index = 0; Index < Combo.Hits.Num(); ++Index)
		{
			const FComboHit& Hit = Combo.Hits[Index];
			UAnimSequenceBase* Clip = LoadAsset<UAnimSequenceBase>(FString(MinionAnims) + Hit.Clip);
			if (!Clip)
			{
				UE_LOG(LogSG, Error, TEXT("%s: clip %s not found, montage skipped"), Combo.Montage, Hit.Clip);
				return nullptr;
			}
			Skeleton = Skeleton ? Skeleton : Clip->GetSkeleton();

			FName Bone;
			const float Impact = EstimateImpact(Clip, Bone);
			const bool bLast = Index == Combo.Hits.Num() - 1;

			const bool bAdditive = Clip->IsValidAdditive();
			if (Index == 0)
			{
				bFirstAdditive = bAdditive;
			}
			else if (bAdditive != bFirstAdditive)
			{
				UE_LOG(LogSG, Error, TEXT("%s: %s is %s but the combo's first clip is %s. A montage track can't mix them; montage skipped."),
					Combo.Montage, Hit.Clip, bAdditive ? TEXT("additive") : TEXT("full-body"), bFirstAdditive ? TEXT("additive") : TEXT("full-body"));
				return nullptr;
			}

			FAnimSegment Segment;
			Segment.SetAnimReference(Clip, /*bInitialize*/ true);
			Segment.StartPos = Cursor;
			Segment.AnimPlayRate = Hit.PlayRate;
			if (!bLast)
			{
				// Cut the recovery so the next blow follows quickly: that is what makes it a combo.
				Segment.AnimEndTime = FMath::Min(Segment.AnimEndTime, Impact + TailSeconds * Hit.PlayRate);
			}
			Montage->SlotAnimTracks[0].AnimTrack.AnimSegments.Add(Segment);

			// Clip time -> montage time: divided by the play rate.
			const float ImpactAt = Cursor + Impact / Hit.PlayRate;
			// A shot is fired at the impact frame (duration unused); a blow's window ends there.
			const float WindowStart = Hit.bProjectile ? ImpactAt : FMath::Max(ImpactAt - WindowSeconds, Cursor);
			Windows.Add({ WindowStart, ImpactAt - WindowStart, Index + 1, Hit.DamageScale, Hit.bProjectile });
			UE_LOG(LogSG, Display, TEXT("  %s hit %d: %s, impact %.2fs into the clip (%s), window %.2f-%.2fs"),
				Combo.Montage, Index + 1, Hit.Clip, Impact, *Bone.ToString(), WindowStart, ImpactAt);
			Cursor += Segment.GetLength();
		}

		Montage->SetSkeleton(Skeleton);
		Montage->SetCompositeLength(Cursor);
		static_cast<UAnimCompositeBase*>(Montage)->UpdateCommonTargetFrameRate(); // public on the base, private on UAnimMontage
		FCompositeSection Section;
		Section.SectionName = TEXT("Default");
		Section.SetTime(0.0f);
		Montage->CompositeSections.Add(Section);

		UAnimationBlueprintLibrary::AddAnimationNotifyTrack(Montage, ReactionTrack, FLinearColor(1.0f, 0.65f, 0.15f));
		const FName Muzzle = FindMuzzle(Skeleton);
		for (const FWindow& Window : Windows)
		{
			if (Window.bProjectile)
			{
				USGProjectileNotify* Shot = Cast<USGProjectileNotify>(UAnimationBlueprintLibrary::AddAnimationNotifyEvent(
					Montage, ReactionTrack, Window.Start, USGProjectileNotify::StaticClass()));
				if (Shot)
				{
					Shot->ProjectileClass = ProjectileClass;
					Shot->MuzzleSocket = Muzzle;
					Shot->HitId = Window.HitId;
					Shot->DamageScale = Window.DamageScale;
					for (FAnimNotifyEvent& Event : Montage->Notifies)
					{
						if (Event.Notify == Shot)
						{
							Event.NotifyName = FName(*Shot->GetNotifyName());
						}
					}
					UE_LOG(LogSG, Display, TEXT("  %s shot %d at %.2fs from %s"), Combo.Montage, Window.HitId, Window.Start, *Muzzle.ToString());
				}
				continue;
			}
			USGReactionWindowNotifyState* Notify = Cast<USGReactionWindowNotifyState>(UAnimationBlueprintLibrary::AddAnimationNotifyStateEvent(
				Montage, ReactionTrack, Window.Start, Window.Duration, USGReactionWindowNotifyState::StaticClass()));
			if (!Notify)
			{
				UE_LOG(LogSG, Error, TEXT("%s: could not add window %d"), Combo.Montage, Window.HitId);
				continue;
			}
			Notify->ReactionType = SGTags::Reaction_Parry;
			Notify->HitId = Window.HitId;
			Notify->DamageScale = Window.DamageScale;
			// The event's display name was taken before HitId was set; refresh it.
			for (FAnimNotifyEvent& Event : Montage->Notifies)
			{
				if (Event.NotifyStateClass == Notify)
				{
					Event.NotifyName = FName(*Notify->GetNotifyName());
				}
			}
		}
		Montage->RefreshCacheData();
		Montage->PostEditChange();
		SaveAsset(Montage);
		return Montage;
	}

	/** BP_SGProjectile_Orb: an ASGProjectile Blueprint with the Mixed Magic "Dark Solo" orb and impact. */
	UClass* BuildOrbBlueprint()
	{
		if (UBlueprint* Existing = LoadAsset<UBlueprint>(OrbPath))
		{
			return Existing->GeneratedClass;
		}
		UPackage* Package = CreatePackage(OrbPath);
		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(ASGProjectile::StaticClass(), Package,
			FName(FPackageName::GetShortName(OrbPath)), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
		if (!Blueprint)
		{
			UE_LOG(LogSG, Error, TEXT("Could not create %s"), OrbPath);
			return ASGProjectile::StaticClass();
		}
		FAssetRegistryModule::AssetCreated(Blueprint);
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		ASGProjectile* Defaults = CastChecked<ASGProjectile>(Blueprint->GeneratedClass->GetDefaultObject());
		UNiagaraSystem* Trail = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Mixed_Magic_VFX_Pack/VFX/NS_Dark_Solo_Projectile.NS_Dark_Solo_Projectile"));
		UNiagaraSystem* Impact = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Mixed_Magic_VFX_Pack/VFX/NS_Dark_Solo_Impact.NS_Dark_Solo_Impact"));
		Defaults->SetVisuals(Trail, Impact, Impact);
		UE_LOG(LogSG, Display, TEXT("  orb trail %s, impact %s"), *GetNameSafe(Trail), *GetNameSafe(Impact));
		Blueprint->MarkPackageDirty();
		SaveAsset(Blueprint);
		return Blueprint->GeneratedClass;
	}

	/** IA_Menu (Tab / gamepad Start) for the Tab menu, mapped in the exploration AND battle contexts. */
	UInputAction* BuildMenuInput()
	{
		const FString PackagePath = TEXT("/Game/_SG/Input/Actions/IA_Menu");
		UInputAction* Action = LoadAsset<UInputAction>(PackagePath);
		if (!Action)
		{
			UPackage* Package = CreatePackage(*PackagePath);
			Action = NewObject<UInputAction>(Package, TEXT("IA_Menu"), RF_Public | RF_Standalone | RF_Transactional);
			Action->ValueType = EInputActionValueType::Boolean;
			FAssetRegistryModule::AssetCreated(Action);
			SaveAsset(Action);
		}
		for (const TCHAR* ContextPath : { TEXT("/Game/_SG/Input/IMC_SG_Explore"), TEXT("/Game/_SG/Input/IMC_SG_Battle") })
		{
			UInputMappingContext* Context = LoadAsset<UInputMappingContext>(ContextPath);
			if (!Context)
			{
				UE_LOG(LogSG, Error, TEXT("%s not found: menu keys not mapped there"), ContextPath);
				continue;
			}
			bool bChanged = false;
			for (const FKey& Key : { EKeys::Tab, EKeys::Gamepad_Special_Right })
			{
				if (!Context->GetMappings().ContainsByPredicate([&](const FEnhancedActionKeyMapping& M) { return M.Action == Action && M.Key == Key; }))
				{
					Context->MapKey(Action, Key);
					bChanged = true;
				}
			}
			if (bChanged)
			{
				SaveAsset(Context);
			}
		}
		UE_LOG(LogSG, Display, TEXT("IA_Menu ready (Tab / gamepad Start)"));
		return Action;
	}

	UInputAction* BuildParryInput()
	{
		const FString PackagePath = TEXT("/Game/_SG/Input/Actions/IA_Parry");
		UInputAction* Action = LoadAsset<UInputAction>(PackagePath);
		if (!Action)
		{
			UPackage* Package = CreatePackage(*PackagePath);
			Action = NewObject<UInputAction>(Package, TEXT("IA_Parry"), RF_Public | RF_Standalone | RF_Transactional);
			Action->ValueType = EInputActionValueType::Boolean;
			FAssetRegistryModule::AssetCreated(Action);
			SaveAsset(Action);
		}

		UInputMappingContext* Battle = LoadAsset<UInputMappingContext>(TEXT("/Game/_SG/Input/IMC_SG_Battle"));
		if (!Battle)
		{
			UE_LOG(LogSG, Error, TEXT("IMC_SG_Battle not found: parry keys not mapped"));
			return Action;
		}
		bool bChanged = false;
		for (const FKey& Key : { EKeys::F, EKeys::Gamepad_RightShoulder })
		{
			const bool bMapped = Battle->GetMappings().ContainsByPredicate([&](const FEnhancedActionKeyMapping& M)
			{
				return M.Action == Action && M.Key == Key;
			});
			if (!bMapped)
			{
				Battle->MapKey(Action, Key);
				bChanged = true;
			}
		}
		if (bChanged)
		{
			SaveAsset(Battle);
		}
		return Action;
	}
}
#endif

int32 USGBuildCombatContentCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const bool bReport = FParse::Param(*Params, TEXT("report"));
	const bool bForce = FParse::Param(*Params, TEXT("force"));
	if (bReport)
	{
		Report();
		return 0;
	}

	// -only=AM_A,AM_B limits the montage pass (so -force doesn't touch montages tuned by hand).
	FString Only;
	FParse::Value(*Params, TEXT("only="), Only, /*bShouldStopOnSeparator*/ false);
	TArray<FString> OnlyList;
	Only.ParseIntoArray(OnlyList, TEXT(","));

	BuildParryInput();
	BuildMenuInput();
	if (FParse::Param(*Params, TEXT("inputonly")))
	{
		return 0; // just the input assets (no montage / orb pass)
	}
	UClass* Orb = BuildOrbBlueprint();
	for (const FComboSpec& Combo : GetCombos())
	{
		if (OnlyList.Num() > 0 && !OnlyList.Contains(Combo.Montage))
		{
			continue;
		}
		UAnimMontage* Montage = BuildMontage(Combo, bForce, Orb);
		USGEnemyDefinition* Enemy = Combo.Enemy ? LoadAsset<USGEnemyDefinition>(FString(EnemyDir) + Combo.Enemy) : nullptr;
		if (Montage && Enemy && Enemy->AttackMontage != Montage)
		{
			Enemy->AttackMontage = Montage;
			SaveAsset(Enemy);
		}
	}
	return 0;
#else
	return 1;
#endif
}
