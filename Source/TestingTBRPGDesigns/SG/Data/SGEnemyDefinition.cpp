#include "SG/Data/SGEnemyDefinition.h"

#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

void USGEnemyDefinition::ApplyToMesh(USkeletalMeshComponent* MeshComponent) const
{
	if (!MeshComponent)
	{
		return;
	}

	MeshComponent->SetSkeletalMeshAsset(Mesh);
	MeshComponent->SetRelativeTransform(MeshOffset);

	if (AnimClass)
	{
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComponent->SetAnimInstanceClass(AnimClass);
	}
	else if (IdleAnimation)
	{
		// OverrideAnimationData (not PlayAnimation) also previews in the editor viewport,
		// so level designers see the enemy idling while placing it.
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		MeshComponent->OverrideAnimationData(IdleAnimation, /*IsLooping*/ true, /*IsPlaying*/ true);
	}
}
