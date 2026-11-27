#include "SG/Combat/SGReactionWindowNotifyState.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "SG/Core/SGGameplayTags.h"

USGReactionWindowNotifyState::USGReactionWindowNotifyState()
{
	ReactionType = SGTags::Reaction_Parry;
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 170, 40); // stands out from Paragon's own notifies on the timeline
#endif
}

void USGReactionWindowNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	Send(MeshComp, SGTags::Event_Reaction_WindowOpen, TotalDuration);
}

void USGReactionWindowNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	Send(MeshComp, SGTags::Event_Reaction_WindowClose, 0.0f);
}

void USGReactionWindowNotifyState::Send(USkeletalMeshComponent* MeshComp, const FGameplayTag& EventTag, float Duration) const
{
	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	// No ASC (e.g. the montage editor's preview actor): nothing listens, so do nothing. Looked up by hand
	// because SendGameplayEventToActor logs an error for actors without one.
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!ASC)
	{
		return;
	}
	FGameplayEventData Payload;
	Payload.EventTag = EventTag;
	Payload.Instigator = Owner;
	Payload.OptionalObject = this;
	Payload.EventMagnitude = Duration;
	Payload.InstigatorTags.AddTag(ReactionType);
	ASC->HandleGameplayEvent(EventTag, &Payload);
}

FString USGReactionWindowNotifyState::GetNotifyName_Implementation() const
{
	const FString Type = ReactionType.IsValid() ? ReactionType.GetTagName().ToString().Replace(TEXT("Reaction."), TEXT("")) : TEXT("?");
	return FString::Printf(TEXT("%s window #%d"), *Type, HitId);
}
