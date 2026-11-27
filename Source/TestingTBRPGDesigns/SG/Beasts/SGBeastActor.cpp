#include "SG/Beasts/SGBeastActor.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "SG/Animation/SGClipAnimInstance.h"
#include "SG/Characters/SGHeroCharacter.h"

namespace
{
	// Material parameter names shared with M_SG_BeastShadowOverlay / M_SG_ShadowPool / M_SG_ShadowTether.
	const FName ShadowLineZParam(TEXT("ShadowLineZ"));
	const FName ShadowFadeParam(TEXT("ShadowFade"));
	const FName OpacityParam(TEXT("Opacity"));

	// Decals project along their X axis; the depth only needs to cover small floor height differences.
	constexpr float PoolProjectionDepth = 120.0f;
	// Engine decal/cylinder base sizes, so scale = wanted size / base size.
	constexpr float DecalBaseExtent = 100.0f;
	constexpr float CylinderBaseDiameter = 100.0f;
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

	// Absolute at the world origin: spline points can then be written in world space and read back
	// as "local" for the spline-mesh pieces without any transform math.
	TetherSpline = CreateDefaultSubobject<USplineComponent>(TEXT("TetherSpline"));
	TetherSpline->SetupAttachment(Root);
	TetherSpline->SetUsingAbsoluteLocation(true);
	TetherSpline->SetUsingAbsoluteRotation(true);
	TetherSpline->SetUsingAbsoluteScale(true);

	TetherFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TetherFX"));
	TetherFX->SetupAttachment(TetherSpline);
	TetherFX->SetAutoActivate(false);
}

void ASGBeastActor::BeginPlay()
{
	Super::BeginPlay();

	MeshBaseRelative = Mesh->GetRelativeTransform();
	// Clip player instead of single-node playback: Rampage's hit reactions are additive.
	ClipAnim = USGClipAnimInstance::InstallOn(Mesh);
	TetherSpline->SetWorldTransform(FTransform::Identity);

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

	if (TetherMesh)
	{
		TetherMID = TetherMaterial ? UMaterialInstanceDynamic::Create(TetherMaterial, this) : nullptr;
		for (int32 Index = 0; Index < TetherSegments; ++Index)
		{
			// Several short pieces instead of one: a spline mesh bends along ONE cubic segment, so a
			// stretched, arcing tether needs several to follow the curve smoothly.
			USplineMeshComponent* Piece = NewObject<USplineMeshComponent>(this, *FString::Printf(TEXT("TetherPiece%d"), Index));
			Piece->SetMobility(EComponentMobility::Movable);
			Piece->SetStaticMesh(TetherMesh);
			Piece->SetForwardAxis(ESplineMeshAxis::Z, /*bUpdateMesh*/ false);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetCastShadow(false);
			if (TetherMID)
			{
				Piece->SetMaterial(0, TetherMID);
			}
			Piece->SetupAttachment(TetherSpline);
			Piece->RegisterComponent();
			TetherPieces.Add(Piece);
		}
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
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EruptionSystem, HomeLocation, HomeRotation);
	}
	TetherFX->Activate(/*bReset*/ true);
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
	State = ESGBeastState::Hidden;
	StateElapsed = 0.0f;
	SetVisible(false);
}

void ASGBeastActor::SetVisible(bool bVisible)
{
	SetActorHiddenInGame(!bVisible);
	SetActorTickEnabled(bVisible);
	if (!bVisible)
	{
		TetherFX->Deactivate();
	}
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

	// Pools and tether appear before the body (the shadow spreads first, then the beast climbs out).
	const float ShadowOpacity = FMath::Clamp(Emergence * 2.5f, 0.0f, 1.0f);
	if (PoolMID)
	{
		PoolMID->SetScalarParameterValue(OpacityParam, ShadowOpacity);
	}
	const FVector BeastXY = GetActorLocation();
	BeastShadowPool->SetWorldLocation(FVector(BeastXY.X, BeastXY.Y, FloorZ));
	HeroShadowPool->SetWorldLocation(GetHeroFeet());

	UpdateTether(ShadowOpacity);
}

void ASGBeastActor::UpdateTether(float Opacity)
{
	const FVector Start = GetHeroFeet() + FVector(0.0, 0.0, TetherHeroEndHeight);
	const FVector End = GetActorLocation() + FVector(0.0, 0.0, TetherBeastEndHeight);
	const float Distance = FVector::Dist(Start, End);
	const float Arc = FMath::Min(Distance * TetherArcPerDistance, TetherMaxArc);
	const FVector Middle = (Start + End) * 0.5 + FVector(0.0, 0.0, Arc);

	// Three points, auto (curve) tangents: a smooth arch that rises as the ends move apart.
	TetherSpline->SetSplinePoints(TArray<FVector>{ Start, Middle, End }, ESplineCoordinateSpace::World, /*bUpdateSpline*/ true);

	const int32 Count = TetherPieces.Num();
	const float Length = TetherSpline->GetSplineLength();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		USplineMeshComponent* Piece = TetherPieces[Index];
		const float D0 = Length * Index / Count;
		const float D1 = Length * (Index + 1) / Count;
		const float PieceLength = D1 - D0;
		const FVector P0 = TetherSpline->GetLocationAtDistanceAlongSpline(D0, ESplineCoordinateSpace::Local);
		const FVector P1 = TetherSpline->GetLocationAtDistanceAlongSpline(D1, ESplineCoordinateSpace::Local);
		// Tangent length = piece length keeps each piece's own curve close to the spline's.
		const FVector T0 = TetherSpline->GetDirectionAtDistanceAlongSpline(D0, ESplineCoordinateSpace::Local) * PieceLength;
		const FVector T1 = TetherSpline->GetDirectionAtDistanceAlongSpline(D1, ESplineCoordinateSpace::Local) * PieceLength;
		Piece->SetStartAndEnd(P0, T0, P1, T1, /*bUpdateMesh*/ false);

		const float W0 = FMath::Lerp(TetherWidthAtHero, TetherWidthAtBeast, float(Index) / Count) / CylinderBaseDiameter;
		const float W1 = FMath::Lerp(TetherWidthAtHero, TetherWidthAtBeast, float(Index + 1) / Count) / CylinderBaseDiameter;
		Piece->SetStartScale(FVector2D(W0, W0), false);
		Piece->SetEndScale(FVector2D(W1, W1), false);
		Piece->UpdateMesh();
	}
	if (TetherMID)
	{
		TetherMID->SetScalarParameterValue(OpacityParam, Opacity);
	}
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
