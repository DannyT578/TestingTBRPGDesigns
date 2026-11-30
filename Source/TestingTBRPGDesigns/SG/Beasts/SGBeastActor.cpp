#include "SG/Beasts/SGBeastActor.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "SG/Battle/SGBattleSubsystem.h"
#include "TimerManager.h"
#include "SG/Animation/SGClipAnimInstance.h"
#include "SG/Characters/SGHeroCharacter.h"

namespace
{
	// Material parameter names shared with M_SG_BeastShadowOverlay / M_SG_ShadowPool / M_SG_ShadowLink.
	const FName ShadowLineZParam(TEXT("ShadowLineZ"));
	const FName ShadowFadeParam(TEXT("ShadowFade"));
	const FName OpacityParam(TEXT("Opacity"));

	// Decals project along their X axis; the depth only needs to cover small floor height differences.
	constexpr float PoolProjectionDepth = 120.0f;
	// Engine decal/cylinder base sizes, so scale = wanted size / base size.
	constexpr float DecalBaseExtent = 100.0f;
}

ASGBeastActor::ASGBeastActor()
{
	// Ticks only while on a stage (Summon turns it on, HideImmediately off): no cost while exploring.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // pure visual: never blocks units or the camera

	// Pools live in world space so they can sit on the floor while the beast itself is mid-leap.
	BeastShadowPool = CreateDefaultSubobject<UDecalComponent>(TEXT("BeastShadowPool"));
	BeastShadowPool->SetupAttachment(Root);
	BeastShadowPool->SetUsingAbsoluteLocation(true);
	BeastShadowPool->SetUsingAbsoluteRotation(true);
	BeastShadowPool->SetWorldRotation(FRotator(-90.0, 0.0, 0.0)); // project straight down
	BeastShadowPool->DecalSize = FVector(DecalBaseExtent);

	HeroShadowPool = CreateDefaultSubobject<UDecalComponent>(TEXT("HeroShadowPool"));
	HeroShadowPool->SetupAttachment(Root);
	HeroShadowPool->SetUsingAbsoluteLocation(true);
	HeroShadowPool->SetUsingAbsoluteRotation(true);
	HeroShadowPool->SetWorldRotation(FRotator(-90.0, 0.0, 0.0));
	HeroShadowPool->DecalSize = FVector(DecalBaseExtent);

	ShadowLink = CreateDefaultSubobject<UDecalComponent>(TEXT("ShadowLink"));
	ShadowLink->SetupAttachment(Root);
	ShadowLink->SetUsingAbsoluteLocation(true);
	ShadowLink->SetUsingAbsoluteRotation(true);
	ShadowLink->SetUsingAbsoluteScale(true);
	ShadowLink->DecalSize = FVector(DecalBaseExtent);
	ShadowLink->SortOrder = -1; // under the pools, so their writhing edges stay on top
}

void ASGBeastActor::BeginPlay()
{
	Super::BeginPlay();

	MeshBaseRelative = Mesh->GetRelativeTransform();
	// Clip player instead of single-node playback: Rampage's hit reactions are additive.
	ClipAnim = USGClipAnimInstance::InstallOn(Mesh);

	if (ShadowOverlayMaterial)
	{
		// An overlay draws the whole mesh a second time with this material on top of its own
		// materials - so the shadow blend works on any beast without editing its (pack) materials.
		OverlayMID = UMaterialInstanceDynamic::Create(ShadowOverlayMaterial, this);
		OverlayMID->SetScalarParameterValue(ShadowFadeParam, ShadowFade);
		Mesh->SetOverlayMaterial(OverlayMID);
	}

	if (ShadowPoolMaterial)
	{
		PoolMID = UMaterialInstanceDynamic::Create(ShadowPoolMaterial, this);
		BeastShadowPool->SetDecalMaterial(PoolMID);
		HeroShadowPool->SetDecalMaterial(PoolMID);
	}
	BeastShadowPool->SetWorldScale3D(FVector(PoolProjectionDepth, BeastPoolRadius, BeastPoolRadius) / DecalBaseExtent);
	HeroShadowPool->SetWorldScale3D(FVector(PoolProjectionDepth, HeroPoolRadius, HeroPoolRadius) / DecalBaseExtent);

	if (ShadowLinkMaterial)
	{
		LinkMID = UMaterialInstanceDynamic::Create(ShadowLinkMaterial, this);
		ShadowLink->SetDecalMaterial(LinkMID);
	}

	HideImmediately();
}

