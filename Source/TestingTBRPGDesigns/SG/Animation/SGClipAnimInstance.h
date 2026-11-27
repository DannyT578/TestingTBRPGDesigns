#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SGClipAnimInstance.generated.h"

class UAnimationAsset;
class UAnimSequence;
class UAnimSequenceBase;

/**
 * Worker-thread side of USGClipAnimInstance. Unreal updates and evaluates animation on worker threads
 * through a "proxy"; the game thread only posts requests (PreUpdate copies them across once per frame).
 * Same pattern as the engine's own single-node instance.
 */
USTRUCT()
struct FSGClipAnimInstanceProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FSGClipAnimInstanceProxy() = default;
	explicit FSGClipAnimInstanceProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

protected:
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	TObjectPtr<UAnimSequenceBase> Base;
	bool bBaseLooping = true;
	float BaseTime = 0.0f;
	int32 BaseSerial = INDEX_NONE;

	TObjectPtr<UAnimSequence> Additive;
	float AdditiveTime = 0.0f;
	float AdditiveWeight = 0.0f;
	int32 AdditiveSerial = INDEX_NONE;
	float BlendInSeconds = 0.08f;
	float BlendOutSeconds = 0.2f;
};

/**
 * Plays one clip at a time (a loop like idle, or a one-shot like attack/death that holds its last
 * frame) and can layer an ADDITIVE clip on top of it.
 *
 * Why it exists: Paragon's hit reactions are additive animations (they store "how far to lean back",
 * not a full pose), and the engine's single-node playback can't play those (it warns, and they break in
 * packaged builds). The usual answer is an Animation Blueprint with a slot + Apply Additive node; this
 * does the same in ~100 lines of C++ with no asset, so any battle unit can use it without per-skeleton
 * Anim Blueprints. A real Anim Blueprint (locomotion, montages, notifies) replaces it when a unit needs one.
 */
UCLASS(Transient, NotBlueprintable)
class TESTINGTBRPGDESIGNS_API USGClipAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Switches the base clip. Looping clips repeat; one-shots stop on their last frame. */
	void PlayBase(UAnimationAsset* Clip, bool bLoop);

	/** Layers an additive clip over the base once (blends in and out). */
	void PlayAdditive(UAnimationAsset* Clip);

	/** True if Clip is a valid additive animation (must go through PlayAdditive). */
	static bool IsAdditive(const UAnimationAsset* Clip);

	/** Play length of a clip, or Fallback when it has none. */
	static float GetClipLength(const UAnimationAsset* Clip, float Fallback = 1.0f);

	/** Sets this instance up on a mesh (replacing any Anim Blueprint) and returns it. */
	static USGClipAnimInstance* InstallOn(class USkeletalMeshComponent* Mesh);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	friend struct FSGClipAnimInstanceProxy;

	// Requests from the game thread; the serials tell the proxy "this is new, restart the clip".
	UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> RequestedBase;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> RequestedAdditive;
	bool bRequestedBaseLooping = true;
	int32 BaseRequestSerial = 0;
	int32 AdditiveRequestSerial = 0;
};
