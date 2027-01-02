// Bir kun: own animation

#include "BKAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "TwoBoneIK.h"

static TAutoConsoleVariable<float> CVarBendA(TEXT("bk.BendA"), 34.0f, TEXT("Fingers of the left hand"));
static TAutoConsoleVariable<float> CVarBendB(TEXT("bk.BendB"), 46.0f, TEXT("Fingers of the left hand"));
static TAutoConsoleVariable<float> CVarBendC(TEXT("bk.BendC"), 28.0f, TEXT("Fingers of the left hand"));

static TAutoConsoleVariable<float> CVarThumb(TEXT("bk.Thumb"), 48.0f, TEXT("Left hand: the thumb goes down to the gun"));
static TAutoConsoleVariable<float> CVarPalmA(TEXT("bk.PalmA"), 0.75f, TEXT("Left hand: how much the fingers go across the gun"));
static TAutoConsoleVariable<float> CVarPalmB(TEXT("bk.PalmB"), 0.10f, TEXT("Left hand: fingers up"));
static TAutoConsoleVariable<float> CVarPalmC(TEXT("bk.PalmC"), 0.35f, TEXT("Left hand: the palm leans to the right"));
static TAutoConsoleVariable<float> CVarPalmD(TEXT("bk.PalmD"), 4.2f, TEXT("Left hand: distance from the middle of the gun to the hand bones"));

namespace BKRig
{
	/** A pose that can be bent in component space */
	struct FRig
	{
		FCompactPose& P;
		const FBoneContainer& BC;
		TArray<FTransform, TInlineAllocator<160>> CS;

		explicit FRig(FCompactPose& InPose)
			: P(InPose)
			, BC(InPose.GetBoneContainer())
		{
			CS.SetNum(P.GetNumBones());
			Rebuild(0);
		}

		int32 Parent(int32 Bone) const
		{
			return BC.GetParentBoneIndex(FCompactPoseBoneIndex(Bone)).GetInt();
		}

		void Rebuild(int32 From)
		{
			for (int32 i = From; i < CS.Num(); ++i)
			{
				const int32 Up = Parent(i);
				CS[i] = Up == INDEX_NONE ? P[FCompactPoseBoneIndex(i)] : P[FCompactPoseBoneIndex(i)] * CS[Up];
			}
		}