void ASGBeastActor::BindToHero(ASGHeroCharacter* InHero)
{
	Hero = InHero;
}

FVector ASGBeastActor::GetHeroFeet() const
{
	const ASGHeroCharacter* H = Hero.Get();
	if (!H)
	{
		return GetActorLocation();
	}
	return H->GetActorLocation() - FVector(0.0, 0.0, H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ASGBeastActor::AnchorToHero()
{
	if (!Hero.IsValid())
	{
		return;
	}
	HomeRotation = FRotator(0.0, Hero->GetActorRotation().Yaw, 0.0);
	HomeLocation = GetHeroFeet() + HomeRotation.RotateVector(HomeOffset);
	SetActorLocationAndRotation(HomeLocation, HomeRotation);
}

float ASGBeastActor::Summon()
{
	if (!Hero.IsValid())
	{
		return 0.0f;
	}
	GetWorldTimerManager().ClearTimer(IdleTimer);
	AttackPhase = EAttackPhase::None;
	SetActorLocationAndRotation(HomeLocation, HomeRotation);

	State = ESGBeastState::Summoning;
	StateElapsed = 0.0f;
	SetVisible(true);

	if (SummonAnimation)
	{
		PlayOneShot(SummonAnimation);
	}
	else
	{
		ReturnToIdle();
	}
	if (EruptionSystem)
	{
		USGBattleSubsystem::SpawnEffect(this, EruptionSystem, HomeLocation, HomeRotation);
	}
	UpdatePresentation(0.0f);
	return SummonSeconds;
}

float ASGBeastActor::Dismiss()
{
	if (State == ESGBeastState::Hidden || State == ESGBeastState::Dismissing)
	{
		return State == ESGBeastState::Dismissing ? FMath::Max(DismissSeconds - StateElapsed, 0.0f) : 0.0f;
	}
	// Abandon any leap and sink from home, so the beast always returns into the hero's shadow.
	AttackPhase = EAttackPhase::None;
	SetActorLocationAndRotation(HomeLocation, HomeRotation);
	State = ESGBeastState::Dismissing;
	StateElapsed = 0.0f;
	return DismissSeconds;
}

void ASGBeastActor::HideImmediately()
{
	GetWorldTimerManager().ClearTimer(IdleTimer);
	AttackPhase = EAttackPhase::None;
	CoverPhase = ECoverPhase::None;
	State = ESGBeastState::Hidden;
	StateElapsed = 0.0f;
	SetVisible(false);
}

void ASGBeastActor::SetVisible(bool bVisible)
{
	SetActorHiddenInGame(!bVisible);
	SetActorTickEnabled(bVisible);
}

void ASGBeastActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	StateElapsed += DeltaSeconds;

	switch (State)
	{
	case ESGBeastState::Summoning:
	{
		const float Alpha = FMath::Clamp(StateElapsed / SummonSeconds, 0.0f, 1.0f);
		UpdatePresentation(FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f));
		if (Alpha >= 1.0f)
		{
			State = ESGBeastState::Present;
		}
		break;
	}
	case ESGBeastState::Present:
		UpdateAttack(DeltaSeconds);
		UpdateCover(DeltaSeconds);
		UpdatePresentation(1.0f);
		break;

	case ESGBeastState::Dismissing:
	{
		const float Alpha = FMath::Clamp(StateElapsed / DismissSeconds, 0.0f, 1.0f);
		UpdatePresentation(1.0f - FMath::InterpEaseIn(0.0f, 1.0f, Alpha, 2.0f));
		if (Alpha >= 1.0f)
		{
			HideImmediately();
		}
		break;
	}
	default:
		break;
	}
}

