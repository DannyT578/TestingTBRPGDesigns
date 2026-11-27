#include "SG/Combat/SGProjectileNotify.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "SG/Combat/SGProjectile.h"
#include "SG/Core/SGGameplayTags.h"

USGProjectileNotify::USGProjectileNotify()
{
	ProjectileClass = ASGProjectile::StaticClass();
	ReactionType = SGTags::Reaction_Parry;
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(170, 90, 255);
#endif
}

FTransform USGProjectileNotify::GetMuzzleTransform(const USkeletalMeshComponent* MeshComp) const
{
	const AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (MeshComp && !MuzzleSocket.IsNone() && MeshComp->DoesSocketExist(MuzzleSocket))
	{
		return FTransform(Owner ? Owner->GetActorRotation() : FRotator::ZeroRotator, MeshComp->GetSocketLocation(MuzzleSocket));
	}
	if (Owner)
	{
		return FTransform(Owner->GetActorRotation(), Owner->GetActorTransform().TransformPosition(MuzzleOffset));
	}
	return FTransform::Identity;
}

void USGProjectileNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!ASC)
	{
		return; // montage editor preview: nothing to shoot at
	}
	FGameplayEventData Payload;
	Payload.EventTag = SGTags::Event_Attack_FireProjectile;
	Payload.Instigator = Owner;
	Payload.OptionalObject = this;
	ASC->HandleGameplayEvent(Payload.EventTag, &Payload);
}

FString USGProjectileNotify::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Fire projectile #%d"), HitId);
}