		int32 Find(const FName& Name) const
		{
			const int32 Mesh = BC.GetPoseBoneIndexForBoneName(Name);
			return Mesh == INDEX_NONE ? INDEX_NONE : BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh)).GetInt();
		}

		void Set(int32 Bone, const FTransform& New)
		{
			const int32 Up = Parent(Bone);
			P[FCompactPoseBoneIndex(Bone)] = Up == INDEX_NONE ? New : New.GetRelativeTransform(CS[Up]);
			P[FCompactPoseBoneIndex(Bone)].NormalizeRotation();
			Rebuild(Bone);
		}

		/** Turns a bone around an axis of the whole body */
		void Turn(const FName& Name, const FVector& Axis, float Degrees)
		{
			const int32 Bone = Find(Name);
			if (Bone != INDEX_NONE && FMath::Abs(Degrees) > 0.01f)
			{
				FTransform New = CS[Bone];
				New.SetRotation((FQuat(Axis, FMath::DegreesToRadians(Degrees)) * New.GetRotation()).GetNormalized());
				Set(Bone, New);
			}
		}

		/** Moves the end of a limb to the target. Without a rotation the end keeps its angle to the limb */
		void Limb(const FName& Root, const FName& Joint, const FName& End, const FVector& Target, const FVector& Pole, float Alpha, const FQuat* Rotation = nullptr)
		{
			const int32 A = Find(Root), B = Find(Joint), C = Find(End);
			if (A == INDEX_NONE || B == INDEX_NONE || C == INDEX_NONE || Alpha <= 0.001f)
			{
				return;
			}
			FTransform TA = CS[A], TB = CS[B], TC = CS[C];
			const FQuat Kept = TB.GetRotation().Inverse() * TC.GetRotation();
			const FQuat Before = TC.GetRotation();
			AnimationCore::SolveTwoBoneIK(TA, TB, TC, Pole, FMath::Lerp(TC.GetLocation(), Target, Alpha), false, 1.0, 1.0);
			TC.SetRotation(Rotation ? FQuat::Slerp(Before, *Rotation, Alpha) : (TB.GetRotation() * Kept).GetNormalized());
			Set(A, TA);
			Set(B, TB);
			Set(C, TC);
		}

		/** Bends the fingers of the left hand around a thing. Angles are for the three joints */
		void Wrap(const float (&Angles)[3], float Amount)
		{
			static const FName Fingers[4][3] = {
				{ TEXT("index_01_l"), TEXT("index_02_l"), TEXT("index_03_l") }, { TEXT("middle_01_l"), TEXT("middle_02_l"), TEXT("middle_03_l") },
				{ TEXT("ring_01_l"), TEXT("ring_02_l"), TEXT("ring_03_l") }, { TEXT("pinky_01_l"), TEXT("pinky_02_l"), TEXT("pinky_03_l") } };
			static const FName Thumb[3] = { TEXT("thumb_01_l"), TEXT("thumb_02_l"), TEXT("thumb_03_l") };
			const FVector Across = (At(Fingers[3][0]) - At(Fingers[0][0])).GetSafeNormal();
			if (Across.IsNearlyZero() || Amount < 0.01f)
			{
				return;
			}
			for (int32 i = 0; i < 4; ++i)
			{
				for (int32 k = 0; k < 3; ++k)
				{
					Turn(Fingers[i][k], Across, -Angles[k] * Amount * (1.0f + 0.07f * i));
				}
			}
			const FVector Along = (At(Fingers[1][0]) - At(TEXT("hand_l"))).GetSafeNormal();
			// the thumb lies along the barrel
			Turn(Thumb[0], Across, CVarThumb.GetValueOnAnyThread() * Amount);
			Turn(Thumb[0], Along, -8.0f * Amount);
			Turn(Thumb[1], Across, 6.0f * Amount);
			Turn(Thumb[2], Across, 10.0f * Amount);
		}

		/** Place of a finger relative to the hand in the pose the model was made in */
		FVector InHand(const FName& Name, int32 Hand) const
		{
			FTransform Out = FTransform::Identity;
			for (int32 i = Find(Name); i != INDEX_NONE && i != Hand; i = Parent(i))
			{
				Out = Out * BC.GetRefPoseTransform(FCompactPoseBoneIndex(i));
			}
			return Out.GetLocation();
		}

		/** The left hand under the gun: the palm looks up, the fingers go across the barrel. Works for any skeleton */
		FTransform Support(const FTransform& Gun, const FVector& Guard) const
		{
			const int32 Hand = Find(TEXT("hand_l"));
			if (Hand == INDEX_NONE)
			{
				return Gun;
			}
			const FVector Middle = InHand(TEXT("middle_01_l"), Hand);
			const FVector Along = Middle.GetSafeNormal();
			const FVector Across = (InHand(TEXT("pinky_01_l"), Hand) - InHand(TEXT("index_01_l"), Hand)).GetSafeNormal();
			const FVector Palm = FVector::CrossProduct(Along, Across).GetSafeNormal();
			const FQuat Mine = FRotationMatrix::MakeFromXZ(Along, Palm).ToQuat();
			const FVector Fingers = FVector(-CVarPalmA.GetValueOnAnyThread(), 1.0f, CVarPalmB.GetValueOnAnyThread()).GetSafeNormal();
			const FVector Up = FVector(-CVarPalmC.GetValueOnAnyThread(), 0.0f, 1.0f).GetSafeNormal();
			const FQuat Goal = FRotationMatrix::MakeFromXZ(Fingers, Up).ToQuat() * Mine.Inverse();
			const FVector Centre = Middle * 0.78f + Palm * CVarPalmD.GetValueOnAnyThread();
			return FTransform(Goal, Guard - Goal.RotateVector(Centre)) * Gun;
		}

		FVector At(const FName& Name) const
		{
			const int32 Bone = Find(Name);
			return Bone == INDEX_NONE ? FVector::ZeroVector : CS[Bone].GetLocation();
		}
	};

	void Sample(FPoseContext& Out, const FBKLayer& Layer)
	{
		FAnimationPoseData Data(Out);
		const FAnimExtractContext Context(static_cast<double>(Layer.Time), true, {}, Layer.bLoop);
		Layer.Clip->GetBonePose(Data, Context);
	}

	void Mix(FCompactPose& A, const FCompactPose& B, float Alpha)
	{
		for (const FCompactPoseBoneIndex Bone : A.ForEachBoneIndex())
		{
			FTransform New;
			New.Blend(A[Bone], B[Bone], Alpha);
			A[Bone] = New;
		}
	}

	float Wave(float Time, float Seed)
	{
		return FMath::PerlinNoise1D(Time + Seed * 13.7f);
	}

	const FName Pelvis(TEXT("pelvis")), S1(TEXT("spine_01")), S3(TEXT("spine_03")), S5(TEXT("spine_05")), Neck(TEXT("neck_01")), Head(TEXT("head"));
	const FName ArmL[3] = { TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l") };
	const FName ArmR[3] = { TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r") };
	const FName LegL[3] = { TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l") };
	const FName LegR[3] = { TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r") };
	const FVector X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);	// the mesh looks along +Y, its left side is +X
}

struct FBKAnimProxy : public FAnimInstanceProxy
{
	explicit FBKAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	FBKFrame F;

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		F = CastChecked<UBKAnim>(Instance)->Frame;
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		using namespace BKRig;
		Output.ResetToRefPose();
		float Sum = 0.0f;
		for (const FBKLayer& Layer : F.Base)
		{
			if (!Layer.Clip || Layer.Weight <= 0.001f)
			{
				continue;
			}
			if (Sum <= 0.0f)
			{
				Sample(Output, Layer);
				Sum = Layer.Weight;
			}
			else
			{
				FPoseContext Other(Output);
				Sample(Other, Layer);
				Sum += Layer.Weight;
				Mix(Output.Pose, Other.Pose, Layer.Weight / Sum);
			}
		}

		const float Act = F.Action.Clip ? F.Action.Weight : 0.0f;
		float Hold = F.HoldAlpha;
		if (Act > 0.001f && F.bActionFull)
		{
			FPoseContext Other(Output);
			Sample(Other, F.Action);
			Mix(Output.Pose, Other.Pose, Act);
			Hold *= 1.0f - Act;
		}

		FRig R(Output.Pose);
		if (R.Find(Head) == INDEX_NONE)
		{
			return true;
		}
		switch (F.Rig)
		{
		case EBKRig::Person: Person(Output, R, Hold, Act); break;
		case EBKRig::Zombie: Zombie(R, 1.0f - Act); break;
		case EBKRig::Arms: Arms(Output, R); break;
		case EBKRig::Seat: Seat(R); break;
		case EBKRig::Face: Face(R); break;
		}
		return true;
	}

	void Squat(BKRig::FRig& R, float Down, float Back)
	{
		using namespace BKRig;
		const int32 P = R.Find(Pelvis), FL = R.Find(LegL[2]), FR = R.Find(LegR[2]);
		if (P == INDEX_NONE || FL == INDEX_NONE || FR == INDEX_NONE)
		{
			return;
		}
		const FTransform L = R.CS[FL], Q = R.CS[FR];
		const FVector KL = R.At(LegL[1]), KR = R.At(LegR[1]);
		FTransform New = R.CS[P];
		New.AddToTranslation(FVector(0, -Back, -Down));
		R.Set(P, New);
		const FQuat RL = L.GetRotation(), RR = Q.GetRotation();
		R.Limb(LegL[0], LegL[1], LegL[2], L.GetLocation(), KL + FVector(8, 60, 0), 1.0f, &RL);
		R.Limb(LegR[0], LegR[1], LegR[2], Q.GetLocation(), KR + FVector(-8, 60, 0), 1.0f, &RR);
	}

	void Person(FPoseContext& Output, BKRig::FRig& R, float Hold, float Act)
	{
		using namespace BKRig;
		if (F.Crouch > 0.01f)
		{
			Squat(R, 34.0f * F.Crouch, 9.0f * F.Crouch);
		}
		R.Turn(S1, X, -F.Lean - 12.0f * F.Crouch);
		R.Turn(S1, Y, F.Side);

		if (Hold > 0.01f && F.Hold.Clip)
		{
			// the body above the belt takes the shooting stance, or the action like a reload
			FPoseContext Other(Output);
			Sample(Other, F.Hold);
			if (Act > 0.001f && !F.bActionFull)
			{
				FPoseContext Doing(Output);
				Sample(Doing, F.Action);
				Mix(Other.Pose, Doing.Pose, Act);
			}
			const FRig H(Other.Pose);
			const int32 First = R.Find(S1);
			const FQuat Want = FQuat::Slerp(R.CS[First].GetRotation(), H.CS[First].GetRotation(), Hold);
			const int32 Fists[2] = { R.Find(ArmL[2]), R.Find(ArmR[2]) };
			TArray<uint8, TInlineAllocator<160>> Upper;		// 1 above the belt, 2 fingers
			Upper.SetNumZeroed(R.CS.Num());
			for (int32 i = First; i < R.CS.Num(); ++i)
			{
				const int32 Up = R.Parent(i);
				Upper[i] = i == First ? 1 : Up == INDEX_NONE ? 0 : Up == Fists[0] || Up == Fists[1] ? (Upper[Up] ? 2 : 0) : Upper[Up];
				if (Upper[i] && i != First)
				{
					const FCompactPoseBoneIndex Bone(i);
					FTransform New;
					New.Blend(R.P[Bone], Other.Pose[Bone], Upper[i] == 2 ? 1.0f : Hold);		// the fingers never let the gun go
					R.P[Bone] = New;
				}
			}
			FTransform Belt = R.CS[First];
			Belt.SetRotation(Want);
			R.Set(First, Belt);
			R.Turn(S1, X, -F.Lean * 0.6f - 9.0f * F.Crouch);
			R.Turn(S3, X, 9.0f * F.Crouch * Hold);
		}
		// breathing keeps a standing person alive
		R.Turn(S3, X, FMath::Sin(F.Clock * 1.7f + F.Seed) * 0.6f);
		if (F.Raise > 0.01f)
		{
			const int32 Hand = R.Find(ArmR[2]);
			if (Hand != INDEX_NONE)
			{
				const FVector Was = R.CS[Hand].GetLocation();
				R.Limb(ArmR[0], ArmR[1], ArmR[2], FMath::Lerp(Was, FVector(-15, 33, 121), F.Raise), FVector(-48, 4, 92), 1.0f);
			}
		}

		R.Turn(S1, Z, F.Yaw * 0.3f);
		R.Turn(S3, Z, F.Yaw * 0.4f);
		R.Turn(S5, Z, F.Yaw * 0.3f);
		R.Turn(S1, X, F.Pitch * 0.2f);
		R.Turn(S3, X, F.Pitch * 0.35f);
		R.Turn(S5, X, F.Pitch * 0.45f);
		if (!F.Flinch.IsNearlyZero(0.1))
		{
			R.Turn(S3, X, F.Flinch.X);
			R.Turn(S3, Y, F.Flinch.Y);
		}

		// the head looks around by itself while nothing happens
		const float Calm = (1.0f - F.Shoulder) * (1.0f - Act);
		R.Turn(Neck, Z, Wave(F.Clock * 0.35f, F.Seed) * 26.0f * Calm);
		R.Turn(Head, Z, Wave(F.Clock * 0.35f, F.Seed) * 22.0f * Calm);
		R.Turn(Head, X, (7.0f + Wave(F.Clock * 0.5f, F.Seed + 4.0f) * 8.0f) * Calm);
		if (F.LeftAlpha > 0.01f && F.Hold.Clip)
		{
			HoldGun(R, F.LeftAlpha * (1.0f - Act));
		}
	}

	/** Puts the gun where a trained man would hold it: lowered across the chest, at the shoulder, or tight to the body on the run. Both hands follow the gun */
	void HoldGun(BKRig::FRig& R, float Amount)
	{
		using namespace BKRig;
		if (Amount < 0.01f || R.Find(ArmR[2]) == INDEX_NONE || R.Find(ArmL[2]) == INDEX_NONE)
		{
			return;
		}
		auto Pointing = [](const FVector& Way, float Roll) -> FQuat
		{
			const FQuat Look = FRotationMatrix::MakeFromYZ(Way.GetSafeNormal(), FVector::UpVector).ToQuat();
			return (Look * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(Roll))).GetNormalized();
		};
		FVector ShR = R.At(ArmR[0]), ShL = R.At(ArmL[0]);
		FVector Across = ShL - ShR;
		Across.Z = 0.0;
		Across.Normalize();
		const FVector Front = FVector::CrossProduct(FVector::UpVector, Across);
		const FVector Chest = (ShL + ShR) * 0.5;
		const bool bStock = F.Butt > 15.0f && !F.bPistol;
		const float Swing = FMath::Sin(F.Stride), Hop = FMath::Abs(FMath::Cos(F.Stride));

		// lowered
		const FVector LowWay = bStock ? Front * 0.62f + Across * 0.60f - Z * 0.50f : Front * 0.80f + Across * 0.18f - Z * 0.58f;
		const FVector LowAt = Chest + (bStock ? Across * -3.0f + Front * 25.0f - Z * 17.0f : Across * -3.0f + Front * 31.0f - Z * 21.0f);
		FQuat Turn = Pointing(LowWay, bStock ? -8.0f : 0.0f);
		FVector At = LowAt + FVector(0, 0, FMath::Sin(F.Clock * 1.7f + F.Seed) * 0.5f);

		// on the run
		if (F.Run > 0.01f)
		{
			const FVector RunWay = bStock ? Across * 0.82f + Front * 0.34f + Z * (0.34f + 0.05f * Swing) : Front * 0.55f + Across * 0.42f + Z * 0.62f;
			const FVector RunAt = Chest + (bStock ? Across * (-11.0f + Swing * 3.0f) + Front * 21.0f - Z * (21.0f - Hop * 2.5f) : Across * (-13.0f + Swing * 4.0f) + Front * 24.0f - Z * (17.0f - Hop * 2.5f));
			Turn = FQuat::Slerp(Turn, Pointing(RunWay, bStock ? 14.0f : 0.0f), F.Run);
			At = FMath::Lerp(At, RunAt, F.Run);
		}

		// at the shoulder: the barrel looks exactly where the eyes look
		if (F.Shoulder > 0.01f)
		{
			const float Yaw = FMath::DegreesToRadians(F.Yaw), Pitch = FMath::DegreesToRadians(F.Pitch);
			const FVector Way(-FMath::Sin(Yaw) * FMath::Cos(Pitch), FMath::Cos(Yaw) * FMath::Cos(Pitch), FMath::Sin(Pitch));
			const FQuat Aim = Pointing(Way, 0.0f);
			const FVector Up = Aim.RotateVector(Z), Right = Aim.RotateVector(X) * -1.0f;
			R.Turn(Head, Y, (bStock ? 9.0f : 3.0f) * F.Shoulder * Amount);
			R.Turn(Neck, X, -5.0f * F.Shoulder * Amount);
			const FVector Skull = R.At(Head);
			const FVector Eye = Skull + Way * 9.0f + Up * 7.5f;
			FVector AimAt;
			if (bStock)
			{
				const FVector Pocket = ShR + Across * 4.5f + Front * 9.0f + Z * 1.0f;
				AimAt = Pocket + Way * F.Butt;
				// the stock slides up until the sight is before the eye
				const float Need = static_cast<float>(FVector::DotProduct(Eye - (AimAt + Up * F.Rear.Z), Up)) - 3.0f;
				AimAt += Up * FMath::Clamp(Need, -4.0f, 9.0f);
			}
			else
			{
				AimAt = Eye + Way * (F.bPistol ? 46.0f : 40.0f) - Up * (F.Rear.Z + 3.5f) + Right * 1.5f;
			}
			Turn = FQuat::Slerp(Turn, Aim, F.Shoulder);
			At = FMath::Lerp(At, AimAt, F.Shoulder);
		}

		FVector Palm = F.Guard;
		if (F.Load >= 0.0f)
		{
			// the left hand takes the old magazine out and brings a new one
			const float T = F.Load;
			auto Part = [T](float A, float B) { return FMath::SmoothStep(A, B, T); };
			const float Tilt = Part(0.0f, 0.14f) * (1.0f - Part(0.84f, 1.0f));
			Turn = (Turn * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-20.0f * Tilt)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(12.0f * Tilt))).GetNormalized();
			At -= Z * 7.0f * Tilt;
			const FVector Away = F.Magazine + FVector(12.0f, -12.0f, -30.0f);
			Palm = F.bShells ? UBKAnim::Feed(T, F.Guard, F.Magazine) : T < 0.18f ? FMath::Lerp(F.Guard, F.Magazine, Part(0.0f, 0.18f)) : T < 0.40f ? FMath::Lerp(F.Magazine, Away, Part(0.22f, 0.40f)) : T < 0.64f ? FMath::Lerp(Away, F.Magazine, Part(0.42f, 0.64f)) : FMath::Lerp(F.Magazine, F.Guard, Part(0.72f, 0.92f));
		}

		const FTransform Gun(Turn, At);
		const FTransform Right = UBKAnim::Grip().Inverse() * Gun;
		const FQuat QR = Right.GetRotation();
		R.Limb(ArmR[0], ArmR[1], ArmR[2], Right.GetLocation(), ShR - Across * 26.0f - Front * 14.0f - Z * 34.0f, Amount, &QR);

		// the left hand goes as far along the barrel as the arm lets
		const float Long = static_cast<float>(FVector::Dist(R.At(ArmL[0]), R.At(ArmL[1])) + FVector::Dist(R.At(ArmL[1]), R.At(ArmL[2]))) * 0.985f;
		const FTransform Real = UBKAnim::Grip() * R.CS[R.Find(ArmR[2])];
		const FTransform Held = Amount > 0.98f ? Real : Gun;
		FTransform Left = F.bPistol && F.Load < 0.0f ? F.Left * Held : R.Support(Held, Palm);
		for (int32 i = 0; i < 12 && !F.bPistol && Palm.Y > 7.0f && FVector::Dist(Left.GetLocation(), R.At(ArmL[0])) > Long; ++i)
		{
			Palm.Y -= 2.5f;
			Left = R.Support(Held, Palm);
		}
		const FQuat QL = Left.GetRotation();
		R.Limb(ArmL[0], ArmL[1], ArmL[2], Left.GetLocation(), ShL + Across * 16.0f + Front * 4.0f - Z * 42.0f, Amount, &QL);
		const float Bend[3] = { 30.0f, 42.0f, 25.0f };
		R.Wrap(Bend, Amount);
	}

	void Zombie(BKRig::FRig& R, float Amount)
	{
		using namespace BKRig;
		const float S = F.Seed, T = F.Clock;
		const bool bLeftLead = FMath::Frac(S * 3.17f) < 0.5f;
		// recorded movement of real actors needs only a little of our own
		const float Own = Amount * FMath::Lerp(1.0f, 0.28f, F.Real);
		R.Turn(Pelvis, Y, (bLeftLead ? 1.0f : -1.0f) * (3.0f + 3.0f * FMath::Frac(S * 7.3f)) * Own);
		R.Turn(S1, X, -F.Bend * 0.45f * Own);
		R.Turn(S3, X, -F.Bend * 0.55f * Own);
		R.Turn(S3, Y, (FMath::Frac(S * 5.1f) - 0.5f) * 26.0f * Own + Wave(T * 0.9f, S) * 4.0f * Amount + F.Side * Amount);
		R.Turn(S5, Z, Wave(T * 0.7f, S + 3.0f) * 9.0f * Amount);
		R.Turn(Neck, X, F.Bend * 0.55f * Own);
		R.Turn(Neck, Y, ((FMath::Frac(S * 9.7f) - 0.5f) * 38.0f + Wave(T * 1.1f, S + 5.0f) * 8.0f) * Amount);
		// the eyes stay on the victim
		R.Turn(Neck, Z, F.Yaw * 0.45f * Amount);
		R.Turn(Head, Z, F.Yaw * 0.45f * Amount);
		// sharp twitches from time to time
		const float Twitch = FMath::Pow(FMath::Max(0.0f, Wave(T * 1.9f, S + 9.0f)), 3.0f) * 60.0f * Amount;
		R.Turn(Head, Z, Twitch * (bLeftLead ? 1.0f : -1.0f));
		if (!F.Flinch.IsNearlyZero(0.1))
		{
			R.Turn(S1, X, F.Flinch.X * 0.6f);
			R.Turn(S3, X, F.Flinch.X * 0.6f);
			R.Turn(S3, Y, F.Flinch.Y);
			R.Turn(Neck, X, F.Flinch.X * 0.5f);
		}
		const float Reach = F.Reach * FMath::Lerp(1.0f, 0.62f, F.Real);
		if (Reach > 0.01f)
		{
			for (int32 i = 0; i < 2; ++i)
			{
				const FName* Arm = i ? ArmR : ArmL;
				const float Way = i ? -1.0f : 1.0f;
				const float Lead = (i == 0) == bLeftLead ? 1.0f : 0.55f;
				const FVector Shoulder = R.At(Arm[0]);
				const FVector Goal = Shoulder + FVector(Way * (-6.0f + Wave(T * 1.1f, S + i) * 14.0f), 34.0f + 14.0f * Lead + Wave(T * 1.5f, S + 2.0f + i) * 10.0f, (Lead > 0.9f ? -4.0f : -26.0f) + Wave(T * 1.2f, S + 4.0f + i) * 14.0f);
				R.Limb(Arm[0], Arm[1], Arm[2], Goal, Shoulder + FVector(Way * 30.0f, 10.0f, -30.0f), Reach * Lead * Amount);
			}
		}
		if (F.ClawTime >= 0.0f && F.ClawTime < 1.0f)
		{
			// the arm goes up and back, tears down across the victim and falls
			const float C = F.ClawTime;
			auto Path = [C](const FVector (&K)[4]) -> FVector
			{
				static const float At[4] = { 0.18f, 0.32f, 0.46f, 0.70f };
				if (C <= At[0]) { return K[0]; }
				for (int32 i = 1; i < 4; ++i)
				{
					if (C <= At[i])
					{
						const float U = (C - At[i - 1]) / (At[i] - At[i - 1]);
						return FMath::Lerp(K[i - 1], K[i], U * U * (3.0f - 2.0f * U));
					}
				}
				return K[3];
			};
			const float In = FMath::SmoothStep(0.0f, 0.16f, C) * (1.0f - FMath::SmoothStep(0.72f, 1.0f, C));
			const float Hit = FMath::SmoothStep(0.2f, 0.40f, C) * (1.0f - FMath::SmoothStep(0.55f, 1.0f, C));
			const float Cock = FMath::SmoothStep(0.0f, 0.18f, C) * (1.0f - FMath::SmoothStep(0.2f, 0.36f, C));
			const float Turn = F.Claw == 2 ? 0.0f : F.Claw == 1 ? -1.0f : 1.0f;
			R.Turn(S1, X, (Cock * 7.0f - Hit * 20.0f) * Amount);
			R.Turn(S3, X, (Cock * 5.0f - Hit * 14.0f) * Amount);
			R.Turn(S3, Z, Turn * (Hit * 26.0f - Cock * 20.0f) * Amount);
			R.Turn(Neck, X, Hit * 22.0f * Amount);
			for (int32 i = 0; i < 2; ++i)
			{
				if (F.Claw != 2 && F.Claw != 1 - i)
				{
					continue;
				}
				const FName* Arm = i ? ArmR : ArmL;
				const float Way = i ? -1.0f : 1.0f;
				const FVector Keys[4] = { FVector(Way * 20.0f, -8.0f, 34.0f), FVector(Way * 6.0f, 34.0f, 30.0f), FVector(Way * -20.0f, 50.0f, -14.0f), FVector(Way * -14.0f, 26.0f, -44.0f) };
				const FVector Shoulder = R.At(Arm[0]);
				R.Limb(Arm[0], Arm[1], Arm[2], Shoulder + Path(Keys), Shoulder + FVector(Way * 42.0f, -6.0f, 6.0f), In * Amount);
			}
		}
	}

	void Arms(FPoseContext& Output, BKRig::FRig& R)
	{
		using namespace BKRig;
		const FTransform Right = UBKAnim::Grip().Inverse() * F.Gun;
		const FTransform Left = F.bPistol ? F.Left * F.Gun : R.Support(F.Gun, F.Guard);
		const FQuat QR = Right.GetRotation(), QL = Left.GetRotation();
		R.Limb(ArmR[0], ArmR[1], ArmR[2], Right.GetLocation(), FVector(-42.0f, 4.0f, 108.0f), 1.0f, &QR);
		R.Limb(ArmL[0], ArmL[1], ArmL[2], Left.GetLocation(), FVector(38.0f, 14.0f, 108.0f), F.LeftAlpha, &QL);
		const float Bend[3] = { CVarBendA.GetValueOnAnyThread(), CVarBendB.GetValueOnAnyThread(), CVarBendC.GetValueOnAnyThread() };
		R.Wrap(Bend, F.LeftAlpha);
	}

	void Face(BKRig::FRig& R)
	{
		using namespace BKRig;
		if (F.Lead.IsEmpty() || F.Map.IsEmpty())
		{
			return;
		}
		for (int32 i = 0; i < R.CS.Num(); ++i)
		{
			const FCompactPoseBoneIndex Bone(i);
			const int32 Mesh = R.BC.MakeMeshPoseIndex(Bone).GetInt();
			const int32 From = F.Map.IsValidIndex(Mesh) ? F.Map[Mesh] : INDEX_NONE;
			const int32 Up = R.Parent(i);
			if (F.Lead.IsValidIndex(From))
			{
				R.CS[i] = F.Lead[From];
				R.P[Bone] = Up == INDEX_NONE ? R.CS[i] : R.CS[i].GetRelativeTransform(R.CS[Up]);
			}
			else
			{
				R.CS[i] = Up == INDEX_NONE ? R.P[Bone] : R.P[Bone] * R.CS[Up];
			}
		}
		static const FName Jaw(TEXT("FACIAL_C_Jaw")), EyeL(TEXT("FACIAL_L_Eye")), EyeR(TEXT("FACIAL_R_Eye"));
		const int32 Skull = R.Find(Head);
		if (Skull == INDEX_NONE)
		{
			return;
		}
		// from ear to ear, wherever the head looks
		const FVector Ear = (R.CS[Skull].GetRotation() * F.Skull.Inverse()).RotateVector(X);
		R.Turn(Jaw, Ear, -F.Jaw);
		const float S = F.Seed;
		R.Turn(EyeL, Ear, (FMath::Frac(S * 3.3f) - 0.35f) * 26.0f);
		R.Turn(EyeR, Ear, (FMath::Frac(S * 6.1f) - 0.35f) * 16.0f);
	}

	void Seat(BKRig::FRig& R)
	{
		using namespace BKRig;
		const int32 P = R.Find(Pelvis), FL = R.Find(LegL[2]), FR = R.Find(LegR[2]);
		if (P == INDEX_NONE || FL == INDEX_NONE || FR == INDEX_NONE)
		{
			return;
		}
		const FQuat QL = R.CS[FL].GetRotation(), QR = R.CS[FR].GetRotation();
		FTransform New = R.CS[P];
		New.SetLocation(FVector(0, 0, 38));
		New.SetRotation(FQuat(X, FMath::DegreesToRadians(16.0f)) * New.GetRotation());
		R.Set(P, New);
		R.Limb(LegL[0], LegL[1], LegL[2], FVector(15, 60, 14), FVector(20, 50, 90), 1.0f, &QL);
		R.Limb(LegR[0], LegR[1], LegR[2], FVector(-13, 62, 14), FVector(-20, 50, 90), 1.0f, &QR);
		if (F.bWheel)
		{
			R.Limb(ArmL[0], ArmL[1], ArmL[2], FVector(16, 45, 82), FVector(45, 10, 60), 1.0f);
			R.Limb(ArmR[0], ArmR[1], ArmR[2], FVector(-16, 45, 82), FVector(-45, 10, 60), 1.0f);
		}
		else
		{
			R.Limb(ArmL[0], ArmL[1], ArmL[2], FVector(14, 30, 54), FVector(45, -10, 60), 1.0f);
			R.Limb(ArmR[0], ArmR[1], ArmR[2], FMath::Lerp(FVector(-16, 34, 64), FVector(-6, 19, 100), F.Sip), FMath::Lerp(FVector(-45, -10, 60), FVector(-42, 12, 62), F.Sip), 1.0f);
		}
		R.Turn(Head, Z, Wave(F.Clock * 0.25f, F.Seed) * 40.0f * (1.0f - F.Sip) * (F.Nod > 1.0f ? 0.1f : 1.0f));
		R.Turn(Head, X, -F.Nod);
		R.Turn(S3, X, -F.Nod * 0.45f);
	}
};

