#include "SG/Data/SGEnemyDefinition.h"

#include "Materials/MaterialInterface.h"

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
	// Reskins: free-roam encounters and battle units both come through here, so they match.
	for (int32 Index = 0; Index < MaterialOverrides.Num(); ++Index)
	{
		if (MaterialOverrides[Index])
		{
			MeshComponent->SetMaterial(Index, MaterialOverrides[Index]);
		}
	}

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
