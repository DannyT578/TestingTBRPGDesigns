#include "SG/Animation/SGClipAnimInstance.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"

// =============================================================================================
// Game thread
// =============================================================================================

void USGClipAnimInstance::PlayBase(UAnimationAsset* Clip, bool bLoop)
{
	RequestedBase = Cast<UAnimSequenceBase>(Clip);
	bRequestedBaseLooping = bLoop;
	++BaseRequestSerial;
}

void USGClipAnimInstance::PlayAdditive(UAnimationAsset* Clip)
{
	RequestedAdditive = Cast<UAnimSequence>(Clip);
	++AdditiveRequestSerial;
}

bool USGClipAnimInstance::IsAdditive(const UAnimationAsset* Clip)
{
	const UAnimSequence* Sequence = Cast<UAnimSequence>(Clip);
	return Sequence && Sequence->IsValidAdditive();
}

float USGClipAnimInstance::GetClipLength(const UAnimationAsset* Clip, float Fallback)
{
	const UAnimSequenceBase* Sequence = Cast<UAnimSequenceBase>(Clip);
	return Sequence ? Sequence->GetPlayLength() : Fallback;
}

USGClipAnimInstance* USGClipAnimInstance::InstallOn(USkeletalMeshComponent* Mesh)
{
	if (!Mesh)
	{
		return nullptr;
	}
	if (USGClipAnimInstance* Existing = Cast<USGClipAnimInstance>(Mesh->GetAnimInstance()))
	{
		return Existing;
	}
	Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Mesh->SetAnimInstanceClass(USGClipAnimInstance::StaticClass());
	return Cast<USGClipAnimInstance>(Mesh->GetAnimInstance());
}

FAnimInstanceProxy* USGClipAnimInstance::CreateAnimInstanceProxy()
{
	return new FSGClipAnimInstanceProxy(this);
}

void USGClipAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FSGClipAnimInstanceProxy*>(InProxy);
}

// =============================================================================================
// Worker thread (proxy)
// =============================================================================================

void FSGClipAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	const USGClipAnimInstance* Instance = CastChecked<USGClipAnimInstance>(InAnimInstance);
	if (Instance->BaseRequestSerial != BaseSerial)
	{
		BaseSerial = Instance->BaseRequestSerial;
		Base = Instance->RequestedBase;
		bBaseLooping = Instance->bRequestedBaseLooping;
		BaseTime = 0.0f;
	}
	if (Instance->AdditiveRequestSerial != AdditiveSerial)
	{
		AdditiveSerial = Instance->AdditiveRequestSerial;
		Additive = Instance->RequestedAdditive;
		AdditiveTime = 0.0f;
	}
}

void FSGClipAnimInstanceProxy::Update(float DeltaSeconds)
{
	FAnimInstanceProxy::Update(DeltaSeconds);

	if (Base)
	{
		const float Length = Base->GetPlayLength();
		BaseTime += DeltaSeconds;
		BaseTime = (bBaseLooping && Length > 0.0f) ? FMath::Fmod(BaseTime, Length) : FMath::Min(BaseTime, Length);
	}

	AdditiveWeight = 0.0f;
	if (Additive)
	{
		const float Length = Additive->GetPlayLength();
		AdditiveTime += DeltaSeconds;
		if (AdditiveTime >= Length)
		{
			Additive = nullptr; // done: back to the plain base pose
		}
		else
		{
			// Short fade in/out so the reaction doesn't pop.
			AdditiveWeight = FMath::Clamp(FMath::Min(AdditiveTime / BlendInSeconds, (Length - AdditiveTime) / BlendOutSeconds), 0.0f, 1.0f);
		}
	}
}

bool FSGClipAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	if (!Base)
	{
		Output.ResetToRefPose();
		return true;
	}

	FAnimationPoseData BasePoseData(Output);
	Base->GetAnimationPose(BasePoseData, FAnimExtractContext(double(BaseTime), /*bExtractRootMotion*/ false));

	if (Additive && AdditiveWeight > 0.0f)
	{
		// An additive clip yields a DELTA pose; it is added on top of the base with a weight
		// (exactly what an Anim Blueprint's "Apply Additive" node does).
		FPoseContext AdditivePose(this, /*bInExpectsAdditivePose*/ true);
		AdditivePose.ResetToAdditiveIdentity();
		FAnimationPoseData AdditivePoseData(AdditivePose);
		Additive->GetAnimationPose(AdditivePoseData, FAnimExtractContext(double(AdditiveTime), false));
		FAnimationRuntime::AccumulateAdditivePose(BasePoseData, AdditivePoseData, AdditiveWeight, Additive->GetAdditiveAnimType());
		Output.Pose.NormalizeRotations();
	}
	return true;
}
