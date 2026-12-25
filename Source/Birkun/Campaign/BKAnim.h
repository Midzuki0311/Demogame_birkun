// Bir kun: own animation. Walk and run clips are mixed by speed, both hands are put on the gun, the dead move in their own way

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "BKAnim.generated.h"

class UAnimSequence;

enum class EBKRig : uint8
{
	Person,
	Zombie,
	Arms,
	Seat,
	Face
};

struct FBKLayer
{
	const UAnimSequence* Clip = nullptr;
	float Time = 0.0f;
	float Weight = 0.0f;
	float Rate = 1.0f;
	bool bLoop = true;
};

/** Everything the worker thread needs for one pose */
struct FBKFrame
{
	EBKRig Rig = EBKRig::Person;
	TArray<FBKLayer> Base;
	FBKLayer Hold;
	FBKLayer Action;
	bool bActionFull = false;
	float HoldAlpha = 0.0f;
	float Pitch = 0.0f;
	float Yaw = 0.0f;
	float Lean = 0.0f;
	float Side = 0.0f;
	float Crouch = 0.0f;
	float LeftAlpha = 0.0f;
	FTransform Left = FTransform::Identity;
	FTransform Gun = FTransform::Identity;
	float Clock = 0.0f;
	float Seed = 0.0f;
	float Reach = 0.0f;
	float Bend = 0.0f;
	FVector Flinch = FVector::ZeroVector;
	bool bWheel = false;
	bool bPistol = false;
	FVector Guard = FVector::ZeroVector;
	TArray<FTransform> Lead;
	TArray<int32> Map;
	float Jaw = 0.0f;
	FQuat Skull = FQuat::Identity;
};

UCLASS(Transient)
class BIRKUN_API UBKAnim : public UAnimInstance
{
	GENERATED_BODY()

public:

	/** Sequence by its short name, like Rifle/Jog/MF_Rifle_Jog_Fwd */
	static UAnimSequence* Clip(const TCHAR* Name);

	/** Where the hand holds the gun, relative to the hand bone */
	static FTransform Grip();

	/** Where the left hand has to be on the gun. Guard is the middle of the handguard */
	static FTransform LeftHand(bool bPistol, const FVector& Guard);

	void Play(const TCHAR* Name, float Rate = 1.0f, bool bFull = false, bool bStay = false, float Start = 0.0f, float Fade = 0.14f);
	void StopAction(float Fade = 0.2f);
	bool IsActing() const { return Frame.Action.Clip != nullptr && !bActionOut; }
	void Flinch(const FVector& WorldDirection, float Force);

	EBKRig Rig = EBKRig::Person;

	/** 0 empty hands, 1 long gun, 2 pistol */
	int32 Stance = 0;
	FVector Guard = FVector(0.0f, 27.0f, -2.0f);
	bool bAim = false;
	float AimPitch = 0.0f;
	float AimYaw = 0.0f;
	bool bCrouch = false;
	bool bReach = false;
	bool bWheel = false;
	float Seed = 0.0f;

	/** Arms only: the gun and the left hand relative to it */
	FTransform ArmsGun = FTransform::Identity;
	FTransform ArmsLeft = FTransform::Identity;
	bool bPalms = false;

	/** Face only: the body it sits on */
	TWeakObjectPtr<USkeletalMeshComponent> Lead;

	FBKFrame Frame;

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:

	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	void Want(const TCHAR* Name, float Rate);

	FString Current;
	bool bActionOut = false;
	bool bActionStay = false;
	float ActionFade = 0.15f;
	FVector LastVelocity = FVector::ZeroVector;
	FVector SmoothAccel = FVector::ZeroVector;
};
