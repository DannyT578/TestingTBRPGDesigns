#include "SG/Combat/SGProjectile.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "SG/Abilities/SGDamageEffect.h"
#include "SG/Characters/SGCombatUnit.h"
#include "SG/Core/SGGameplayTags.h"
#include "SG/Core/SGLog.h"

ASGProjectile::ASGProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // ticks only while flying

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Trail = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Trail"));
	Trail->SetupAttachment(Root);
	Trail->bAutoActivate = false; // started in Launch, once TrailSystem is known

	// Purely visual: hits are decided by the reaction system, never by collision.
	SetActorEnableCollision(false);
}

void ASGProjectile::Launch(AActor* InTarget, const FSGHitSpec& InHit, float InSpeed, float InWindowSeconds)
{
	Target = InTarget;
	Hit = InHit;
	Speed = FMath::Max(InSpeed, 1.0f);
	WindowSeconds = FMath::Max(InWindowSeconds, 0.0f);
	FlightSeconds = 0.0f;
	bWindowOpened = false;
	Phase = EPhase::Flying;

	if (TrailSystem)
	{
		Trail->SetAsset(TrailSystem);
		Trail->Activate(true);
	}
	SetActorTickEnabled(true);
	UE_LOG(LogSG, Log, TEXT("Projectile %s fired at %s (hit #%d, %.0f cm/s, window %.2fs)"), *GetName(), *GetNameSafe(InTarget),
		Hit.HitId, Speed, WindowSeconds);
}

FVector ASGProjectile::GetAimPoint() const
{
	const AActor* T = Target.Get();
	return T ? T->GetActorLocation() + FVector(0.0, 0.0, AimHeight) : GetActorLocation();
}

void ASGProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase == EPhase::Deflected)
	{
		FlightSeconds += DeltaSeconds;
		SetActorLocation(GetActorLocation() + DeflectVelocity * DeltaSeconds);
		if (FlightSeconds >= DeflectSeconds)
		{
			// Sent back home: the shooter eats a share of its own shot.
			ASGCombatUnit* Shooter = Cast<ASGCombatUnit>(DeflectTarget.Get());
			UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Shooter);
			if (ASC && ReflectDamage > 0.0f && !Shooter->IsDead())
			{
				FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(USGDamageEffect::StaticClass(), 1.0f, ASC->MakeEffectContext());
				if (Spec.IsValid())
				{
					Spec.Data->SetSetByCallerMagnitude(SGTags::Data_FlatDamage, ReflectDamage);
					ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
				}
				Shooter->PlayHitReaction();
			}
			Burst(DeflectSystem);
		}
		return;
	}
	if (Phase != EPhase::Flying)
	{
		return;
	}

	FlightSeconds += DeltaSeconds;
	const FVector Aim = GetAimPoint();
	const FVector ToAim = Aim - GetActorLocation();
	const float Distance = ToAim.Size();

	// Window first, then arrival: even a shot that lands this very frame gives the target its window
	// (the open and close then happen together, like a too-short window on a montage).
	if (!bWindowOpened && Distance / Speed <= WindowSeconds)
	{
		bWindowOpened = true;
		OnWindowOpen.ExecuteIfBound(this);
	}

	const float Step = Speed * DeltaSeconds;
	if (Step >= Distance || !Target.IsValid() || FlightSeconds >= MaxFlightSeconds)
	{
		SetActorLocation(Aim);
		Phase = EPhase::Idle; // waits for Resolve()
		if (!bWindowOpened)
		{
			bWindowOpened = true;
			OnWindowOpen.ExecuteIfBound(this);
		}
		OnArrived.ExecuteIfBound(this);
		return;
	}
	const FVector Direction = ToAim / Distance;
	SetActorLocationAndRotation(GetActorLocation() + Direction * Step, Direction.Rotation());
}

void ASGProjectile::Resolve(bool bDeflected, AActor* DeflectTo, float InReflectDamage)
{
	if (bDeflected && DeflectTo)
	{
		DeflectTarget = DeflectTo;
		ReflectDamage = InReflectDamage;
		// Batted back the way it came, faster, then gone: the parry reads as "sent it back".
		const FVector Back = (DeflectTo->GetActorLocation() + FVector(0.0, 0.0, AimHeight)) - GetActorLocation();
		DeflectVelocity = Back.GetSafeNormal() * Speed * 1.5f;
		// Arrive ON the shooter (it's what gets hit now), however far away it stands.
		DeflectSeconds = Back.Size() / (Speed * 1.5f);
		FlightSeconds = 0.0f;
		Phase = EPhase::Deflected;
		SetActorTickEnabled(true);
		return;
	}
	Burst(ImpactSystem);
}

void ASGProjectile::Burst(UNiagaraSystem* System)
{
	Phase = EPhase::Done;
	OnFinished.ExecuteIfBound(this);
	if (System)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, GetActorLocation(), GetActorRotation());
	}
	Destroy();
}