UAnimSequence* UBKAnim::Clip(const TCHAR* Name)
{
	static TMap<FString, UAnimSequence*> Known;
	const FString Key(Name);
	if (UAnimSequence** Found = Known.Find(Key))
	{
		return *Found;
	}
	FString Folder, Leaf;
	if (!Key.Split(TEXT("/"), &Folder, &Leaf, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		Leaf = Key;
	}
	UAnimSequence* New = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/%s.%s"), *Key, *Leaf));
	if (New)
	{
		New->AddToRoot();
	}
	Known.Add(Key, New);
	return New;
}

FTransform UBKAnim::Grip()
{
	return FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(-7.012f, 2.049f, 0.0f));
}

static TAutoConsoleVariable<float> CVarHandX(TEXT("bk.HandX"), 7.6f, TEXT("left hand on the gun, side"));
static TAutoConsoleVariable<float> CVarHandY(TEXT("bk.HandY"), -6.0f, TEXT("left hand on the gun, along"));
static TAutoConsoleVariable<float> CVarHandZ(TEXT("bk.HandZ"), 2.0f, TEXT("left hand on the gun, up"));

FTransform UBKAnim::LeftHand(bool bPistol, const FVector& InGuard)
{
	if (bPistol)
	{
		return FTransform(FQuat(-0.5114, -0.8475, 0.0477, 0.1338).GetNormalized(), FVector(6.6f, -3.4f, -4.6f));
	}
	return FTransform(FQuat(0.5724, 0.7626, -0.3009, -0.0151).GetNormalized(), InGuard + FVector(CVarHandX.GetValueOnAnyThread(), CVarHandY.GetValueOnAnyThread(), CVarHandZ.GetValueOnAnyThread()));
}