void ASGBeastActor::UpdatePresentation(float Emergence)
{
	// Rise: from SinkDepth under the floor (hidden by it) up to the authored mesh position.
	FVector MeshLocation = MeshBaseRelative.GetLocation();
	MeshLocation.Z -= SinkDepth * (1.0f - Emergence);
	Mesh->SetRelativeLocation(MeshLocation);

	// The floor is the HOME height even mid-leap: leaping lifts the beast out of its shadow.
	const float FloorZ = HomeLocation.Z;
	if (OverlayMID)
	{
		// Starts above the head (all shadow) and settles just above the feet (only the legs dissolve).
		OverlayMID->SetScalarParameterValue(ShadowLineZParam, FloorZ + ShadowBlendHeight + (1.0f - Emergence) * SilhouetteHeight);
	}

	// Pools and link appear before the body (the shadow spreads first, then the beast climbs out).
	const float ShadowOpacity = FMath::Clamp(Emergence * 2.5f, 0.0f, 1.0f);
	if (PoolMID)
	{
		PoolMID->SetScalarParameterValue(OpacityParam, ShadowOpacity);
	}
	if (LinkMID)
	{
		LinkMID->SetScalarParameterValue(OpacityParam, ShadowOpacity);
	}
	const FVector BeastXY = GetActorLocation();
	BeastShadowPool->SetWorldLocation(FVector(BeastXY.X, BeastXY.Y, FloorZ));
	HeroShadowPool->SetWorldLocation(GetHeroFeet());

	UpdateShadowLink(FloorZ);
}

void ASGBeastActor::UpdateShadowLink(float FloorZ)
{
	// Both ends on the floor (the beast's end stays on the floor under it even mid-leap).
	const FVector HeroEnd = GetHeroFeet();
	const FVector BeastEnd(GetActorLocation().X, GetActorLocation().Y, FloorZ);
	FVector Along = BeastEnd - HeroEnd;
	Along.Z = 0.0;
	const double Distance = Along.Size();
	if (Distance < KINDA_SMALL_NUMBER)
	{
		ShadowLink->SetVisibility(false);
		return;
	}
	ShadowLink->SetVisibility(true);

	// A decal projects along its X axis and spans Y/Z. Point X down and Y along the link, so the
	// material's UV.x runs from one pool to the other.
	const double Length = Distance + 2.0 * ShadowLinkOverlap;
	ShadowLink->SetWorldLocationAndRotation((HeroEnd + BeastEnd) * 0.5,
		FRotationMatrix::MakeFromXY(FVector::DownVector, Along / Distance).Rotator());
	ShadowLink->SetWorldScale3D(FVector(PoolProjectionDepth, Length * 0.5, ShadowLinkWidth * 0.5) / DecalBaseExtent);
}

void ASGBeastActor::JoinAttack(AActor* Target, float& OutImpactSeconds, float& OutTotalSeconds)
{
	if (!IsPresent() || !Target)
	{
		return; // keep the caller's timing
	}

	FVector ToTarget = Target->GetActorLocation() - HomeLocation;
	ToTarget.Z = 0.0;
	const double Reach = FMath::Max(ToTarget.Size() - AttackStandoff, 0.0);
	LeapTarget = HomeLocation + ToTarget.GetSafeNormal() * Reach;
	LeapRotation = FRotator(0.0, ToTarget.Rotation().Yaw, 0.0);

	StrikeSeconds = USGClipAnimInstance::GetClipLength(AttackAnimation, 0.5f);

	GetWorldTimerManager().ClearTimer(IdleTimer);
	AttackPhase = EAttackPhase::Leaping;
	AttackElapsed = 0.0f;

	OutImpactSeconds = LeapSeconds + FMath::Min(AttackAnimationImpactSeconds, StrikeSeconds);
	OutTotalSeconds = LeapSeconds + StrikeSeconds + ReturnSeconds;
}

void ASGBeastActor::UpdateAttack(float DeltaSeconds)
{
	if (AttackPhase == EAttackPhase::None)
	{
		return;
	}
	AttackElapsed += DeltaSeconds;

	switch (AttackPhase)
	{
	case EAttackPhase::Leaping:
	{
		const float Alpha = FMath::Clamp(AttackElapsed / LeapSeconds, 0.0f, 1.0f);
		const FVector Ground = FMath::Lerp(HomeLocation, LeapTarget, FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f));
		SetActorLocationAndRotation(Ground + FVector(0.0, 0.0, LeapHeight * FMath::Sin(PI * Alpha)), LeapRotation);
		if (Alpha >= 1.0f)
		{
			AttackPhase = EAttackPhase::Striking;
			AttackElapsed = 0.0f;
			if (AttackAnimation && ClipAnim)
			{
				ClipAnim->PlayBase(AttackAnimation, /*bLoop*/ false);
			}
		}
		break;
	}
	case EAttackPhase::Striking:
		if (AttackElapsed >= StrikeSeconds)
		{
			AttackPhase = EAttackPhase::Returning;
			AttackElapsed = 0.0f;
			ReturnToIdle();
		}
		break;

	case EAttackPhase::Returning:
	{
		const float Alpha = FMath::Clamp(AttackElapsed / ReturnSeconds, 0.0f, 1.0f);
		const float Eased = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
		const FVector Ground = FMath::Lerp(LeapTarget, HomeLocation, Eased);
		// A lower hop back, turning to face the battle again on the way.
		SetActorLocationAndRotation(Ground + FVector(0.0, 0.0, LeapHeight * 0.5f * FMath::Sin(PI * Alpha)),
			FMath::Lerp(LeapRotation, HomeRotation, Eased));
		if (Alpha >= 1.0f)
		{
			SetActorLocationAndRotation(HomeLocation, HomeRotation);
			AttackPhase = EAttackPhase::None;
		}
		break;
	}
	default:
		break;
	}
}

