// Bir kun: people put together from scanned heads, hands and clothes

#include "BKPeople.h"

#include "BKAnim.h"
#include "BKCampaign.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace BKPeople
{
	static const TCHAR* Root = TEXT("/Game/CitySampleCrowd/Character/");
	static const FName Part(TEXT("BKPart"));

	template<class T>
	static T* Get(const FString& Path)
	{
		return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	/** Place of a bone in the pose the model was made in */
	static FTransform Rest(const USkeletalMesh* Mesh, const FName& Bone)
	{
		const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
		FTransform Out = FTransform::Identity;
		for (int32 i = Skeleton.FindBoneIndex(Bone); i != INDEX_NONE; i = Skeleton.GetParentIndex(i))
		{
			Out = Out * Skeleton.GetRefBonePose()[i];
		}
		return Out;
	}

	static void Same(UPrimitiveComponent* New, const USkeletalMeshComponent* Body)
	{
		New->ComponentTags.Add(Part);
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetOwnerNoSee(Body->bOwnerNoSee);
		New->SetOnlyOwnerSee(Body->bOnlyOwnerSee);
		New->FirstPersonPrimitiveType = Body->FirstPersonPrimitiveType;
		New->SetCastShadow(Body->CastShadow);
		New->bCastHiddenShadow = Body->bCastHiddenShadow;
		New->SetCanEverAffectNavigation(false);
	}

	static USkeletalMeshComponent* Wear(USkeletalMeshComponent* Body, const FString& Path)
	{
		USkeletalMesh* Mesh = Get<USkeletalMesh>(Path);
		if (!Mesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: no model %s"), *Path);
			return nullptr;
		}
		USkeletalMeshComponent* New = NewObject<USkeletalMeshComponent>(Body->GetOwner());
		New->SetupAttachment(Body);
		New->SetSkeletalMeshAsset(Mesh);
		Same(New, Body);
		New->bUseAttachParentBound = false;
		New->SetDisablePostProcessBlueprint(true);
		New->RegisterComponent();
		New->SetLeaderPoseComponent(Body, true);
		New->bUseBoundsFromLeaderPoseComponent = true;
		return New;
	}

	static UMaterialInstanceDynamic* Own(UMeshComponent* Mesh, int32 Slot)
	{
		UMaterialInterface* Now = Mesh->GetMaterial(Slot);
		return Now ? Mesh->CreateDynamicMaterialInstance(Slot, Now) : nullptr;
	}

	static void Colour(UMaterialInstanceDynamic* M, const FLinearColor& C)
	{
		M->SetVectorParameterValue(TEXT("A_CrowdColor_main"), C);
		M->SetVectorParameterValue(TEXT("A_CrowdColor_var"), C * 0.92f);
		M->SetScalarParameterValue(TEXT("A_FuzzAmount"), 0.2f);		// dark cloth stays dark under a lamp
	}

	static void Paint(USkeletalMeshComponent* Mesh, const FBKLook& L)
	{
		const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			const FString Slot = Slots[i].ToString();
			if (Slot.Contains(TEXT("Body")) || Slot.Contains(TEXT("lambert")))
			{
				if (UMaterialInstanceDynamic* M = Own(Mesh, i))
				{
					M->SetScalarParameterValue(TEXT("AtlasSelector"), L.Face - 1.0f);
					M->SetScalarParameterValue(TEXT("SourceU"), L.Skin.X);
					M->SetScalarParameterValue(TEXT("SourceV"), L.Skin.Y);
				}
			}
			else if (Slot.Contains(TEXT("Blazer")) || Slot.Contains(TEXT("Jacket")))
			{
				if (UMaterialInstanceDynamic* M = Own(Mesh, i))
				{
					Colour(M, L.Jacket);
				}
			}
			else if (Slot.Contains(TEXT("Button")) || Slot.Contains(TEXT("neck")))
			{
				if (UMaterialInstanceDynamic* M = Own(Mesh, i))
				{
					Colour(M, L.Shirt);
				}
			}
			else if (Slot.Contains(TEXT("Slacks")) || Slot.Contains(TEXT("Skirt")))
			{
				if (UMaterialInstanceDynamic* M = Own(Mesh, i))
				{
					Colour(M, L.Trousers);
				}
			}
		}
	}

	static void Head(USkeletalMeshComponent* Mesh, const FBKLook& L)
	{
		const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			const FString Slot = Slots[i].ToString();
			if (Slot.StartsWith(TEXT("head")))
			{
				UMaterialInstanceDynamic* M = Own(Mesh, i);
				if (!M)
				{
					continue;
				}
				M->SetScalarParameterValue(TEXT("SourceU"), L.Skin.X);
				M->SetScalarParameterValue(TEXT("SourceV"), L.Skin.Y);
				for (const TCHAR* Who : { TEXT("Hair"), TEXT("Beard"), TEXT("Mustache"), TEXT("Eyebrows") })
				{
					M->SetScalarParameterValue(*FString::Printf(TEXT("%sMelanin"), Who), L.Dark);
					M->SetScalarParameterValue(*FString::Printf(TEXT("%sWhiteAmount"), Who), L.Grey);
				}
				if (L.bInfected || L.bDead)
				{
					// no blood under the skin any more
					M->SetScalarParameterValue(TEXT("SA_UnderEyeLightness"), 0.12f);
					M->SetScalarParameterValue(TEXT("SA_UnderEyeRedness"), 0.85f);
					M->SetScalarParameterValue(TEXT("SA_LipsLightness"), 0.28f);
					M->SetScalarParameterValue(TEXT("SA_LipsSaturation"), 0.15f);
					M->SetScalarParameterValue(TEXT("SA_CheeksSaturation"), 0.2f);
					M->SetScalarParameterValue(TEXT("SA_NoseSaturation"), 0.25f);
					M->SetScalarParameterValue(TEXT("SA_ForeheadSaturation"), 0.25f);
					M->SetScalarParameterValue(TEXT("AlbedoVariationAmount"), 1.0f);
				}
			}
			else if (Slot.StartsWith(TEXT("eyeLeft")) || Slot.StartsWith(TEXT("eyeRight")))
			{
				if (UMaterialInstanceDynamic* M = L.bInfected || L.bDead ? Own(Mesh, i) : nullptr)
				{
					// a dull white film over the iris, the white of the eye is full of blood
					M->SetScalarParameterValue(TEXT("CloudyIrisRadius"), 0.42f);
					M->SetScalarParameterValue(TEXT("CloudyIrisHardness"), 0.25f);
					M->SetVectorParameterValue(TEXT("CloudyIrisColor"), FLinearColor(0.42f, 0.45f, 0.42f));
					M->SetScalarParameterValue(TEXT("IrisBrightness"), 2.4f);
					M->SetScalarParameterValue(TEXT("IrisSaturation"), 0.12f);
					M->SetScalarParameterValue(TEXT("PupilScale"), 0.62f);
					M->SetScalarParameterValue(TEXT("VeinsPower"), 2.6f);
					M->SetScalarParameterValue(TEXT("ScleraCornerDarkRadius"), 0.36f);
					M->SetVectorParameterValue(TEXT("ScleraCornerDarkColor"), FLinearColor(0.42f, 0.03f, 0.03f));
				}
			}
		}
	}

	static void Cards(USkeletalMeshComponent* Body, const USkeletalMesh* Skull, const FString& Path, const FBKLook& L)
	{
		UStaticMesh* Mesh = Get<UStaticMesh>(FString(Root) + Path);
		if (!Mesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: no hair %s"), *Path);
			return;
		}
		UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(Body->GetOwner());
		New->SetStaticMesh(Mesh);
		New->SetupAttachment(Body, TEXT("head"));
		New->SetRelativeTransform(Rest(Skull, TEXT("head")).Inverse());
		Same(New, Body);
		New->SetCullDistance(6000.0f);
		New->RegisterComponent();
		for (int32 i = 0; i < New->GetNumMaterials(); ++i)
		{
			if (UMaterialInstanceDynamic* M = Own(New, i))
			{
				M->SetScalarParameterValue(TEXT("hairMelanin"), L.Dark);
				M->SetScalarParameterValue(TEXT("WhiteAmount"), L.Grey);
			}
		}
	}

	static void Blood(USkeletalMeshComponent* Mesh, const USkeletalMesh* Skull, const FBKLook& L, bool bSkin, bool bFace = false)
	{
		static const TCHAR* Path = TEXT("/Game/Birkun/People/M_BK_Blight.M_BK_Blight");
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Base || !Mesh || !Skull)
		{
			return;
		}
		FRandomStream Dice(static_cast<int32>(L.Seed * 100000.0f));
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Mesh);
		const float Side = Dice.FRand() < 0.5f ? 1.0f : -1.0f;
		const FVector Mouth = (Rest(Skull, TEXT("FACIAL_C_LipLower")).GetLocation() + Rest(Skull, TEXT("FACIAL_C_LipUpper")).GetLocation()) * 0.5f;
		FVector A, B;
		float RA, RB;
		if (Dice.FRand() < 0.6f)
		{
			A = Rest(Skull, TEXT("neck_01")).GetLocation() + FVector(5.8f * Side, Dice.FRandRange(-1.0f, 3.5f), Dice.FRandRange(0.0f, 5.0f));
			RA = Dice.FRandRange(3.2f, 5.0f);
		}
		else
		{
			A = Rest(Skull, TEXT("head")).GetLocation() + FVector(5.6f * Side, Dice.FRandRange(5.0f, 8.5f), Dice.FRandRange(-1.0f, 5.0f));
			RA = Dice.FRandRange(2.2f, 3.6f);
		}
		const float Where = Dice.FRand();
		const FVector Arm = Rest(Skull, Side > 0 ? FName("upperarm_r") : FName("upperarm_l")).GetLocation();
		if (Where < 0.45f)
		{
			B = Arm + FVector(-Side * Dice.FRandRange(3.0f, 26.0f), 3.0f, Dice.FRandRange(-24.0f, -2.0f));
			RB = Dice.FRandRange(4.0f, 7.5f);
		}
		else
		{
			B = FVector(Dice.FRandRange(-13.0f, 13.0f), 12.0f, Arm.Z - Dice.FRandRange(8.0f, 38.0f));
			RB = Dice.FRandRange(4.5f, 8.5f);
		}
		M->SetScalarParameterValue(TEXT("Seed"), L.Seed);
		M->SetVectorParameterValue(TEXT("Mouth"), FLinearColor(Mouth));
		M->SetVectorParameterValue(TEXT("BiteA"), FLinearColor(A.X, A.Y, A.Z, RA));
		M->SetVectorParameterValue(TEXT("BiteB"), FLinearColor(B.X, B.Y, B.Z, RB));
		const bool bSick = L.bInfected || L.bDead;
		M->SetScalarParameterValue(TEXT("Skin"), bSkin && bSick ? 1.0f : 0.0f);
		M->SetScalarParameterValue(TEXT("Gore"), bSick ? Dice.FRandRange(0.7f, 1.0f) : 0.0f);
		// the short hair and the stubble are painted on the skin
		M->SetScalarParameterValue(TEXT("Cut"), bFace && !L.bWoman && L.Hair != 4 ? 1.0f : 0.0f);
		M->SetScalarParameterValue(TEXT("Beard"), bFace && !L.bWoman ? (L.Beard > 0 ? 1.0f : 0.18f) : 0.0f);
		const float Light = FMath::Lerp(0.055f, 0.009f, L.Dark);
		M->SetVectorParameterValue(TEXT("HairColor"), FMath::Lerp(FLinearColor(Light * 1.25f, Light, Light * 0.8f), FLinearColor(0.32f, 0.32f, 0.31f), L.Grey));
		Mesh->SetOverlayMaterial(M);
		Mesh->SetOverlayMaterialMaxDrawDistance(4500.0f);
	}

	bool Dress(USkeletalMeshComponent* Body, const FBKLook& L, bool bOnlyArms)
	{
		AActor* Owner = Body ? Body->GetOwner() : nullptr;
		const TCHAR* Sex = L.bWoman ? TEXT("f") : TEXT("m");
		static const TCHAR* const Builds[3] = { TEXT("nrw"), TEXT("ovw"), TEXT("unw") };
		static const TCHAR* const Folders[3] = { TEXT("NormalWeight"), TEXT("OverWeight"), TEXT("UnderWeight") };
		const FString Side = FString(Root) + (L.bWoman ? TEXT("Female/") : TEXT("Male/"));
		const FString Stem = FString::Printf(TEXT("%s%s/Meshes/%s_tal_%s_"), *Side, Folders[L.Build], Sex, Builds[L.Build]);
		USkeletalMesh* Bones = Owner ? Get<USkeletalMesh>(Stem + TEXT("base")) : nullptr;
		USkeletalMesh* Hands = Bones ? Get<USkeletalMesh>(Stem + TEXT("body")) : nullptr;
		if (!Hands)
		{
			return false;
		}
		TInlineComponentArray<UPrimitiveComponent*> Old(Owner);
		for (UPrimitiveComponent* It : Old)
		{
			if (It->ComponentHasTag(Part) && It->GetAttachParent() == Body)
			{
				It->DestroyComponent();
			}
		}

		// the component itself is only the skeleton
		Body->EmptyOverrideMaterials();
		Body->SetSkeletalMeshAsset(Bones);
		Body->SetPhysicsAsset(Hands->GetPhysicsAsset());
		if (UMaterialInterface* Nothing = Get<UMaterialInterface>(TEXT("/Game/Birkun/People/M_BK_Nothing")))
		{
			for (int32 i = 0; i < Body->GetNumMaterials(); ++i)
			{
				Body->SetMaterial(i, Nothing);
			}
		}
		Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Body->SetForcedLOD(1);

		TArray<USkeletalMeshComponent*> Cloth, Skin;
		Skin.Add(Wear(Body, Stem + TEXT("body")));
		Cloth.Add(Wear(Body, Stem + L.Top));
		if (!bOnlyArms)
		{
			Cloth.Add(Wear(Body, Stem + L.Legs));
			Cloth.Add(Wear(Body, Stem + L.Shoes));
		}
		for (USkeletalMeshComponent* It : Skin)
		{
			if (It)
			{
				Paint(It, L);
			}
		}
		for (USkeletalMeshComponent* It : Cloth)
		{
			if (It)
			{
				Paint(It, L);
			}
		}
		if (bOnlyArms)
		{
			return true;
		}

		const FString Name = FString::Printf(TEXT("%s_00%d"), Sex, FMath::Clamp(L.Face, 1, 6));
		if (USkeletalMeshComponent* Face = Wear(Body, FString::Printf(TEXT("%s%s/Face/%s_nrw_FaceMesh"), *Side, *Name, *Name)))
		{
			Head(Face, L);
			Skin.Add(Face);
			const USkeletalMesh* Skull = Face->GetSkeletalMeshAsset();
			static const TCHAR* const Men[] = { TEXT(""), TEXT("Male/m_003/Hair/Hair/Hair_M_SideSweptFringe_CardsMesh_Group0_LOD0"), TEXT("Male/m_002/Hair/Hair/Hair_S_CurlyFade_Cards/Hair_S_CurlyFade_CardsMesh_Group0_LOD0"),
				TEXT("Male/m_001/Hair/Hair/Hair_S_AfroFade_CardsMesh_Group0_LOD0"), TEXT("Male/m_006/Hair/Hair/Hair_S_HairLoss_Modified/Hair_S_HairLoss_CardsMesh_Group0_LOD0") };
			static const TCHAR* const Women[] = { TEXT("Female/f_002/Hair/Hair/Hair_S_Pixie_CardsMesh_Group0_LOD0"), TEXT("Female/f_003/Hair/Hair/Hair_S_LowPonytail_CardsMesh_Group0_LOD0"),
				TEXT("Female/f_004/Hair/Hair/Hair_S_Updo_CardsMesh_Group0_LOD0"), TEXT("Female/f_005/Hair/Hair/Hair_M_BobCurly_CardsMesh_Group0_LOD0") };
			const FString Hair = L.bWoman ? Women[L.Hair % 4] : Men[L.Hair % 5];
			if (!Hair.IsEmpty())
			{
				Cards(Body, Skull, Hair, L);
			}
			if (!L.bWoman && L.Beard == 2)
			{
				Cards(Body, Skull, TEXT("Male/m_002/Hair/Hair/Beard_S_Full_CardsMesh_Group0_LOD0"), L);
			}
			if (!L.bInfected && !L.bDead)
			{
				Blood(Face, Skull, L, true, true);
			}
			else
			{
				for (USkeletalMeshComponent* It : Skin)
				{
					Blood(It, Skull, L, true, It == Face);
				}
				for (USkeletalMeshComponent* It : Cloth)
				{
					Blood(It, Skull, L, false);
				}
			}
			if (L.bInfected || L.bDead)
			{
				for (USkeletalMeshComponent* It : Cloth)
				{
					if (It)
					{
						It->OverrideMinLOD(1);
					}
				}
			}
			if (L.bInfected)
			{
				// the face moves by itself: the jaw hangs open and the eyes look apart
				Face->OverrideMinLOD(1);
				Face->SetLeaderPoseComponent(nullptr);
				Face->SetAnimInstanceClass(UBKAnim::StaticClass());
				Face->AddTickPrerequisiteComponent(Body);
				Face->bEnableUpdateRateOptimizations = true;
				if (UBKAnim* Mimic = Cast<UBKAnim>(Face->GetAnimInstance()))
				{
					Mimic->Rig = EBKRig::Face;
					Mimic->Seed = 0.1f + L.Seed * 9.0f;
					Mimic->Lead = Body;
				}
			}
		}
		return true;
	}

	/** Things are made in the place where they are on the standing body, so every one only needs its bone */
	static void Hang(USkeletalMeshComponent* Body, const USkeletalMesh* Model, const TCHAR* Name, const FName& Bone, float Cull)
	{
		UStaticMesh* Mesh = Get<UStaticMesh>(FString(TEXT("/Game/Birkun/Army/SM_AR_")) + Name);
		if (!Mesh || !Model)
		{
			return;
		}
		UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(Body->GetOwner());
		New->SetStaticMesh(Mesh);
		New->SetupAttachment(Body, Bone);
		New->SetRelativeTransform(Rest(Model, Bone).Inverse());
		Same(New, Body);
		New->SetCullDistance(Cull);
		New->RegisterComponent();
	}

	void Uniform(USkeletalMeshComponent* Body, uint8 Kind, int32 Seed)
	{
		UMaterialInterface* Cloth = Get<UMaterialInterface>(TEXT("/Game/Birkun/Army/M_AR_Camo"));
		TInlineComponentArray<USkeletalMeshComponent*> Kids(Body->GetOwner());
		for (USkeletalMeshComponent* It : Kids)
		{
			const USkeletalMesh* Mesh = It->ComponentHasTag(Part) ? It->GetSkeletalMeshAsset() : nullptr;
			if (!Mesh)
			{
				continue;
			}
			const FString Name = Mesh->GetName();
			const bool bTop = Name.Contains(TEXT("crewneck")) || Name.Contains(TEXT("buttonDown"));
			if (Cloth && (bTop || Name.Contains(TEXT("jeans"))))
			{
				for (int32 i = 0; i < It->GetNumMaterials(); ++i)
				{
					const FString Slot = It->GetMaterialSlotNames()[i].ToString();
					if (Slot.Contains(TEXT("Belt")) || Slot.Contains(TEXT("Body")) || Slot.Contains(TEXT("lambert")))
					{
						continue;
					}
					UTexture* Folds = nullptr;
					const UMaterialInterface* Was = It->GetMaterial(i);
					for (const TCHAR* Word : { TEXT("Normal"), TEXT("NormalMap"), TEXT("A_Normal"), TEXT("normal") })
					{
						if (Was && !Folds)
						{
							Was->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(Word)), Folds);
						}
					}
					if (UMaterialInstanceDynamic* M = It->CreateDynamicMaterialInstance(i, Cloth))
					{
						if (Folds)
						{
							M->SetTextureParameterValue(TEXT("Folds"), Folds);
						}
						M->SetScalarParameterValue(TEXT("Shift"), (Seed % 17) * 0.13f);
						M->SetScalarParameterValue(TEXT("Dirt"), 0.2f + 0.05f * (Seed % 7));
					}
				}
			}
		}
		const USkeletalMesh* Bones = Body->GetSkeletalMeshAsset();
		if (Kind != 2)
		{
			Hang(Body, Bones, Kind == 3 ? TEXT("HelmetMed") : Kind == 1 ? TEXT("HelmetVisor") : TEXT("Helmet"), TEXT("head"), 9000.0f);
		}
		else
		{
			Hang(Body, Bones, TEXT("Cap"), TEXT("head"), 9000.0f);
		}
		Hang(Body, Bones, Kind == 3 ? TEXT("VestMed") : TEXT("Vest"), TEXT("spine_04"), 12000.0f);
		if (Kind != 1)
		{
			Hang(Body, Bones, Kind == 3 ? TEXT("PackMed") : TEXT("Pack"), TEXT("spine_04"), 9000.0f);
		}
		Hang(Body, Bones, TEXT("Belt"), TEXT("pelvis"), 6000.0f);
	}

	void Cheap(USkeletalMeshComponent* Body, bool bCheap)
	{
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(true, Kids);
		for (USceneComponent* It : Kids)
		{
			if (!It->ComponentHasTag(Part))
			{
				continue;
			}
			USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(It);
			if (!Mesh)
			{
				It->SetVisibility(!bCheap);	// hair and beard cards
			}
			else if (Mesh->GetAnimInstance())
			{
				// the face
				Mesh->SetComponentTickInterval(bCheap ? 0.12f : 0.0f);
				Mesh->SetCastShadow(!bCheap);
			}
		}
	}

	void Fine(USkeletalMeshComponent* Body, bool bFine)
	{
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(true, Kids);
		for (USceneComponent* It : Kids)
		{
			USkeletalMeshComponent* Mesh = It->ComponentHasTag(Part) ? Cast<USkeletalMeshComponent>(It) : nullptr;
			if (Mesh)
			{
				Mesh->OverrideMinLOD(bFine ? 0 : 1);
				Mesh->SetForcedLOD(bFine ? 1 : 0);	// 1 is the first level, 0 lets the engine choose
			}
		}
	}

	void Rest(USkeletalMeshComponent* Body)
	{
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(false, Kids);
		for (USceneComponent* It : Kids)
		{
			USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(It);
			if (Mesh && Mesh->ComponentHasTag(Part) && !Mesh->LeaderPoseComponent.IsValid())
			{
				Mesh->SetAnimInstanceClass(nullptr);
				Mesh->SetLeaderPoseComponent(Body, true);
			}
		}
	}

	void Give(USceneComponent* Thing, USkeletalMeshComponent* Body)
	{
		if (!Thing || !Body)
		{
			return;
		}
		if (Body->DoesSocketExist(TEXT("HandGrip_R")))
		{
			Thing->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("HandGrip_R"));
		}
		else
		{
			Thing->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
			Thing->SetRelativeTransform(UBKAnim::Grip());
		}
	}
}