FVector UBKAnim::Feed(float T, const FVector& InGuard, const FVector& Port)
{
	const FVector Belt = Port + FVector(8.0f, -9.0f, -20.0f);
	if (T < 0.12f)
	{
		return FMath::Lerp(InGuard, Belt, FMath::SmoothStep(0.0f, 0.12f, T));
	}
	if (T > 0.84f)
	{
		return FMath::Lerp(Port, InGuard, FMath::SmoothStep(0.84f, 0.96f, T));
	}
	// three times from the belt to the port
	const float C = FMath::Frac((T - 0.12f) / 0.24f);
	const float In = T > 0.80f ? 1.0f : FMath::SmoothStep(0.05f, 0.5f, C) * (T < 0.60f ? 1.0f - FMath::SmoothStep(0.62f, 1.0f, C) : 1.0f);
	return FMath::Lerp(Belt, Port, In);
}

FAnimInstanceProxy* UBKAnim::CreateAnimInstanceProxy()
{
	return new FBKAnimProxy(this);
}

void UBKAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}

void UBKAnim::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	if (Seed <= 0.0f)
	{
		Seed = FMath::FRandRange(0.1f, 9.9f);
	}
}

void UBKAnim::Play(const TCHAR* Name, float Rate, bool bFull, bool bStay, float Start, float Fade)
{
	Frame.Action.Clip = Clip(Name);
	Frame.Action.Time = Start;
	Frame.Action.Rate = Rate;
	Frame.Action.bLoop = false;
	Frame.bActionFull = bFull;
	bActionStay = bStay;
	bActionOut = false;
	ActionFade = FMath::Max(0.02f, Fade);
}

