#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "SG/Combat/SGReactionHandler.h"
#include "SGReactionWindowNotifyState.generated.h"

/**
 * A REACTION WINDOW on an attack montage (M5): while it is open, the attack's target may react
 * (parry today). When it closes, that hit lands, negated or not.
 *
 * Authored on the montage timeline: drag it to move the hit, drag its START to give more warning,
 * shorten it for a tighter parry. That is the point of putting it in the animation: the timing a
 * designer sees and the timing the game uses are the same thing.
 *
 * The notify itself knows nothing about battles. It only sends a GameplayEvent to the ASC of the
 * mesh's owner (the attacker): Event.Reaction.WindowOpen on begin, Event.Reaction.WindowClose on end,
 * with itself as the payload's OptionalObject. The attacker's running attack ability knows who is
 * being attacked and passes the window on to the target's USGReactionComponent. That keeps the
 * notify reusable for any montage, in or out of battle (in the montage editor preview it does nothing).
 */
UCLASS(meta = (DisplayName = "SG Reaction Window"))
class TESTINGTBRPGDESIGNS_API USGReactionWindowNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	USGReactionWindowNotifyState();

	// Which reaction answers this window (Reaction.Parry). A handler for this tag must exist on the target.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (Categories = "Reaction"))
	FGameplayTag ReactionType;

	// Identifies this hit within the montage (1, 2, 3...). Two windows of one montage must not share an id.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "1"))
	int32 HitId = 1;

	// Share of the attack's damage this hit deals (a 3-hit combo might use 0.4 / 0.4 / 0.6).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0"))
	float DamageScale = 1.0f;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

	FSGHitSpec MakeHitSpec() const { return { ReactionType, HitId, DamageScale }; }

private:
	void Send(USkeletalMeshComponent* MeshComp, const FGameplayTag& EventTag, float Duration) const;
};