float FBKLook::Tall(int32 Who)
{
	static const float All[5] = { 1.0f, 0.96f, 1.05f, 1.0f, 1.04f };
	return All[FMath::Clamp(Who, 0, 4)];
}

FBKLook FBKLook::Friend(int32 Who)
{
	FBKLook L;
	L.Seed = Who == 0 ? 0.33f : 0.1f + 0.2f * (Who - 1);
	L.Dark = 0.95f;
	switch (Who)
	{
	case 0:
		L.Face = 4;
		L.Top = TEXT("buttonDown_tie_blazer");
		L.Legs = TEXT("slacks_belt");
		L.Jacket = L.Trousers = FLinearColor(0.012f, 0.022f, 0.065f);
		L.Shirt = FLinearColor(0.60f, 0.61f, 0.62f);
		break;
	case 1:
		L.Face = 3;
		L.Top = TEXT("buttonOpen_blazer");
		L.Legs = TEXT("slacks_belt");
		L.Jacket = L.Trousers = FLinearColor(0.012f, 0.012f, 0.014f);
		L.Shirt = FLinearColor(0.60f, 0.60f, 0.58f);
		L.Hair = 2;
		L.Skin = FVector2f(0.55f, 0.42f);
		break;
	case 2:
		L.Face = 3;
		L.Top = TEXT("crewneck");
		L.Legs = TEXT("jeansLong");
		L.Shoes = TEXT("loafers");
		L.Shirt = FLinearColor(0.10f, 0.12f, 0.15f);
		L.Beard = 1;
		L.Build = 2;
		L.Skin = FVector2f(0.55f, 0.42f);
		break;
	case 3:
		L.Face = 4;
		L.Build = 1;
		L.Top = TEXT("buttonOpen");
		L.Legs = TEXT("jeans_belt");
		L.Shirt = FLinearColor(0.16f, 0.025f, 0.02f);
		L.Beard = 2;
		L.Skin = FVector2f(0.55f, 0.42f);
		break;
	default:
		L.Face = 2;
		L.Top = TEXT("turtleneck_blazer");
		L.Legs = TEXT("jeansLong_belt");
		L.Jacket = FLinearColor(0.03f, 0.075f, 0.035f);
		L.Shirt = FLinearColor(0.02f, 0.045f, 0.022f);
		L.Skin = FVector2f(0.55f, 0.42f);
		break;
	}
	return L;
}