float ASGBeastActor::PlaySupportAnimation(UAnimationAsset* Animation)
{
	if (!IsPresent() || AttackPhase != EAttackPhase::None || !Animation)
	{
		return 0.0f;
	}
	return PlayOneShot(Animation);
}

void ASGBeastActor::CoverBlock(AActor* Attacker)
{
	if (!IsPresent() || AttackPhase != EAttackPhase::None || !Attacker)
	{
		return;
	}
	FVector ToAttacker = Attacker->GetActorLocation() - GetHeroFeet();
	ToAttacker.Z = 0.0;
	const FVector Dir = ToAttacker.GetSafeNormal();
	CoverSpot = GetHeroFeet() + Dir * CoverDistance;
	CoverSpot.Z = HomeLocation.Z;
	CoverRotation = FRotator(0.0, Dir.Rotation().Yaw, 0.0);

	if (CoverPhase == ECoverPhase::None || CoverPhase == ECoverPhase::Returning)
	{
		CoverFrom = GetActorLocation();
		CoverFromRotation = GetActorRotation();
		CoverPhase = ECoverPhase::Stepping;
		CoverElapsed = 0.0f;
	}
	if (CoverAnimation)
	{
		PlayOneShot(CoverAnimation); // replayed on every parried hit of a combo
	}
}

void ASGBeastActor::EndCover()
{
	if (CoverPhase == ECoverPhase::None || CoverPhase == ECoverPhase::Returning)
	{
		return;
	}
	CoverFrom = GetActorLocation();
	CoverFromRotation = GetActorRotation();
	CoverPhase = ECoverPhase::Returning;
	CoverElapsed = 0.0f;
}

void ASGBeastActor::UpdateCover(float DeltaSeconds)
{
	if (CoverPhase == ECoverPhase::None || CoverPhase == ECoverPhase::Holding)
	{
		return;
	}
	CoverElapsed += DeltaSeconds;
	const bool bStepping = CoverPhase == ECoverPhase::Stepping;
	const float Alpha = FMath::Clamp(CoverElapsed / (bStepping ? CoverStepSeconds : CoverReturnSeconds), 0.0f, 1.0f);
	const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f);
	const FVector To = bStepping ? CoverSpot : HomeLocation;
	const FRotator ToRotation = bStepping ? CoverRotation : HomeRotation;
	SetActorLocationAndRotation(FMath::Lerp(CoverFrom, To, Eased), FMath::Lerp(CoverFromRotation, ToRotation, Eased));
	if (Alpha >= 1.0f)
	{
		CoverPhase = bStepping ? ECoverPhase::Holding : ECoverPhase::None;
	}
}

void ASGBeastActor::PlayHitReaction()
{
	if (IsPresent() && AttackPhase == EAttackPhase::None && HitReactAnimation)
	{
		PlayOneShot(HitReactAnimation);
	}
}

float ASGBeastActor::PlayOneShot(UAnimationAsset* Animation)
{
	const float Length = USGClipAnimInstance::GetClipLength(Animation);
	if (!ClipAnim)
	{
		return Length;
	}
	if (USGClipAnimInstance::IsAdditive(Animation))
	{
		ClipAnim->PlayAdditive(Animation); // layered over whatever is playing; no need to return to idle
		return Length;
	}
	ClipAnim->PlayBase(Animation, /*bLoop*/ false);
	GetWorldTimerManager().SetTimer(IdleTimer, this, &ASGBeastActor::ReturnToIdle, Length, false);
	return Length;
}

void ASGBeastActor::ReturnToIdle()
{
	if (IdleAnimation && ClipAnim)
	{
		ClipAnim->PlayBase(IdleAnimation, /*bLoop*/ true);
	}
}