void UBKAnim::StopAction(float Fade)
{
	bActionOut = true;
	ActionFade = FMath::Max(0.02f, Fade);
}

void UBKAnim::Flinch(const FVector& WorldDirection, float Force)
{
	if (const USkeletalMeshComponent* Mesh = GetSkelMeshComponent())
	{
		const FVector Local = Mesh->GetComponentTransform().InverseTransformVectorNoScale(WorldDirection.GetSafeNormal());
		Frame.Flinch += FVector(-Local.Y, Local.X, 0.0) * Force;
		Frame.Flinch = Frame.Flinch.GetClampedToMaxSize(38.0);
	}
}

void UBKAnim::Claw(int32 Which, float Rate)
{
	Frame.Claw = Which;
	Frame.ClawTime = 0.0f;
	ClawRate = Rate;
}

// clips made from motion capture, they stand on the place, so the speed is written here
struct FBKWalk
{
	const TCHAR* Name;
	float Speed;
};

static const FBKWalk BKWalks[] = {
	{ TEXT("Zombie/Walk01"), 49.0f }, { TEXT("Zombie/Walk02"), 86.0f }, { TEXT("Zombie/Walk03"), 76.0f }, { TEXT("Zombie/Walk04"), 75.0f }, { TEXT("Zombie/Walk05"), 42.0f }, { TEXT("Zombie/Walk06"), 47.0f },
	{ TEXT("Zombie/Walk07"), 71.0f }, { TEXT("Zombie/Walk08"), 61.0f }, { TEXT("Zombie/Walk09"), 51.0f }, { TEXT("Zombie/Walk10"), 61.0f }, { TEXT("Zombie/Walk11"), 116.0f } };