FBKLook FBKLook::Random(FRandomStream& Dice, bool bInfected)
{
	FBKLook L;
	L.Seed = Dice.FRand();
	L.bInfected = bInfected;
	L.bWoman = Dice.FRand() < 0.36f;
	const float Weight = Dice.FRand();
	L.Build = Weight < 0.62f ? 0 : Weight < 0.8f ? 1 : 2;
	static const int32 Faces[8] = { 2, 3, 4, 2, 3, 4, 5, 6 };
	L.Face = Faces[Dice.RandRange(0, 7)];
	L.Skin = FVector2f(Dice.FRandRange(0.35f, 0.85f), Dice.FRandRange(0.25f, 0.6f));
	L.Dark = Dice.FRandRange(0.7f, 0.97f);
	L.Grey = Dice.FRand() < 0.18f ? Dice.FRandRange(0.2f, 0.6f) : 0.0f;
	static const FLinearColor Shirts[] = { FLinearColor(0.55f, 0.55f, 0.53f), FLinearColor(0.30f, 0.33f, 0.38f), FLinearColor(0.07f, 0.09f, 0.14f), FLinearColor(0.16f, 0.03f, 0.03f), FLinearColor(0.05f, 0.09f, 0.06f), FLinearColor(0.03f, 0.03f, 0.033f), FLinearColor(0.24f, 0.17f, 0.10f), FLinearColor(0.15f, 0.22f, 0.32f), FLinearColor(0.40f, 0.32f, 0.22f) };
	static const FLinearColor Jackets[] = { FLinearColor(0.022f, 0.022f, 0.025f), FLinearColor(0.02f, 0.03f, 0.06f), FLinearColor(0.09f, 0.09f, 0.095f), FLinearColor(0.10f, 0.065f, 0.035f), FLinearColor(0.045f, 0.055f, 0.04f) };
	static const FLinearColor Pants[] = { FLinearColor(0.02f, 0.02f, 0.023f), FLinearColor(0.06f, 0.06f, 0.065f), FLinearColor(0.02f, 0.028f, 0.05f), FLinearColor(0.14f, 0.11f, 0.075f), FLinearColor(0.045f, 0.045f, 0.04f) };
	L.Shirt = Shirts[Dice.RandRange(0, UE_ARRAY_COUNT(Shirts) - 1)];
	L.Jacket = Jackets[Dice.RandRange(0, UE_ARRAY_COUNT(Jackets) - 1)];
	L.Trousers = Pants[Dice.RandRange(0, UE_ARRAY_COUNT(Pants) - 1)];
	if (L.bWoman)
	{
		static const TCHAR* const Tops[] = { TEXT("scoopneck"), TEXT("turtleneck"), TEXT("buttonDown"), TEXT("buttonOpen"), TEXT("scoopneck_croppedJacket"), TEXT("turtleneck_blazer"), TEXT("buttonOpen_blazer") };
		static const TCHAR* const Bottoms[] = { TEXT("jeans"), TEXT("jeans_belt"), TEXT("slacks"), TEXT("skirt"), TEXT("jeans") };
		static const TCHAR* const Feet[] = { TEXT("dressFlats"), TEXT("loafers"), TEXT("oxfords") };
		L.Top = Tops[Dice.RandRange(0, 6)];
		L.Legs = Bottoms[Dice.RandRange(0, 4)];
		L.Shoes = Feet[Dice.RandRange(0, 2)];
		L.Hair = Dice.RandRange(0, 3);
	}
	else
	{
		static const TCHAR* const Tops[] = { TEXT("crewneck"), TEXT("turtleneck"), TEXT("buttonDown"), TEXT("buttonOpen"), TEXT("buttonDown_tie"), TEXT("crewneck_blazer"), TEXT("buttonOpen_blazer"), TEXT("buttonDown_tie_blazer"), TEXT("buttonOpen"), TEXT("crewneck") };
		static const TCHAR* const Bottoms[] = { TEXT("jeans"), TEXT("jeans_belt"), TEXT("jeansLong"), TEXT("slacks_belt"), TEXT("slacks"), TEXT("jeansLong_belt") };
		L.Top = Tops[Dice.RandRange(0, 9)];
		L.Legs = Bottoms[Dice.RandRange(0, 5)];
		L.Shoes = Dice.FRand() < 0.5f ? TEXT("loafers") : TEXT("oxfords");
		const float Cut = Dice.FRand();
		L.Hair = Cut < 0.45f ? 0 : Cut < 0.65f ? 1 : Cut < 0.8f ? 3 : Cut < 0.9f ? 4 : 2;
		L.Beard = Dice.FRand() < 0.5f ? 1 : Dice.FRand() < 0.3f ? 2 : 0;
	}
	return L;
}

