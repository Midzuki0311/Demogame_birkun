// Bir kun: writes the walk of the infected point by point, to make the far crowd of it. Works only in the editor

#include "BKBake.h"

#include "BKAnim.h"
#include "BKCampaign.h"
#include "BKPeople.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Serialization/BufferArchive.h"

FString UBKBake::BakeCrowd(const FString& File, const TArray<int32>& Seeds, int32 WalkFrames, int32 RunFrames)
{
#if WITH_EDITOR
	UWorld* World = GWorld;
	if (!World)
	{
		return TEXT("no world");
	}
	FBufferArchive Ar;
	FString Log;
	auto Text = [&Ar](const FString& S)
	{
		FTCHARToUTF8 U(*S);
		int32 N = U.Length();
		Ar << N;
		Ar.Serialize(const_cast<char*>(U.Get()), N);
	};
	int32 Count = Seeds.Num();
	Ar << Count << WalkFrames << RunFrames;
	for (int32 Seed : Seeds)
	{
		const FTransform Spot(FRotator::ZeroRotator, FVector(0, 0, 0));
		ABKInfected* Who = World->SpawnActorDeferred<ABKInfected>(ABKInfected::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Who)
		{
			return TEXT("no actor");
		}
		Who->FinishSpawning(Spot);
		Who->Setup(EBKInfectedType::Common, false);
		Who->Born(Seed, 0);
		Who->SetActorScale3D(FVector(1.0));
		USkeletalMeshComponent* Body = Who->GetMesh();
		BKPeople::Rest(Body);
		FRandomStream Dice(Seed);
		Dice.FRandRange(135.0f, 190.0f);
		Dice.FRandRange(0.94f, 1.04f);
		FBKLook L = FBKLook::Random(Dice, true);
		int32 Woman = L.bWoman ? 1 : 0;
		Ar << Seed << Woman << L.Hair << L.Beard << L.Dark << L.Grey << L.Skin.X << L.Skin.Y;
		for (FLinearColor C : { L.Shirt, L.Jacket, L.Trousers })
		{
			Ar << C.R << C.G << C.B;
		}
		UBKAnim* Anim = Cast<UBKAnim>(Body->GetAnimInstance());
		if (!Anim)
		{
			Log += FString::Printf(TEXT("%d has no anim; "), Seed);
			Body->InitAnim(true);
			Anim = Cast<UBKAnim>(Body->GetAnimInstance());
		}
		if (Anim)
		{
			Anim->Rig = EBKRig::Zombie;
			Anim->Seed = 0.1f + 9.7f * FMath::Frac(Seed * 0.00017);
		}

		TArray<USkeletalMeshComponent*> Parts;
		TArray<USceneComponent*> Kids;
		Body->GetChildrenComponents(true, Kids);
		for (USceneComponent* It : Kids)
		{
			USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(It);
			if (Mesh && Mesh->GetSkeletalMeshAsset())
			{
				Parts.Add(Mesh);
			}
		}
		int32 NumParts = Parts.Num();
		Ar << NumParts;
		TArray<int32> Lods;
		for (USkeletalMeshComponent* It : Parts)
		{
			USkeletalMesh* Mesh = It->GetSkeletalMeshAsset();
			FSkeletalMeshRenderData* Data = Mesh->GetResourceForRendering();
			const FString Name = Mesh->GetName();
			const int32 Least = Name.Contains(TEXT("Face")) ? 420 : Name.EndsWith(TEXT("body")) ? 380 : 420;
			int32 Lod = Data->LODRenderData.Num() - 1;
			while (Lod > 0 && Data->LODRenderData[Lod].GetTotalFaces() < Least)
			{
				--Lod;
			}
			Lods.Add(Lod);
			const FSkeletalMeshLODRenderData& LD = Data->LODRenderData[Lod];
			Text(Name);
			TArray<uint32> Index;
			LD.MultiSizeIndexContainer.GetIndexBuffer(Index);
			int32 NV = LD.GetNumVertices(), NI = Index.Num(), NS = LD.RenderSections.Num();
			Ar << Lod << NV << NI << NS;
			for (const FSkelMeshRenderSection& S : LD.RenderSections)
			{
				const TArray<FSkeletalMaterial>& M = Mesh->GetMaterials();
				Text(M.IsValidIndex(S.MaterialIndex) ? M[S.MaterialIndex].MaterialSlotName.ToString() : FString(TEXT("?")));
				int32 A = S.BaseIndex, B = S.NumTriangles;
				Ar << A << B;
			}
			Ar.Serialize(Index.GetData(), NI * 4);
			for (int32 v = 0; v < NV; ++v)
			{
				FVector2f UV = LD.StaticVertexBuffers.StaticMeshVertexBuffer.GetVertexUV(v, 0);
				FVector3f P = LD.StaticVertexBuffers.PositionVertexBuffer.VertexPosition(v);
				Ar << UV.X << UV.Y << P.X << P.Y << P.Z;
			}
			Log += FString::Printf(TEXT("%s L%d %d; "), *Name, Lod, NI / 3);
		}
		for (int32 Clip = 0; Clip < 2; ++Clip)
		{
			const float Speed = Clip ? 460.0f : UBKAnim::Shamble(Anim ? Anim->Seed : 1.0f);
			Who->GetCharacterMovement()->Velocity = FVector(Speed, 0, 0);
			auto Step = [&](float DT)
			{
				Body->TickAnimation(DT, false);
				Body->RefreshBoneTransforms(nullptr);
				Body->FinalizeBoneTransform();
			};
			for (int32 i = 0; i < 60; ++i)
			{
				Step(0.05f);
			}
			float Period = 1.0f;
			if (Anim && Anim->Frame.Base.Num() && Anim->Frame.Base.Last().Clip)
			{
				Period = Anim->Frame.Base.Last().Clip->GetPlayLength() / FMath::Max(0.1f, Anim->Frame.Base.Last().Rate);
			}
			float Out = Speed;
			int32 Frames = Clip ? RunFrames : WalkFrames;
			Ar << Out << Period;
			for (int32 f = 0; f < Frames; ++f)
			{
				for (int32 p = 0; p < Parts.Num(); ++p)
				{
					const FSkeletalMeshLODRenderData& LD = Parts[p]->GetSkeletalMeshAsset()->GetResourceForRendering()->LODRenderData[Lods[p]];
					TArray<FMatrix44f> Bones;
					TArray<FVector3f> Pos;
					{
						const USkeletalMesh* Mesh = Parts[p]->GetSkeletalMeshAsset();
						const FReferenceSkeleton& Mine = Mesh->GetRefSkeleton();
						const TArray<FMatrix44f>& Back = Mesh->GetRefBasesInvMatrix();
						const TArray<FTransform>& Now = Body->GetComponentSpaceTransforms();
						for (int32 b = 0; b < Back.Num(); ++b)
						{
							const int32 Lead = Body->GetBoneIndex(Mine.GetBoneName(b));
							const int32 Up = Mine.GetParentIndex(b);
							Bones.Add(Now.IsValidIndex(Lead) ? Back[b] * FMatrix44f(Now[Lead].ToMatrixWithScale()) : Bones.IsValidIndex(Up) ? Bones[Up] : FMatrix44f::Identity);
						}
						if (f == 0 && p == 0 && Clip == 0)
						{
							Log += FString::Printf(TEXT("bones %d of %d; "), Now.Num(), Mine.GetNum());
						}
					}
					USkinnedMeshComponent::ComputeSkinnedPositions(Parts[p], Pos, Bones, LD, *LD.GetSkinWeightVertexBuffer());
					const FTransform3f To(Parts[p]->GetComponentTransform());
					for (FVector3f& V : Pos)
					{
						V = To.TransformPosition(V);
					}
					Ar.Serialize(Pos.GetData(), Pos.Num() * 12);
				}
				Step(Period / Frames);
			}
			Log += FString::Printf(TEXT("clip %d speed %.0f period %.2f; "), Clip, Speed, Period);
		}
		Who->Destroy();
		Log += TEXT("\n");
	}
	FFileHelper::SaveArrayToFile(Ar, *File);
	return Log;
#else
	return FString();
#endif
}