static const FBKWalk BKHurry[] = { { TEXT("Zombie/Walk11"), 116.0f }, { TEXT("Zombie/Walk02"), 86.0f }, { TEXT("Zombie/Walk03"), 76.0f }, { TEXT("Zombie/Walk04"), 75.0f }, { TEXT("Zombie/Walk07"), 71.0f } };
static const FBKWalk BKRuns[] = {
	{ TEXT("Zombie/Run04"), 363.0f }, { TEXT("Zombie/Run05"), 292.0f }, { TEXT("Zombie/Run06"), 354.0f }, { TEXT("Zombie/Run07"), 292.0f }, { TEXT("Zombie/Run01"), 363.0f }, { TEXT("Zombie/Run04"), 363.0f }, { TEXT("Zombie/Run07"), 292.0f }, { TEXT("Zombie/Run03"), 354.0f } };
static const TCHAR* const BKIdles[] = { TEXT("Zombie/Idle01"), TEXT("Zombie/Idle02"), TEXT("Zombie/Idle03"), TEXT("Zombie/Idle01") };

template<int32 N>
static const FBKWalk& BKPick(const FBKWalk (&From)[N], float Seed)
{
	return From[FMath::Clamp(FMath::FloorToInt32(FMath::Frac(Seed * 1.37f) * N), 0, N - 1)];
}

float UBKAnim::Shamble(float InSeed)
{
	return BKPick(BKWalks, InSeed).Speed * 1.12f;
}

void UBKAnim::Load(float Seconds)
{
	Frame.Load = 0.0f;
	LoadRate = 1.0f / FMath::Max(0.3f, Seconds);
}

// recorded steps of real people
static const FBKWalk BKSprints[] = { { TEXT("Human/Run01"), 436.0f }, { TEXT("Human/Run02"), 418.0f }, { TEXT("Human/Run03"), 370.0f } };
static const FBKWalk BKFlee[] = { { TEXT("Human/Run01"), 436.0f }, { TEXT("Human/Run02"), 418.0f }, { TEXT("Human/Run03"), 370.0f }, { TEXT("Human/Run04"), 317.0f }, { TEXT("Human/Run05"), 282.0f } };
static const FBKWalk BKStroll[] = { { TEXT("Human/Walk01"), 150.0f }, { TEXT("Human/Walk02"), 180.0f }, { TEXT("Human/Walk03"), 131.0f }, { TEXT("Human/Walk04"), 117.0f }, { TEXT("Human/Walk05"), 103.0f } };

/** The dead stand, walk and run with their own clips */
void UBKAnim::Roam(float Speed)
{
	Frame.Real = Clip(BKWalks[0].Name) ? 1.0f : 0.0f;
	Mixing = 0.34f;
	if (Speed < 9.0f)
	{
		Want(BKIdles[FMath::FloorToInt32(FMath::Frac(Seed * 2.71f) * 4.0f) & 3], 0.85f + 0.3f * FMath::Frac(Seed * 4.3f));
		return;
	}
	const bool bWasRun = Current.Contains(TEXT("Run"));
	const FBKWalk& Use = Speed > (bWasRun ? 190.0f : 225.0f) ? BKPick(BKRuns, Seed) : Speed > 105.0f ? BKPick(BKHurry, Seed) : BKPick(BKWalks, Seed);
	Want(Use.Name, FMath::Clamp(Speed / Use.Speed, 0.55f, 2.1f));
}