// ---------------------------------------------------------------- Corpse

ABKCorpse::ABKCorpse()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.7f;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

void ABKCorpse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	const float Away = Hero ? FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) : 1.0e6f;
	if (!Body)
	{
		if (Away > 6500.0f)
		{
			return;
		}
		FRandomStream Dice(Seed * 7919 + 13);
		FBKLook L = FBKLook::Random(Dice, false);
		L.bDead = true;
		Body = NewObject<USkeletalMeshComponent>(this);
		Body->SetupAttachment(Base);
		Body->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		Body->SetAnimInstanceClass(UBKAnim::StaticClass());
		Body->RegisterComponent();
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (!BKPeople::Dress(Body, L))
		{
			SetActorTickEnabled(false);
			return;
		}
		static const TCHAR* const Falls[] = { TEXT("Death/MM_Death_Back_01"), TEXT("Death/MM_Death_Front_01"), TEXT("Death/MM_Death_Front_02"), TEXT("Death/MM_Death_Front_03"), TEXT("Death/MM_Death_Left_01"), TEXT("Death/MM_Death_Right_01") };
		if (UBKAnim* Pose = Cast<UBKAnim>(Body->GetAnimInstance()))
		{
			Pose->Play(Falls[Dice.RandRange(0, 5)], 1.0f, true, true, Dice.FRandRange(0.5f, 1.4f), 0.02f);
			Body->TickAnimation(0.05f, false);
			Body->RefreshBoneTransforms();
		}
		// falls once as a real body and stays the way it fell
		Body->SetCollisionProfileName(FName("Ragdoll"));
		Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Body->SetSimulatePhysics(true);
		Body->AddImpulse(FVector(Dice.FRandRange(-1.0f, 1.0f), Dice.FRandRange(-1.0f, 1.0f), 0.0f) * 2500.0f, FName("spine_03"));
		FreezeAt = GetWorld()->GetTimeSeconds() + 4.5;
		return;
	}
	if (FreezeAt > 0.0 && GetWorld()->GetTimeSeconds() > FreezeAt)
	{
		FreezeAt = 0.0;
		Body->PutAllRigidBodiesToSleep();
		Body->bNoSkeletonUpdate = true;
		Body->SetComponentTickEnabled(false);
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);		// nothing left for the physics to count
	}
	if (Away > 8500.0f)
	{
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(true, Kids);
		for (USceneComponent* It : Kids)
		{
			It->DestroyComponent();
		}
		Body->DestroyComponent();
		Body = nullptr;
	}
}