void UBKAnim::Want(const TCHAR* Name, float Rate)
{
	if (Current != Name)
	{
		UAnimSequence* New = Clip(Name);
		if (!New)
		{
			return;
		}
		// feet keep their rhythm when the direction changes
		float Phase = FMath::Frac(Seed);
		if (Frame.Base.Num() && Frame.Base.Last().Clip && !Current.IsEmpty())
		{
			Phase = Frame.Base.Last().Time / FMath::Max(0.01f, Frame.Base.Last().Clip->GetPlayLength());
		}
		Current = Name;
		FBKLayer Layer;
		Layer.Clip = New;
		Layer.Time = Phase * New->GetPlayLength();
		Layer.Weight = Frame.Base.Num() ? 0.0f : 1.0f;
		Frame.Base.Add(Layer);
		if (Frame.Base.Num() > 4)
		{
			Frame.Base.RemoveAt(0);
		}
	}
	Frame.Base.Last().Rate = Rate;
}

static float BKClipSpeed(UAnimSequence* Sequence)
{
	static TMap<UAnimSequence*, float> Known;
	if (const float* Found = Known.Find(Sequence))
	{
		return *Found;
	}
	const float Length = Sequence->GetPlayLength();
	const float Speed = Sequence->ExtractRootMotionFromRange(0.0, Length, FAnimExtractContext()).GetTranslation().Size2D() / FMath::Max(0.01f, Length);
	return Known.Add(Sequence, Speed);
}

void UBKAnim::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const float DT = FMath::Min(DeltaSeconds, 0.1f);
	Frame.Rig = Rig;
	Frame.Seed = Seed;
	Frame.Clock += DT;
	Frame.bWheel = bWheel;
	if (Rig == EBKRig::Face)
	{
		const USkeletalMeshComponent* Me = GetSkelMeshComponent();
		const USkeletalMeshComponent* Body = Lead.Get();
		if (!Me || !Body || !Me->GetSkeletalMeshAsset() || !Body->GetSkeletalMeshAsset())
		{
			return;
		}
		Frame.Lead = Body->GetComponentSpaceTransforms();
		if (Frame.Map.IsEmpty())
		{
			const FReferenceSkeleton& Mine = Me->GetSkeletalMeshAsset()->GetRefSkeleton();
			for (int32 i = 0; i < Mine.GetNum(); ++i)
			{
				Frame.Map.Add(Body->GetBoneIndex(Mine.GetBoneName(i)));
			}
			FTransform Rest = FTransform::Identity;
			for (int32 i = Mine.FindBoneIndex(TEXT("head")); i != INDEX_NONE; i = Mine.GetParentIndex(i))
			{
				Rest = Rest * Mine.GetRefBonePose()[i];
			}
			Frame.Skull = Rest.GetRotation();
		}
		const UBKAnim* Whole = Cast<UBKAnim>(Body->GetAnimInstance());
		const float Want = 7.0f + 5.0f * FMath::Frac(Seed * 1.7f) + 3.0f * FMath::Sin(Frame.Clock * (1.6f + Seed * 0.1f)) + (Whole && Whole->bReach ? 9.0f + 5.0f * FMath::Sin(Frame.Clock * 7.0f + Seed) : 0.0f);
		Frame.Jaw = FMath::FInterpTo(Frame.Jaw, Want, DT, 8.0f);
		return;
	}

	const ACharacter* Owner = Cast<ACharacter>(GetOwningActor());
	const FVector World = Owner ? Owner->GetVelocity() : FVector::ZeroVector;
	const FVector Local = Owner ? Owner->GetActorRotation().UnrotateVector(World) : FVector::ZeroVector;
	const float Speed = World.Size2D() / (Owner ? FMath::Max(0.2f, static_cast<float>(Owner->GetActorScale3D().X)) : 1.0f);
	const bool bAir = Owner && Owner->GetCharacterMovement() && Owner->GetCharacterMovement()->IsFalling();
	const bool bLong = Stance == 1;

	if (Rig == EBKRig::Arms)
	{
		Want(Stance == 2 ? TEXT("Pistol/MF_Pistol_Idle_ADS") : TEXT("Rifle/MF_Rifle_Idle_ADS"), 0.0f);
		Frame.Gun = ArmsGun;
		Frame.Guard = Guard;
		Frame.bPistol = bPalms;
		Frame.Left = ArmsLeft;
		Frame.LeftAlpha = 1.0f;
	}
	else if (Rig == EBKRig::Seat)
	{
		Want(TEXT("Unarmed/MM_Idle"), 1.0f);
	}
	else if (Rig == EBKRig::Zombie && Clip(BKWalks[0].Name) && !(bAir && World.Z < -260.0f))
	{
		Roam(Speed);
	}
	else if (bAir && World.Z < -260.0f)
	{
		Want(bLong ? TEXT("Rifle/Jump/MM_Rifle_Jump_Fall_Loop") : TEXT("Unarmed/Jump/MM_Fall_Loop"), 1.0f);
	}
	else if (Speed < 14.0f && bCivil)
	{
		Want(bScared && Clip(TEXT("Human/Scared01")) ? TEXT("Human/Scared01") : TEXT("Unarmed/MM_Idle"), bScared ? 0.35f : 1.0f);
	}
	else if (bCivil && Clip(BKFlee[0].Name))
	{
		Mixing = 0.28f;
		const FBKWalk& Use = Speed > (Current.Contains(TEXT("Run")) ? 210.0f : 240.0f) ? BKPick(BKFlee, Seed) : BKPick(BKStroll, Seed);
		Want(Use.Name, FMath::Clamp(FMath::Pow(Speed / Use.Speed, 0.85f), 0.6f, 1.6f));
	}
	else if (Local.X > 0.82 * World.Size2D() && !bCrouch && Speed > (Current.Contains(TEXT("Human/")) ? 455.0f : 490.0f) && Clip(BKSprints[0].Name))
	{
		// a real sprint: long steps instead of a quick jog
		Mixing = 0.28f;
		const FBKWalk& Use = BKPick(BKSprints, Seed);
		Want(Use.Name, FMath::Clamp(FMath::Pow(Speed / Use.Speed, 0.72f), 0.8f, 1.42f));
	}
	else if (Speed < 14.0f)
	{
		Want(bLong ? TEXT("Rifle/MF_Rifle_Idle_ADS") : Stance == 2 ? TEXT("Pistol/MF_Pistol_Idle_ADS") : TEXT("Unarmed/MM_Idle"), 1.0f);
	}
	else
	{
		static const TCHAR* const Ways[8] = { TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"), TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left") };
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X));
		const int32 Way = (FMath::RoundToInt32(Angle / 45.0f) + 8) % 8;
		const bool bWasJog = Current.Contains(TEXT("Jog"));
		const bool bJog = !bCrouch && Speed > (bWasJog ? 235.0f : 275.0f);
		const TCHAR* Kit = bLong ? TEXT("Rifle") : Stance == 2 ? TEXT("Pistol") : TEXT("Unarmed");
		const TCHAR* Gait = bJog ? TEXT("Jog") : TEXT("Walk");
		const FString Name = FString::Printf(TEXT("%s/%s/MF_%s_%s_%s"), Kit, Gait, Kit, Gait, Ways[Way]);
		float Rate = 1.0f;
		if (UAnimSequence* Sequence = Clip(*Name))
		{
			Rate = FMath::Clamp(FMath::Pow(Speed / FMath::Max(40.0f, BKClipSpeed(Sequence)), 0.9f), 0.55f, 1.5f);
		}
		Want(*Name, Rate);
	}

	// old clips fade while the newest one takes over
	for (int32 i = 0; i < Frame.Base.Num(); ++i)
	{
		FBKLayer& Layer = Frame.Base[i];
		const bool bNewest = i == Frame.Base.Num() - 1;
		Layer.Weight = FMath::Clamp(Layer.Weight + (bNewest ? DT : -DT) / Mixing, 0.0f, 1.0f);
		if (Layer.Clip)
		{
			Layer.Time = FMath::Fmod(Layer.Time + DT * Layer.Rate, FMath::Max(0.01f, Layer.Clip->GetPlayLength()));
		}
	}
	while (Frame.Base.Num() > 1 && Frame.Base[0].Weight <= 0.0f)
	{
		Frame.Base.RemoveAt(0);
	}

	// one-time movements: reload, hit, fall
	if (Frame.Action.Clip)
	{
		const float Length = Frame.Action.Clip->GetPlayLength();
		Frame.Action.Time = FMath::Min(Frame.Action.Time + DT * Frame.Action.Rate, Length - 0.01f);
		if (!bActionStay && Frame.Action.Time >= Length - ActionFade * FMath::Max(0.1f, Frame.Action.Rate))
		{
			bActionOut = true;
		}
		Frame.Action.Weight = FMath::Clamp(Frame.Action.Weight + (bActionOut ? -DT : DT) / ActionFade, 0.0f, 1.0f);
		if (bActionOut && Frame.Action.Weight <= 0.0f)
		{
			Frame.Action.Clip = nullptr;
		}
	}
	Frame.Flinch = FMath::VInterpTo(Frame.Flinch, FVector::ZeroVector, DT, 7.0f);
	Frame.Sip = FMath::FInterpTo(Frame.Sip, Sip, DT, 3.2f);
	Frame.Raise = FMath::FInterpTo(Frame.Raise, Raise, DT, 4.0f);
	Frame.Nod = FMath::FInterpTo(Frame.Nod, Nod, DT, 2.4f);

	if (Rig == EBKRig::Person)
	{
		const FVector Accel = DT > 0.0f ? (World - LastVelocity) / DT : FVector::ZeroVector;
		LastVelocity = World;
		SmoothAccel = FMath::VInterpTo(SmoothAccel, Accel.GetClampedToMaxSize(1600.0), DT, 5.0f);
		const FVector Push = Owner ? Owner->GetActorRotation().UnrotateVector(SmoothAccel) : FVector::ZeroVector;
		const float Run = FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 640.0f), FVector2f(0.0f, 7.0f), static_cast<float>(Local.X));
		Frame.Lean = FMath::FInterpTo(Frame.Lean, FMath::Clamp(Run + static_cast<float>(Push.X) * 0.006f, -8.0f, 14.0f), DT, 8.0f);
		Frame.Side = FMath::FInterpTo(Frame.Side, FMath::Clamp(static_cast<float>(-Push.Y) * 0.006f, -9.0f, 9.0f), DT, 8.0f);
		Frame.Crouch = FMath::FInterpTo(Frame.Crouch, bCrouch ? 1.0f : 0.0f, DT, 10.0f);
		Frame.Hold.Clip = Stance == 0 ? nullptr : Clip(bLong ? TEXT("Rifle/MF_Rifle_Idle_ADS") : TEXT("Pistol/MF_Pistol_Idle_ADS"));
		if (Frame.Hold.Clip)
		{
			Frame.Hold.Time = FMath::Fmod(Frame.Hold.Time + DT, Frame.Hold.Clip->GetPlayLength());
		}
		const bool bRun = Speed > 430.0f && !bAim;
		Frame.HoldAlpha = FMath::FInterpTo(Frame.HoldAlpha, Stance == 0 ? 0.0f : bRun ? 0.12f : bAim ? 1.0f : 0.4f, DT, 7.0f);
		Frame.Shoulder = FMath::FInterpTo(Frame.Shoulder, bAim && Stance ? 1.0f : 0.0f, DT, bAim ? 11.0f : 5.0f);
		Frame.Run = FMath::FInterpTo(Frame.Run, bRun ? 1.0f : 0.0f, DT, 6.0f);
		Frame.Stride = Frame.Base.Num() && Frame.Base.Last().Clip ? Frame.Base.Last().Time / FMath::Max(0.01f, Frame.Base.Last().Clip->GetPlayLength()) * UE_TWO_PI : 0.0f;
		Frame.Rear = Rear;
		Frame.Magazine = Magazine;
		Frame.Butt = Butt;
		if (Frame.Load >= 0.0f)
		{
			Frame.Load += DT * LoadRate;
			if (Frame.Load >= 1.0f)
			{
				Frame.Load = -1.0f;
			}
		}
		Frame.Pitch = FMath::FInterpTo(Frame.Pitch, FMath::Clamp(AimPitch, -65.0f, 65.0f) * (bRun ? 0.25f : 1.0f), DT, 14.0f);
		Frame.Yaw = FMath::FInterpTo(Frame.Yaw, FMath::Clamp(AimYaw, -60.0f, 60.0f), DT, 12.0f);
		Frame.Left = LeftHand(Stance == 2, Guard);
		Frame.Guard = Guard;
		Frame.bPistol = Stance == 2;
		Frame.bShells = bShells;
		Frame.LeftAlpha = FMath::FInterpTo(Frame.LeftAlpha, Stance == 0 ? 0.0f : 1.0f, DT, 9.0f);
	}
	else if (Rig == EBKRig::Zombie)
	{
		Frame.Reach = FMath::FInterpTo(Frame.Reach, bReach ? 1.0f : 0.0f, DT, 3.0f);
		Frame.Yaw = FMath::FInterpTo(Frame.Yaw, FMath::Clamp(AimYaw, -70.0f, 70.0f), DT, 4.0f);
		const float Facing = Owner ? static_cast<float>(Owner->GetActorRotation().Yaw) : 0.0f;
		const float Turning = DT > 0.0f ? FMath::FindDeltaAngleDegrees(LastYaw, Facing) / DT : 0.0f;
		LastYaw = Facing;
		// leans into the turn
		Frame.Side = FMath::FInterpTo(Frame.Side, FMath::Clamp(Turning * 0.05f * FMath::Min(1.0f, Speed / 250.0f), -11.0f, 11.0f), DT, 5.0f);
		if (Frame.ClawTime >= 0.0f)
		{
			Frame.ClawTime += DT * ClawRate / 0.95f;
			if (Frame.ClawTime >= 1.0f)
			{
				Frame.ClawTime = -1.0f;
			}
		}
		Frame.Bend = FMath::FInterpTo(Frame.Bend, 12.0f + FMath::Frac(Seed * 2.3f) * 18.0f + (Speed > 260.0f ? 8.0f : 0.0f), DT, 3.0f);
	}
}
