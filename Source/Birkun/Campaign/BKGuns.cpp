// Bir kun: guns, things to pick up, effects

#include "BKGuns.h"

#include "TimerManager.h"

#include "BKAnim.h"
#include "BKBreak.h"
#include "BKCampaign.h"
#include "Net/UnrealNetwork.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

static TAutoConsoleVariable<float> CVarBaseY(TEXT("bk.BaseY"), 4.5f, TEXT("models of the pack: from the top of the grip to the palm, along"));
static TAutoConsoleVariable<float> CVarBaseZ(TEXT("bk.BaseZ"), 1.5f, TEXT("models of the pack: from the top of the grip to the palm, up"));

FVector FBKGun::Base() const
{
	static const FVector Out(0.0, CVarBaseY.GetValueOnAnyThread(), CVarBaseZ.GetValueOnAnyThread());
	if (Model[0] == TEXT('/'))
	{
		return Out;
	}
	// our own models: the palm lies on the thin neck of the stock, or at the top of the grip
	return Pellets > 1 ? FVector(0.0, 4.0, -7.0) : Zoom < 30.0f ? FVector(0.0, 3.5, 0.5) : IsPistol() ? FVector::ZeroVector : FVector(0.0, 4.0, -5.5);
}

const FBKGun& FBKGun::Get(int32 Id)
{
	using V = FVector;
	//                      name                          model                                  sound      slot mag res  rate   auto  pel dmg  hip   aim   kick  rel  zoom prc guard            rear            front           muzzle          magazine
	static const FBKGun All[Num] = {
		{ TEXT("Пистолет"),          TEXT("SM_WPN_Pistol"),   TEXT("Pistol"),  1, 15, -1,  0.13f, false, 1, 26.0f, 1.3f, 0.35f, 0.55f, 1.5f, 62.0f, 1, V(0, 5.5, 1),  V(0, -1.6, 9.65), V(0, 17.3, 9.8), V(0, 18.6, 8.1), V(0, -1.5, -5) },
		{ TEXT("Пистолет-пулемёт"),  TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/SMG11/SM_SMG11_Nostock_Y"),      TEXT("Smg"),     0, 40, 400, 0.072f, true, 1, 21.0f, 2.2f, 0.7f, 0.30f, 1.9f, 60.0f, 1, V(0, 9.5, 1.2), V(0, -2.6, 12.0), V(0, 14.0, 11.7), V(0, 20, 8.0), V(0, 0, -12) },
		{ TEXT("Автомат"),           TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/Ka47/SM_KA47"),  TEXT("Carbine"), 0, 30, 270, 0.1f, true, 1, 36.0f, 1.9f, 0.4f, 0.55f, 2.3f, 52.0f, 2, V(0, 31, 4.8),  V(0, 22.0, 13.3), V(0, 59.0, 13.6), V(0, 62.5, 7.8), V(0, 20, -5) },
		{ TEXT("Дробовик"),          TEXT("SM_WPN_Shotgun"),  TEXT("Shotgun"), 0, 8, 64, 0.62f, false, 9, 17.0f, 4.2f, 3.0f, 2.0f, 2.6f, 60.0f, 2, V(0, 33, -1.0), V(0, 8, 6.2),   V(0, 60, 6.6),   V(0, 62, 4.0), V(0, 10, -3) },
		{ TEXT("Винтовка"),          TEXT("SM_WPN_Rifle"),    TEXT("Rifle"),   0, 10, 120, 0.42f, false, 1, 110.0f, 2.6f, 0.05f, 1.9f, 2.7f, 26.0f, 4, V(0, 29, 1.6), V(0, 8.3, 8.0), V(0, 17.6, 8.0), V(0, 88, 5.7), V(0, 13, -5) },
		{ TEXT("Гранатомёт"),        TEXT("SM_WPN_Launcher"), TEXT("Launcher"), 0, 1, 14, 0.9f, false, 1, 0.0f, 1.5f, 0.5f, 3.0f, 2.4f, 58.0f, 1, V(0, 13, -2.4), V(0, 11, 7.0),  V(0, 30.6, 7.7), V(0, 33, 2.2), V(0, 4, 0) },
		{ TEXT("Штурмовая винтовка"), TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/AR4/SM_AR4"),  TEXT("Assault"), 0, 30, 300, 0.082f, true, 1, 31.0f, 1.7f, 0.25f, 0.42f, 2.2f, 48.0f, 2, V(0, 30, 6.6),  V(0, 3.4, 17.0), V(0, 42.0, 17.0), V(0, 60.5, 10.6), V(0, 15, -3) },
		{ TEXT("Бесшумный автомат"), TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA_Val/SM_KA_Val_Y"),  TEXT("Quiet"), 0, 20, 160, 0.095f, true, 1, 44.0f, 1.6f, 0.2f, 0.38f, 2.4f, 48.0f, 2, V(0, 26, 5.2),  V(0, 29.5, 13.0), V(0, 63.0, 13.1), V(0, 65.5, 8.9), V(0, 17, -3) },
	};
	// everything but the pistol was measured from the top of its grip, the meshes start in the middle of the palm
	static const TArray<FBKGun> Real = []()
	{
		TArray<FBKGun> Out(All, Num);
		const FVector Own(0.0, 4.5, 9.5);
		for (int32 i = 1; i < Num; ++i)
		{
			for (FVector* It : { &Out[i].Guard, &Out[i].RearSight, &Out[i].FrontSight, &Out[i].Muzzle, &Out[i].Magazine })
			{
				// the pack and the long rifle are measured from the start of the mesh, the other two from the top of the grip
				*It += Out[i].Base() + (Out[i].Model[0] == TEXT('/') || Out[i].Zoom < 30.0f ? FVector::ZeroVector : Own);
			}
		}
		return Out;
	}();
	return Real[FMath::Clamp(Id, 0, Num - 1)];
}

void FBKGun::Seat(USceneComponent* Thing, const FBKGun* Gun)
{
	const FTransform Hand = Thing->GetAttachSocketName() == TEXT("hand_r") ? UBKAnim::Grip() : FTransform::Identity;
	const FVector Scale = Thing->GetRelativeScale3D();
	Thing->SetRelativeTransform(FTransform(Gun ? Gun->Base() : FVector::ZeroVector) * Hand);
	Thing->SetRelativeScale3D(Scale);
}

float FBKGun::Butt() const
{
	static TMap<FString, float> Known;
	const FString Key = Path();
	if (const float* Found = Known.Find(Key))
	{
		return *Found;
	}
	const UStaticMesh* Mesh = BKAsset::Mesh(Key);
	const float Out = Mesh ? FMath::Clamp(static_cast<float>(-(Mesh->GetBoundingBox().Min.Y + Base().Y)), 3.0f, 36.0f) : 20.0f;
	return Known.Add(Key, Out);
}

void FBKGun::Fit(UBKAnim* Body, const FBKGun* Gun)
{
	if (Body)
	{
		Body->Stance = !Gun ? 0 : Gun->IsPistol() ? 2 : 1;
		Body->Guard = Gun ? Gun->Guard : FVector::ZeroVector;
		if (Gun)
		{
			Body->Rear = Gun->RearSight;
			Body->Magazine = Gun->Magazine;
			Body->Butt = Gun->Butt();
			Body->bShells = Gun->Shells();
		}
	}
}

namespace BKAsset
{
	UStaticMesh* Mesh(const FString& Path)
	{
		return LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	/** S_Name, or one of the recordings S_Name_1, S_Name_2... never the same one twice in a row */
	USoundBase* Sound(const TCHAR* Name)
	{
		struct FTakes
		{
			TArray<USoundBase*> All;
			int32 Last = -1;
		};
		static TMap<FString, FTakes> Known;
		FTakes* Slot = Known.Find(Name);
		if (!Slot)
		{
			Slot = &Known.Add(Name);
			auto Load = [Slot](const FString& Full)
			{
				USoundBase* New = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Birkun/Sound/S_%s.S_%s"), *Full, *Full), nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (New)
				{
					New->AddToRoot();
					Slot->All.Add(New);
				}
				return New != nullptr;
			};
			int32 i = 1;
			while (i < 25 && Load(FString::Printf(TEXT("%s_%d"), Name, i)))
			{
				++i;
			}
			if (Slot->All.IsEmpty())
			{
				Load(Name);
			}
		}
		if (Slot->All.IsEmpty())
		{
			return nullptr;
		}
		int32 Take = FMath::RandRange(0, Slot->All.Num() - 1);
		if (Take == Slot->Last)
		{
			Take = (Take + 1) % Slot->All.Num();
		}
		Slot->Last = Take;
		return Slot->All[Take];
	}

	USoundAttenuation* Attenuation(float Range)
	{
		static TMap<int32, TWeakObjectPtr<USoundAttenuation>> Known;
		TWeakObjectPtr<USoundAttenuation>& Slot = Known.FindOrAdd(FMath::RoundToInt32(Range));
		if (!Slot.IsValid())
		{
			USoundAttenuation* New = NewObject<USoundAttenuation>(GetTransientPackage());
			New->AddToRoot();
			New->Attenuation.bAttenuate = true;
			New->Attenuation.bSpatialize = true;
			New->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
			New->Attenuation.dBAttenuationAtMax = -46.0f;
			New->Attenuation.AttenuationShapeExtents = FVector(Range * 0.06f, 0.0f, 0.0f);
			New->Attenuation.FalloffDistance = Range;
			Slot = New;
		}
		return Slot.Get();
	}

	void Play(const UObject* World, const TCHAR* Name, const FVector& At, float Volume, float Pitch, float Range)
	{
		if (USoundBase* Found = Sound(Name))
		{
			UGameplayStatics::PlaySoundAtLocation(World, Found, At, FRotator::ZeroRotator, Volume, Pitch, 0.0f, Attenuation(Range));
		}
	}

	void Play2D(const UObject* World, const TCHAR* Name, float Volume, float Pitch)
	{
		if (USoundBase* Found = Sound(Name))
		{
			UGameplayStatics::PlaySound2D(World, Found, Volume, Pitch);
		}
	}
}

// ---------------------------------------------------------------- Effects

static constexpr int32 BKGlassBits = 110, BKStoneBits = 70;
static constexpr int32 BKSprites = 110, BKTracers = 14, BKShells = 24;
static TWeakObjectPtr<ABKFx> GBKFx;

ABKFx::ABKFx()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetUsingAbsoluteLocation(true);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

ABKFx* ABKFx::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (GBKFx.IsValid() && GBKFx->GetWorld() == World)
	{
		return GBKFx.Get();
	}
	if (World && World->IsGameWorld() && !World->bIsTearingDown)
	{
		GBKFx = World->SpawnActor<ABKFx>();
		return GBKFx.Get();
	}
	return nullptr;
}

int32 ABKFx::Take(int32 Kind)
{
	if (Parts.IsEmpty())
	{
		UStaticMesh* Card = BKAsset::Mesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
		UStaticMesh* Rod = BKAsset::Mesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		UMaterialInterface* Soft = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_FX_Soft.M_FX_Soft"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInterface* Hot = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_FX_Hot.M_FX_Hot"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInterface* Brass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Weapons/MW_Brass.MW_Brass"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		const int32 Total = BKSprites + BKTracers + BKShells;
		Bits.SetNum(Total);
		for (int32 i = 0; i < Total; ++i)
		{
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(RootComponent);
			Part->SetUsingAbsoluteLocation(true);
			Part->SetUsingAbsoluteRotation(true);
			Part->SetUsingAbsoluteScale(true);
			Part->SetStaticMesh(i < BKSprites ? Card : Rod);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->SetVisibility(false);
			Part->RegisterComponent();
			UMaterialInstanceDynamic* Paint = nullptr;
			if (UMaterialInterface* Base = i < BKSprites ? Soft : i < BKSprites + BKTracers ? Hot : Brass)
			{
				if (i < BKSprites + BKTracers)
				{
					Paint = UMaterialInstanceDynamic::Create(Base, this);
					Part->SetMaterial(0, Paint);
				}
				else
				{
					Part->SetMaterial(0, Base);
				}
			}
			Parts.Add(Part);
			Paints.Add(Paint);
			Bits[i].Kind = i < BKSprites ? 0 : i < BKSprites + BKTracers ? 1 : 2;
		}
	}
	const int32 First[3] = { 0, BKSprites, BKSprites + BKTracers };
	const int32 Count[3] = { BKSprites, BKTracers, BKShells };
	const int32 Index = First[Kind] + Next[Kind];
	Next[Kind] = (Next[Kind] + 1) % Count[Kind];
	Bits[Index].Age = 0.0f;
	return Index;
}

void ABKFx::Puff(const FVector& At, const FLinearColor& Color, float Size, float Grow, float Life, const FVector& Velocity, float Glow, float Gravity)
{
	const int32 i = Take(0);
	FBit& Bit = Bits[i];
	Bit.Velocity = Velocity;
	Bit.Life = Life;
	Bit.Size = Size;
	Bit.Grow = Grow;
	Bit.Gravity = Gravity;
	Bit.Alpha = Color.A;
	Bit.Roll = FMath::FRandRange(0.0f, 360.0f);
	Parts[i]->SetWorldLocation(At);
	Parts[i]->SetVisibility(true);
	if (Paints[i])
	{
		Paints[i]->SetVectorParameterValue(TEXT("Color"), Color);
		Paints[i]->SetScalarParameterValue(TEXT("Glow"), Glow);
		Paints[i]->SetScalarParameterValue(TEXT("Fade"), Color.A);
		Paints[i]->SetScalarParameterValue(TEXT("Seed"), FMath::FRand());
	}
}

void ABKFx::Impact(const FVector& At, const FVector& Normal, bool bBlood)
{
	if (bBlood)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			Puff(At, FLinearColor(0.055f, 0.002f, 0.002f, 0.85f), FMath::FRandRange(6.0f, 13.0f), 38.0f, FMath::FRandRange(0.22f, 0.45f), Normal * FMath::FRandRange(30.0f, 170.0f) + FMath::VRand() * 70.0f, 0.0f, 420.0f);
		}
		return;
	}
	Puff(At + Normal * 4.0f, FLinearColor(0.32f, 0.29f, 0.25f, 0.5f), 9.0f, 60.0f, 0.7f, Normal * 45.0f + FVector(0, 0, 18));
	Puff(At + Normal * 2.0f, FLinearColor(1.0f, 0.55f, 0.18f, 1.0f), 4.0f, 10.0f, 0.06f, Normal * 40.0f, 14.0f);
	for (int32 i = 0; i < 2; ++i)
	{
		Puff(At, FLinearColor(0.12f, 0.11f, 0.1f, 1.0f), 1.6f, 0.0f, 0.45f, Normal * FMath::FRandRange(120.0f, 260.0f) + FMath::VRand() * 120.0f, 0.0f, 900.0f);
	}
}

static void BKBlood(UWorld* World, const FHitResult& Hit, float Size, float Life, bool bPool)
{
	static const TCHAR* const Names[4] = { TEXT("/Game/Birkun/Fx/MI_Blood_Splat_0.MI_Blood_Splat_0"), TEXT("/Game/Birkun/Fx/MI_Blood_Splat_1.MI_Blood_Splat_1"), TEXT("/Game/Birkun/Fx/MI_Blood_Splat_2.MI_Blood_Splat_2"), TEXT("/Game/Birkun/Fx/MI_Blood_Pool.MI_Blood_Pool") };
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, Names[bPool ? 3 : FMath::RandRange(0, 2)], nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		FRotator Turn = (-Hit.Normal).Rotation();
		Turn.Roll = FMath::FRandRange(0.0f, 360.0f);
		if (UDecalComponent* Mark = UGameplayStatics::SpawnDecalAtLocation(World, Paint, FVector(18.0f, Size, Size), Hit.Location, Turn, Life))
		{
			Mark->SetFadeScreenSize(0.004f);
			Mark->SetFadeOut(FMath::Max(0.1f, Life - 4.0f), 4.0f, false);
			if (bPool)
			{
				Mark->SetFadeIn(0.0f, 5.0f);
			}
		}
	}
}

void ABKFx::Pool(UWorld* World, const FVector& At, float Size, float Life)
{
	FHitResult Hit;
	if (World && World->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 60), At - FVector(0, 0, 260), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		BKBlood(World, Hit, Size, Life, true);
	}
}

void ABKFx::Splash(UWorld* World, const FVector& From, const FVector& Way, const AActor* Ignore)
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSplash), false, Ignore);
	const FVector Aim = (Way.GetSafeNormal() + FMath::VRand() * 0.35f - FVector(0, 0, 0.35f)).GetSafeNormal();
	if (World && World->LineTraceSingleByObjectType(Hit, From, From + Aim * 330.0f, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		BKBlood(World, Hit, FMath::FRandRange(16.0f, 46.0f), 45.0f, false);
	}
}

int32 ABKFx::TakePiece(bool bGlass)
{
	if (Solids.IsEmpty())
	{
		auto Load = [](const TCHAR* Name) { return BKAsset::Mesh(FString::Printf(TEXT("/Game/Birkun/Break/%s.%s"), Name, Name)); };
		UStaticMesh* Shards[4] = { Load(TEXT("SM_Shard_0")), Load(TEXT("SM_Shard_1")), Load(TEXT("SM_Shard_2")), Load(TEXT("SM_Shard_3")) };
		UStaticMesh* Stones[3] = { Load(TEXT("SM_Chip_0")), Load(TEXT("SM_Chip_1")), Load(TEXT("SM_Chip_2")) };
		UMaterialInterface* Chip = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Break/M_Chip.M_Chip"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		Pieces.SetNum(BKGlassBits + BKStoneBits);
		for (int32 i = 0; i < Pieces.Num(); ++i)
		{
			UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(RootComponent);
			Part->SetUsingAbsoluteLocation(true);
			Part->SetUsingAbsoluteRotation(true);
			Part->SetUsingAbsoluteScale(true);
			Part->SetStaticMesh(i < BKGlassBits ? Shards[i % 4] : Stones[i % 3]);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCastShadow(false);
			Part->SetVisibility(false);
			Part->RegisterComponent();
			UMaterialInstanceDynamic* Paint = nullptr;
			if (i >= BKGlassBits && Chip)
			{
				Paint = UMaterialInstanceDynamic::Create(Chip, this);
				Part->SetMaterial(0, Paint);
			}
			Solids.Add(Part);
			SolidPaints.Add(Paint);
		}
	}
	const int32 Count = bGlass ? BKGlassBits : BKStoneBits;
	int32& Turn = NextPiece[bGlass ? 0 : 1];
	const int32 Index = (bGlass ? 0 : BKGlassBits) + Turn;
	Turn = (Turn + 1) % Count;
	return Index;
}

static float BKFloor(const UWorld* World, const FVector& At)
{
	FHitResult Hit;
	return World->LineTraceSingleByObjectType(Hit, At, At - FVector(0, 0, 3000), FCollisionObjectQueryParams(ECC_WorldStatic)) ? static_cast<float>(Hit.ImpactPoint.Z) : static_cast<float>(At.Z) - 3000.0f;
}

void ABKFx::Chips(const FVector& At, const FVector& Way, int32 Count, const FLinearColor& Color, float Size, bool bGlass, float Speed)
{
	const float Floor = BKFloor(GetWorld(), At + Way * 25.0f);
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Index = TakePiece(bGlass);
		FPiece& Piece = Pieces[Index];
		Piece.Velocity = (Way * 0.8f + FMath::VRand() * 0.75f + FVector(0, 0, 0.35f)) * Speed * FMath::FRandRange(0.35f, 1.25f);
		Piece.Spin = FRotator(FMath::FRandRange(-900.0f, 900.0f), FMath::FRandRange(-900.0f, 900.0f), FMath::FRandRange(-900.0f, 900.0f));
		Piece.Floor = Floor;
		Piece.Left = FMath::FRandRange(3.0f, 6.0f);
		Piece.bLies = false;
		Solids[Index]->SetWorldLocationAndRotation(At + Way * 1.5f, FMath::VRand().Rotation());
		Solids[Index]->SetWorldScale3D(FVector(Size * FMath::FRandRange(0.4f, 1.3f) * 0.01f));
		Solids[Index]->SetVisibility(true);
		if (SolidPaints[Index])
		{
			SolidPaints[Index]->SetVectorParameterValue(TEXT("Color"), Color * FMath::FRandRange(0.7f, 1.2f));
		}
	}
}

void ABKFx::Sparks(const FVector& At, const FVector& Way, int32 Count)
{
	for (int32 i = 0; i < Count; ++i)
	{
		Puff(At, FLinearColor(1.0f, 0.58f, 0.2f, 1.0f), FMath::FRandRange(0.5f, 1.3f), 0.0f, FMath::FRandRange(0.12f, 0.42f), (Way * 0.9f + FMath::VRand() * 0.8f) * FMath::FRandRange(160.0f, 620.0f), 34.0f, 900.0f);
	}
	Puff(At + Way * 2.0f, FLinearColor(1.0f, 0.7f, 0.35f, 1.0f), 5.0f, 24.0f, 0.05f, FVector::ZeroVector, 22.0f);
}

void ABKFx::Struck(const FVector& At, const FVector& N, EBKStuff Stuff, float Size)
{
	auto Dust = [&](const FLinearColor& Color, int32 Count, float Wide, float Life, float Speed)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			Puff(At + N * 4.0f, Color, Wide * FMath::FRandRange(0.6f, 1.1f) * Size, Wide * 5.5f * Size, Life * FMath::FRandRange(0.7f, 1.3f), N * Speed * FMath::FRandRange(0.4f, 1.2f) + FMath::VRand() * Speed * 0.35f + FVector(0, 0, 14));
		}
	};
	switch (Stuff)
	{
	case EBKStuff::Metal:
		Sparks(At, N, FMath::RoundToInt32(9 * Size));
		Dust(FLinearColor(0.2f, 0.2f, 0.2f, 0.22f), 1, 6.0f, 0.5f, 40.0f);
		break;
	case EBKStuff::Wood:
		Dust(FLinearColor(0.34f, 0.26f, 0.17f, 0.42f), 2, 7.0f, 0.7f, 80.0f);
		Chips(At, N, 6, FLinearColor(0.42f, 0.27f, 0.14f), 2.6f * Size, false, 230.0f);
		break;
	case EBKStuff::Soil:
		Dust(FLinearColor(0.12f, 0.095f, 0.07f, 0.75f), 4, 8.0f, 0.75f, 190.0f);
		Chips(At, N, 6, FLinearColor(0.09f, 0.07f, 0.045f), 2.2f * Size, false, 330.0f);
		break;
	case EBKStuff::Soft:
		Dust(FLinearColor(0.4f, 0.38f, 0.35f, 0.4f), 2, 6.0f, 0.9f, 50.0f);
		break;
	case EBKStuff::Glass:
		Chips(At, N, 7, FLinearColor::White, 2.2f * Size, true, 220.0f);
		break;
	case EBKStuff::Water:
		Drip(At, 0.7f + 0.3f * Size, false);
		break;
	default:
		Dust(FLinearColor(0.30f, 0.28f, 0.25f, 0.30f), 3, 7.0f, 0.8f, 95.0f);
		Chips(At, N, 6, FLinearColor(0.36f, 0.34f, 0.31f), 2.0f * Size, false, 290.0f);
		Puff(At + N * 2.0f, FLinearColor(1.0f, 0.55f, 0.18f, 1.0f), 3.0f, 10.0f, 0.05f, N * 40.0f, 9.0f);
		break;
	}
}

bool ABKFx::Water(const UWorld* World, const FVector& At, float Down, FVector& Out, const AActor* Ignore)
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKWet), true, Ignore);
	Params.bReturnFaceIndex = true;
	if (!World || !World->LineTraceSingleByChannel(Hit, At, At - FVector(0, 0, Down), ECC_Visibility, Params) || ABKBreak::Stuff(Hit) != EBKStuff::Water)
	{
		return false;
	}
	Out = Hit.ImpactPoint;
	return true;
}

bool ABKFx::Ice(const UWorld* World, const FVector& At, float Down, const AActor* Ignore)
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKIce), true, Ignore);
	Params.bReturnFaceIndex = true;
	if (!World || !World->LineTraceSingleByChannel(Hit, At, At - FVector(0, 0, Down), ECC_Visibility, Params) || !Hit.GetComponent() || Hit.FaceIndex == INDEX_NONE)
	{
		return false;
	}
	int32 Section = 0;
	const UMaterialInterface* Skin = Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section);
	return Skin && (Skin->GetName().Contains(TEXT("PL_Ice")) || Skin->GetName().Contains(TEXT("HA_Ice")));
}

void ABKFx::Drip(const FVector& At, float Force, bool bSound)
{
	// a crown of drops, a thin column in the middle, then rings
	const int32 Count = FMath::RoundToInt32(5 + 9 * Force);
	for (int32 i = 0; i < Count; ++i)
	{
		const float A = UE_TWO_PI * i / Count + FMath::FRandRange(-0.3f, 0.3f), Out = FMath::FRandRange(50.0f, 120.0f) * Force;
		Puff(At + FVector(0, 0, 2), FLinearColor(0.60f, 0.66f, 0.68f, 0.55f), FMath::FRandRange(1.6f, 3.6f), 3.0f, FMath::FRandRange(0.35f, 0.65f), FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, FMath::FRandRange(130.0f, 330.0f) * Force), 0.0f, 900.0f);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Puff(At, FLinearColor(0.62f, 0.67f, 0.69f, 0.38f), 6.0f * Force, 30.0f * Force, 0.45f, FVector(0, 0, FMath::FRandRange(170.0f, 430.0f) * Force), 0.0f, 900.0f);
	}
	if (UMaterialInterface* Ring = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Life/M_BK_Ring.M_BK_Ring"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		FRing* Free = nullptr;
		for (FRing& It : Rings)
		{
			if (It.Age >= It.Life)
			{
				Free = &It;
				break;
			}
		}
		if (!Free && Rings.Num() < 24)
		{
			UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(this);
			New->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
			New->SetupAttachment(RootComponent);
			New->SetUsingAbsoluteLocation(true);
			New->SetUsingAbsoluteRotation(true);
			New->SetUsingAbsoluteScale(true);
			New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			New->SetCastShadow(false);
			New->RegisterComponent();
			New->SetMaterial(0, Ring);
			Free = &Rings.AddDefaulted_GetRef();
			Free->Mesh = New;
			Free->Skin = New->CreateDynamicMaterialInstance(0);
			RingKeep.Add(New);
		}
		if (Free && Free->Mesh.IsValid())
		{
			Free->Age = 0.0f;
			Free->Life = 1.1f + 0.7f * Force;
			Free->Size = 30.0f + 130.0f * Force;
			Free->Mesh->SetWorldLocation(At + FVector(0, 0, 0.7f));
			Free->Mesh->SetVisibility(true);
		}
	}
	if (bSound)
	{
		BKAsset::Play(this, Force < 0.6f ? TEXT("WaterStep") : TEXT("WaterHit"), At, 0.4f + 0.4f * Force, FMath::FRandRange(0.9f, 1.12f), 2600.0f);
	}
}

void ABKFx::Shatter(const FTransform& Pane, const FVector& Way)
{
	const FVector Middle = Pane.TransformPosition(FVector(0, 0, 50));
	const FVector Size = Pane.GetScale3D().GetAbs();
	const float Front = BKFloor(GetWorld(), Middle + Way * 45.0f);
	const int32 Count = FMath::Clamp(FMath::RoundToInt32(Size.X * Size.Z * 16.0), 14, 46);
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Index = TakePiece(true);
		FPiece& Piece = Pieces[Index];
		const FVector At = Pane.TransformPosition(FVector(FMath::FRandRange(-47.0f, 47.0f), 0.0f, FMath::FRandRange(3.0f, 97.0f)));
		const float Near = FMath::Exp(-static_cast<float>(FVector::Dist(At, Middle)) / 90.0f);
		Piece.Velocity = Way * FMath::FRandRange(20.0f, 120.0f + 420.0f * Near) + FMath::VRand() * 55.0f;
		Piece.Spin = FRotator(FMath::FRandRange(-420.0f, 420.0f), FMath::FRandRange(-420.0f, 420.0f), FMath::FRandRange(-420.0f, 420.0f));
		Piece.Floor = Front;
		Piece.Left = FMath::FRandRange(4.0f, 9.0f);
		Piece.bLies = false;
		Solids[Index]->SetWorldLocationAndRotation(At, (Pane.GetRotation() * FQuat(FVector(1, 0, 0), HALF_PI)).Rotator());
		Solids[Index]->SetWorldScale3D(FVector(FMath::FRandRange(0.05f, 0.22f)));
		Solids[Index]->SetVisibility(true);
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Puff(Pane.TransformPosition(FVector(FMath::FRandRange(-40.0f, 40.0f), 0.0f, FMath::FRandRange(10.0f, 90.0f))), FLinearColor(0.7f, 0.74f, 0.74f, 0.16f), 16.0f, 90.0f, 0.6f, Way * 70.0f);
	}
}

void ABKFx::Tracer(const FVector& From, const FVector& To)
{
	const FVector Way = To - From;
	const float Length = Way.Size();
	if (Length < 250.0f)
	{
		return;
	}
	const int32 i = Take(1);
	FBit& Bit = Bits[i];
	const FVector Direction = Way / Length;
	Bit.Velocity = Direction * 26000.0f;
	Bit.Life = FMath::Clamp((Length - 220.0f) / 26000.0f, 0.02f, 0.3f);
	Bit.Gravity = 0.0f;
	Parts[i]->SetWorldLocationAndRotation(From + Direction * 110.0f, FRotationMatrix::MakeFromZ(Direction).Rotator());
	Parts[i]->SetWorldScale3D(FVector(0.012f, 0.012f, 2.0f));
	Parts[i]->SetVisibility(true);
}

void ABKFx::Shell(const FVector& At, const FVector& Velocity)
{
	const int32 i = Take(2);
	FBit& Bit = Bits[i];
	Bit.Velocity = Velocity;
	Bit.Life = 0.9f;
	Bit.Gravity = 980.0f;
	Bit.Roll = FMath::FRandRange(500.0f, 1100.0f);
	Parts[i]->SetWorldLocationAndRotation(At, FMath::VRand().Rotation());
	Parts[i]->SetWorldScale3D(FVector(0.010f, 0.010f, 0.036f));
	Parts[i]->SetVisibility(true);
}

void ABKFx::Blast(const FVector& At)
{
	Puff(At + FVector(0, 0, 60), FLinearColor(1.0f, 0.42f, 0.10f, 1.0f), 120.0f, 1500.0f, 0.16f, FVector::ZeroVector, 30.0f);
	for (int32 i = 0; i < 9; ++i)
	{
		Puff(At + FMath::VRand() * 80.0f + FVector(0, 0, 60), FLinearColor(1.0f, 0.36f, 0.07f, 0.9f), FMath::FRandRange(70.0f, 130.0f), 420.0f, FMath::FRandRange(0.18f, 0.4f), FMath::VRand() * 420.0f, 9.0f);
		Puff(At + FMath::VRand() * 100.0f + FVector(0, 0, 70), FLinearColor(0.035f, 0.032f, 0.03f, 0.75f), FMath::FRandRange(110.0f, 180.0f), 210.0f, FMath::FRandRange(1.4f, 2.6f), FMath::VRand() * 160.0f + FVector(0, 0, 150));
	}
	for (int32 i = 0; i < 10; ++i)
	{
		Puff(At, FLinearColor(0.10f, 0.085f, 0.07f, 1.0f), FMath::FRandRange(3.0f, 7.0f), 0.0f, 1.0f, (FMath::VRand() + FVector(0, 0, 1)) * FMath::FRandRange(350.0f, 800.0f), 0.0f, 980.0f);
	}
	Flash->SetWorldLocation(At + FVector(0, 0, 120));
	Flash->SetIntensity(240000.0f);
	Flash->SetAttenuationRadius(2200.0f);
	Flash->SetLightColor(FLinearColor(1.0f, 0.55f, 0.22f));
	Flash->SetVisibility(true);
	FlashLeft = 0.18f;
}

void ABKFx::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (FlashLeft > 0.0f)
	{
		FlashLeft -= DeltaSeconds;
		Flash->SetIntensity(240000.0f * FMath::Max(0.0f, FlashLeft / 0.18f));
		Flash->SetVisibility(FlashLeft > 0.0f);
	}
	for (FRing& It : Rings)
	{
		if (It.Age < It.Life && It.Mesh.IsValid() && It.Skin.IsValid())
		{
			It.Age += DeltaSeconds;
			const float T = FMath::Clamp(It.Age / It.Life, 0.0f, 1.0f);
			It.Mesh->SetWorldScale3D(FVector(FMath::Max(0.05f, It.Size * FMath::Sqrt(T) / 50.0f), FMath::Max(0.05f, It.Size * FMath::Sqrt(T) / 50.0f), 1.0f));
			It.Skin->SetScalarParameterValue(TEXT("Alpha"), FMath::Square(1.0f - T));
			It.Mesh->SetVisibility(T < 1.0f);
		}
	}
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector Eye = Camera ? Camera->GetCameraLocation() : FVector::ZeroVector;
	for (int32 i = 0; i < Pieces.Num(); ++i)
	{
		FPiece& Piece = Pieces[i];
		if (Piece.Left <= 0.0f)
		{
			continue;
		}
		Piece.Left -= DeltaSeconds;
		UStaticMeshComponent* Part = Solids[i];
		if (Piece.Left <= 0.0f)
		{
			Part->SetVisibility(false);
			continue;
		}
		if (Piece.bLies)
		{
			continue;
		}
		Piece.Velocity.Z -= 980.0f * DeltaSeconds;
		FVector At = Part->GetComponentLocation() + Piece.Velocity * DeltaSeconds;
		FRotator Turn = Part->GetComponentRotation() + Piece.Spin * DeltaSeconds;
		if (At.Z < Piece.Floor + 0.6f)
		{
			At.Z = Piece.Floor + 0.6f;
			if (Piece.Velocity.Z < -170.0f)
			{
				Piece.Velocity = FVector(Piece.Velocity.X * 0.5, Piece.Velocity.Y * 0.5, Piece.Velocity.Z * -0.26);
				Piece.Spin *= 0.6f;
			}
			else
			{
				Piece.bLies = true;
				Turn = FRotator(FMath::FRandRange(-6.0f, 6.0f), Turn.Yaw, FMath::FRandRange(-6.0f, 6.0f));
			}
		}
		Part->SetWorldLocationAndRotation(At, Turn);
	}
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		FBit& Bit = Bits[i];
		if (Bit.Age >= Bit.Life)
		{
			continue;
		}
		Bit.Age += DeltaSeconds;
		UStaticMeshComponent* Part = Parts[i];
		if (Bit.Age >= Bit.Life)
		{
			Part->SetVisibility(false);
			continue;
		}
		Bit.Velocity.Z -= Bit.Gravity * DeltaSeconds;
		if (Bit.Kind == 0)
		{
			Bit.Velocity *= FMath::Exp(-DeltaSeconds * (Bit.Gravity > 0.0f ? 0.6f : 2.6f));
			Bit.Size += Bit.Grow * DeltaSeconds;
		}
		const FVector At = Part->GetComponentLocation() + Bit.Velocity * DeltaSeconds;
		if (Bit.Kind == 0)
		{
			const FRotator Face = FRotationMatrix::MakeFromZX(Eye - At, FVector(FMath::Cos(Bit.Roll), FMath::Sin(Bit.Roll), 0.4f)).Rotator();
			Part->SetWorldLocationAndRotation(At, Face);
			Part->SetWorldScale3D(FVector(Bit.Size / 50.0f));
			if (Paints[i])
			{
				const float Left = 1.0f - Bit.Age / Bit.Life;
				Paints[i]->SetScalarParameterValue(TEXT("Fade"), Bit.Alpha * Left);
			}
		}
		else if (Bit.Kind == 1)
		{
			Part->SetWorldLocation(At);
		}
		else
		{
			Part->SetWorldLocation(At);
			Part->AddLocalRotation(FRotator(Bit.Roll * DeltaSeconds, 0.0f, Bit.Roll * 0.6f * DeltaSeconds));
		}
	}
}

// ---------------------------------------------------------------- Pickup

ABKPickup::ABKPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(8.0f);
	SetMinNetUpdateFrequency(1.0f);
	SetNetCullDistanceSquared(FMath::Square(9000.0f));
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(6.0f, 30.0f, 6.0f));
	Box->SetCollisionProfileName(FName("PhysicsActor"));
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Box->SetCanEverAffectNavigation(false);
	Box->SetSimulatePhysics(false);
	Box->SetLinearDamping(0.4f);
	Box->SetAngularDamping(1.2f);
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(Box);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

const FBKBlade& FBKBlade::Get(int32 Id)
{
	static const FBKBlade All[Num] = {
		//  name                      model                 dmg  reach   time  uses force many kind lean
		{ TEXT("Кухонный нож"),       TEXT("Knife"),        36.0f, 165.0f, 0.42f, 22, 120.0f, 1, 0, 52.0f },
		{ TEXT("Топорик для мяса"),   TEXT("Cleaver"),      52.0f, 165.0f, 0.55f, 26, 190.0f, 1, 0, 40.0f },
		{ TEXT("Сковорода"),          TEXT("Pan"),          32.0f, 180.0f, 0.55f, 24, 430.0f, 2, 2, 34.0f },
		{ TEXT("Скалка"),             TEXT("Pin"),          34.0f, 180.0f, 0.50f, 14, 330.0f, 1, 1, 34.0f },
		{ TEXT("Бита"),               TEXT("Bat"),          56.0f, 215.0f, 0.66f, 24, 560.0f, 3, 1, 30.0f },
		{ TEXT("Хоккейная клюшка"),   TEXT("Stick"),        44.0f, 250.0f, 0.68f, 18, 480.0f, 3, 1, 26.0f },
		{ TEXT("Огнетушитель"),       TEXT("Extinguisher"), 50.0f, 175.0f, 0.85f, 30, 620.0f, 2, 2, 8.0f },
		{ TEXT("Бутылка"),            TEXT("Bottle"),       40.0f, 170.0f, 0.48f, 1,  240.0f, 1, 3, 30.0f },
		{ TEXT("Пожарный топор"),     TEXT("Axe"),          98.0f, 205.0f, 0.82f, 34, 420.0f, 2, 0, 30.0f },
		{ TEXT("Лом"),                TEXT("Crowbar"),      58.0f, 200.0f, 0.60f, 60, 390.0f, 2, 2, 32.0f },
		{ TEXT("Кувалда"),            TEXT("Sledge"),       120.0f, 210.0f, 1.02f, 50, 760.0f, 3, 1, 26.0f },
		{ TEXT("Трубный ключ"),       TEXT("Wrench"),       50.0f, 180.0f, 0.54f, 50, 320.0f, 1, 2, 36.0f },
		{ TEXT("Лопата"),             TEXT("Spade"),        54.0f, 235.0f, 0.74f, 30, 470.0f, 3, 2, 26.0f },
	};
	return All[FMath::Clamp(Id, 0, Num - 1)];
}

/** How a thing lies when somebody has put it down */
static FRotator BKFlat(EBKItem Item, float Yaw)
{
	if (!FBKBlade::Is(Item))
	{
		return FRotator(static_cast<int32>(Item) < FBKGun::Num ? 0.0f : 0.0f, Yaw, static_cast<int32>(Item) < FBKGun::Num ? 90.0f : 0.0f);
	}
	switch (Item)
	{
	case EBKItem::Extinguisher: return FRotator(0.0f, Yaw, 0.0f);
	case EBKItem::Bottle: return FRotator(0.0f, Yaw, 180.0f);
	case EBKItem::Pan: case EBKItem::Spade: return FRotator(0.0f, Yaw, 90.0f);
	default: return FRotator(90.0f, Yaw, 0.0f);
	}
}

ABKPickup* ABKPickup::Lay(UWorld* World, EBKItem Item, const FVector& From, float Yaw, float Down)
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKLay), true);
	const bool bStands = Item == EBKItem::Extinguisher;
	if (!World || !World->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, Down), ECC_Visibility, Params) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.8f)
	{
		return nullptr;
	}
	const FRotator Turn = BKFlat(Item, bStands ? Yaw : Yaw + FMath::FRandRange(-12.0f, 12.0f));
	const FTransform Spot(Turn, Hit.ImpactPoint);
	ABKPickup* New = World->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (New)
	{
		New->Item = Item;
		New->bLies = true;
		New->FinishSpawning(Spot);
		// the middle of the thing is over the surface by half of its height in this pose
		const FVector Half = New->Box->GetUnscaledBoxExtent();
		const FMatrix Axes = FRotationMatrix(Turn);
		const double Rise = FMath::Abs(Axes.GetScaledAxis(EAxis::X).Z) * Half.X + FMath::Abs(Axes.GetScaledAxis(EAxis::Y).Z) * Half.Y + FMath::Abs(Axes.GetScaledAxis(EAxis::Z).Z) * Half.Z;
		New->SetActorLocation(Hit.ImpactPoint + FVector(0, 0, FMath::Max(0.4, Rise - 1.2)), false, nullptr, ETeleportType::TeleportPhysics);
		New->Home = New->GetActorTransform();
	}
	return New;
}

const TCHAR* ABKPickup::ItemName(EBKItem InItem)
{
	switch (InItem)
	{
	case EBKItem::Grenade: return TEXT("Граната");
	case EBKItem::Medkit: return TEXT("Аптечка");
	case EBKItem::Ammo: return TEXT("Патроны");
	case EBKItem::Naswai: return TEXT("Насвай");
	default: return FBKBlade::Is(InItem) ? FBKBlade::Get(FBKBlade::Of(InItem)).Name : FBKGun::Get(static_cast<int32>(InItem)).Name;
	}
}

void ABKPickup::Show()
{
	FString Path;
	switch (Item)
	{
	case EBKItem::Grenade: Path = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67"); break;
	case EBKItem::Medkit: Path = TEXT("/Game/Birkun/Weapons/SM_WPN_Medkit"); break;
	case EBKItem::Ammo: Path = TEXT("/Game/Birkun/Props/Mesh/SM_PH_AmmoBox"); break;
	case EBKItem::Naswai: Path = TEXT("/Game/Birkun/Weapons/SM_WPN_Naswai"); break;
	default: Path = FBKBlade::Is(Item) ? FBKBlade::Get(FBKBlade::Of(Item)).Path() : FBKGun::Get(static_cast<int32>(Item)).Path(); break;
	}
	if (UStaticMesh* Mesh = BKAsset::Mesh(Path))
	{
		Model->SetStaticMesh(Mesh);
		const FBox Bounds = Mesh->GetBoundingBox();
		Box->SetBoxExtent(FVector(FMath::Max(2.5, Bounds.GetExtent().X), FMath::Max(2.5, Bounds.GetExtent().Y), FMath::Max(2.5, Bounds.GetExtent().Z)));
		Model->SetRelativeLocation(-Bounds.GetCenter());
	}
}

void ABKPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKPickup, Item);
}

void ABKPickup::OnRep_Item()
{
	Show();
}

void ABKPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Show();
}

void ABKPickup::BeginPlay()
{
	Super::BeginPlay();
	Show();
	if (bLies)
	{
		return;
	}
	if (HasAuthority() && Mag < 0 && Reserve < 0 && Item == EBKItem::Naswai)
	{
		Home = GetActorTransform();	// somebody left it here: on a bench, on a table
	}
	else if (HasAuthority() && Mag < 0 && Reserve < 0)
	{
		// a thing of the level: it drops from a hand height and lies the way it falls
		const bool bLong = static_cast<int32>(Item) < FBKGun::Num;
		Home = GetActorTransform();
		const FRotator Turn(bLong ? (FMath::RandBool() ? 84.0f : -84.0f) : FMath::FRandRange(-5.0f, 5.0f), GetActorRotation().Yaw, FMath::FRandRange(-6.0f, 6.0f));
		SetActorLocationAndRotation(GetActorLocation() + FVector(0, 0, 14.0f), Turn, false, nullptr, ETeleportType::TeleportPhysics);
		Box->SetSimulatePhysics(true);
		GetWorldTimerManager().SetTimer(Rest, this, &ABKPickup::Settle, FMath::FRandRange(3.0f, 4.0f), false);
	}
	else if (HasAuthority())
	{
		SetLifeSpan(240.0f);
	}
}

void ABKPickup::Settle()
{
	const FVector Moved = GetActorLocation() - Home.GetLocation();
	Box->SetSimulatePhysics(false);
	if (Moved.Z < -120.0f || Moved.Size2D() > 160.0f)
	{
		SetActorTransform(Home, false, nullptr, ETeleportType::TeleportPhysics);	// it fell through something
	}
}

void ABKPickup::Throw(const FVector& Velocity)
{
	Show();
	Box->SetSimulatePhysics(true);
	Box->SetPhysicsLinearVelocity(Velocity);
	Box->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 260.0f);
}

FString ABKPickup::GetPrompt(const ABKHero* Hero) const
{
	if (Item == EBKItem::Ammo)
	{
		return TEXT("[E] Взять патроны");
	}
	if (static_cast<int32>(Item) < FBKGun::Num || FBKBlade::Is(Item))
	{
		return FString::Printf(TEXT("[E] Взять: %s"), ItemName(Item));
	}
	return FString::Printf(TEXT("[E] %s"), ItemName(Item));
}

/** The player himself knows whether he needs it */
bool ABKPickup::UseHere(ABKHero* Hero)
{
	return !Hero || !Hero->Wants(this);
}

/** The host gives it to the first who has asked */
void ABKPickup::Use(ABKHero* Hero)
{
	if (Hero && bReady && Item != EBKItem::Ammo)
	{
		bReady = false;
		Hero->ClientGot(Item, Mag, Reserve);
		Destroy();
	}
}

// ---------------------------------------------------------------- Grenade

ABKGrenade::ABKGrenade()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	RootComponent = Model;
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABKGrenade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABKGrenade, First, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABKGrenade, bContact, COND_InitialOnly);
}

void ABKGrenade::Launch(const FVector& Velocity, bool bInContact)
{
	First = Velocity;
	bContact = bInContact;
}

/** Flies the same way on every machine, only the host decides about the harm */
void ABKGrenade::BeginPlay()
{
	Super::BeginPlay();
	Model->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67")));
	Speed = First;
	Fuse = bContact ? 6.0f : 2.4f;
}

void ABKGrenade::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Fuse -= DeltaSeconds;
	if (Fuse <= 0.0f)
	{
		Burst(GetActorLocation(), 620.0f, 260.0f);
		return;
	}
	Speed.Z -= 980.0f * DeltaSeconds;
	const FVector From = GetActorLocation();
	FVector To = From + Speed * DeltaSeconds;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKGrenade), false, this);
	Params.AddIgnoredActor(GetOwner());
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	if (bContact)
	{
		Objects.AddObjectTypesToQuery(ECC_Pawn);
	}
	FHitResult Hit;
	if (GetWorld()->SweepSingleByObjectType(Hit, From, To, FQuat::Identity, Objects, FCollisionShape::MakeSphere(4.0f), Params))
	{
		if (bContact)
		{
			Burst(Hit.Location, 560.0f, 300.0f);
			return;
		}
		To = Hit.Location + Hit.Normal * 0.5f;
		const float Loud = Speed.Size();
		Speed = FMath::GetReflectionVector(Speed, Hit.Normal) * 0.42f;
		if (Hit.Normal.Z > 0.7f && Speed.Size() < 90.0f)
		{
			Speed = FVector::ZeroVector;
		}
		if (Loud > 160.0f)
		{
			BKAsset::Play(this, TEXT("Clink"), To, 0.6f, FMath::FRandRange(0.9f, 1.1f), 1800.0f);
		}
	}
	SetActorLocation(To);
	AddActorLocalRotation(FRotator(Speed.Size() * 0.9f * DeltaSeconds, 0.0f, Speed.Size() * 0.5f * DeltaSeconds));
}

void ABKGrenade::Burst(const FVector& At, float Radius, float Damage)
{
	SetActorTickEnabled(false);
	SetActorHiddenInGame(true);
	if (HasAuthority())
	{
		Explode(GetWorld(), At, GetOwner(), Radius, Damage);
		SetLifeSpan(0.5f);
	}
}

void ABKGrenade::Explode(UWorld* World, const FVector& At, AActor* Causer, float Radius, float Damage)
{
	if (!World)
	{
		return;
	}
	if (ABKDirector* Director = ABKDirector::Get(World))
	{
		Director->MulticastBlast(At);
		if (ABKBreak* City = ABKBreak::Get(World))
		{
			City->Burst(At, 1150.0f);
		}
		const TArray<ABKInfected*> Copy = Director->GetInfected();
		for (ABKInfected* It : Copy)
		{
			if (!IsValid(It) || It->IsDead())
			{
				continue;
			}
			const FVector Way = It->GetActorLocation() - At;
			const float Far = Way.Size();
			if (Far < Radius)
			{
				const float Part = 1.0f - 0.7f * Far / Radius;
				It->Knock(Way.GetSafeNormal2D() * 900.0f * Part + FVector(0, 0, 420.0f * Part), 1.6f, Damage * Part, Causer);
			}
		}
		Director->AlertAround(At, 6000.0f);
	}
}

// ---------------------------------------------------------------- A thing thrown by hand

ABKThrown::ABKThrown()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	RootComponent = Model;
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABKThrown::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABKThrown, First, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABKThrown, Blade, COND_InitialOnly);
}

void ABKThrown::Launch(int32 InBlade, int32 InUses, const FVector& Velocity)
{
	Blade = static_cast<uint8>(FMath::Clamp(InBlade, 0, FBKBlade::Num - 1));
	Uses = InUses;
	First = Velocity;
}

void ABKThrown::BeginPlay()
{
	Super::BeginPlay();
	Model->SetStaticMesh(BKAsset::Mesh(FBKBlade::Get(Blade).Path()));
	Speed = First;
}

void ABKThrown::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (bOver)
	{
		return;
	}
	if (Age > 8.0f)
	{
		bOver = true;
		if (HasAuthority())
		{
			Destroy();
		}
		return;
	}
	Speed.Z -= 980.0f * DeltaSeconds;
	const FVector From = GetActorLocation();
	const FVector To = From + Speed * DeltaSeconds;
	const ABKDirector* Director = ABKDirector::Get(this);
	const FBKBlade& Spec = FBKBlade::Get(Blade);
	// somebody on the way
	if (Director)
	{
		const TArray<ABKInfected*> Copy = Director->GetInfected();
		for (ABKInfected* It : Copy)
		{
			if (!IsValid(It) || It->IsDead())
			{
				continue;
			}
			const FVector Foot = It->GetActorLocation() - FVector(0, 0, 80), Top = It->GetActorLocation() + FVector(0, 0, 85);
			FVector A, B;
			FMath::SegmentDistToSegmentSafe(From, To, Foot, Top, A, B);
			if (FVector::DistSquared(A, B) < FMath::Square(34.0f))
			{
				const bool bHead = B.Z > It->GetActorLocation().Z + 52.0;
				if (ABKFx* Fx = ABKFx::Get(this))
				{
					Fx->Impact(A, -Speed.GetSafeNormal(), true);
				}
				if (HasAuthority())
				{
					It->Wound(Spec.Damage * (bHead ? 2.0f : 1.35f), Speed.GetSafeNormal(), bHead, GetOwner());
					if (!It->IsDead())
					{
						It->Knock(Speed.GetSafeNormal2D() * (Spec.Force * 0.8f + 120.0f) + FVector(0, 0, 110), 1.1f, 0.0f, GetOwner());
					}
				}
				FHitResult Body;
				Body.ImpactPoint = A;
				Body.ImpactNormal = -Speed.GetSafeNormal();
				Land(Body);
				return;
			}
		}
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKThrown), false, this);
	Params.AddIgnoredActor(GetOwner());
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	if (GetWorld()->SweepSingleByObjectType(Hit, From, To, FQuat::Identity, Objects, FCollisionShape::MakeSphere(5.0f), Params))
	{
		if (HasAuthority())
		{
			if (ABKBreak* City = ABKBreak::Get(this))
			{
				FBKFind Thing;
				if (City->Find(From, To + Speed.GetSafeNormal() * 12.0f, Thing))
				{
					Thing.Strike.Force = 90;
					City->Take(Thing.Strike);
				}
			}
		}
		Land(Hit);
		return;
	}
	SetActorLocation(To);
	AddActorLocalRotation(FRotator(0.0f, 0.0f, 760.0f * DeltaSeconds));
}

void ABKThrown::Land(const FHitResult& Hit)
{
	bOver = true;
	const FVector At = Hit.ImpactPoint + Hit.ImpactNormal * 6.0f;
	const FBKBlade& Spec = FBKBlade::Get(Blade);
	const bool bGlass = Spec.Kind == 3;
	if (bGlass)
	{
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Chips(At, Hit.ImpactNormal, 16, FLinearColor(0.02f, 0.07f, 0.03f), 3.2f, true, 320.0f);
			Fx->Puff(At, FLinearColor(0.35f, 0.25f, 0.20f, 0.4f), 8.0f, 60.0f, 0.5f);
		}
		BKAsset::Play(this, TEXT("Bottle"), At, 1.0f, FMath::FRandRange(0.94f, 1.08f), 5200.0f);
		Model->SetVisibility(false);
	}
	else
	{
		BKAsset::Play(this, Spec.Kind == 2 ? TEXT("Clang") : TEXT("Bonk"), At, 0.9f, FMath::FRandRange(0.9f, 1.1f), 3600.0f);
	}
	if (!HasAuthority())
	{
		return;
	}
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Lure(At, bGlass ? 3400.0f : 2000.0f);
	}
	if (bGlass || Uses <= 1)
	{
		SetLifeSpan(0.6f);
		return;
	}
	const FTransform Spot(GetActorRotation(), At + FVector(0, 0, 6));
	if (ABKPickup* New = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		New->Item = FBKBlade::Item(Blade);
		New->Mag = Uses;
		New->Reserve = 0;
		New->FinishSpawning(Spot);
		New->Throw(FMath::GetReflectionVector(Speed, Hit.ImpactNormal) * 0.22f);
	}
	Destroy();
}

// ---------------------------------------------------------------- Fire

ABKFire::ABKFire()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.0f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Flame%d"), i));
		Flame->SetupAttachment(RootComponent);
		Flame->SetUsingAbsoluteRotation(true);
		Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flame->SetCastShadow(false);
		Flames.Add(Flame);
	}
	Smoke = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Smoke"));
	Smoke->SetupAttachment(RootComponent);
	Smoke->SetUsingAbsoluteRotation(true);
	Smoke->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Smoke->SetCastShadow(false);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetLightColor(FLinearColor(1.0f, 0.42f, 0.12f));
	Light->SetCastShadows(false);
	Light->SetSourceRadius(40.0f);
}

void ABKFire::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Seed = FMath::Frac(FMath::Abs(static_cast<float>(GetActorLocation().X * 0.0137 + GetActorLocation().Y * 0.0071))) * 10.0f;
	UStaticMesh* Card = BKAsset::Mesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Hot = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_FX_Flame.M_FX_Flame"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInterface* Grey = LoadObject<UMaterialInterface>(nullptr, bOnlySmoke ? TEXT("/Game/Birkun/Fx/MI_FX_FarSmoke.MI_FX_FarSmoke") : TEXT("/Game/Birkun/Fx/M_FX_Column.M_FX_Column"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	for (int32 i = 0; i < Flames.Num(); ++i)
	{
		const float Tall = (i == 0 ? 2.4f : 1.5f) * Size;
		Flames[i]->SetStaticMesh(Card);
		Flames[i]->SetMaterial(0, Hot);
		Flames[i]->SetRelativeLocation(FVector((i == 1 ? 95.0f : i == 2 ? -80.0f : 0.0f) * Size, (i == 1 ? 35.0f : i == 2 ? -40.0f : 0.0f) * Size, Tall * 42.0f));
		Flames[i]->SetRelativeScale3D(FVector(Tall * 0.72f, Tall, 1.0f));
		Flames[i]->SetVisibility(!bOnlySmoke);
		Flames[i]->SetCullDistance(16000.0f);
	}
	const float Wide = bOnlySmoke ? 60.0f * Size : 7.0f * Size, High = bOnlySmoke ? 210.0f * Size : 21.0f * Size;
	Smoke->SetStaticMesh(Card);
	Smoke->SetMaterial(0, Grey);
	Smoke->SetRelativeLocation(FVector(0, 0, High * 50.0f + (bOnlySmoke ? -200.0f : 60.0f * Size)));
	Smoke->SetRelativeScale3D(FVector(Wide, High, 1.0f));
	Light->SetVisibility(!bOnlySmoke);
	Light->SetRelativeLocation(FVector(0, 0, 130.0f * Size));
	Light->SetAttenuationRadius(1300.0f * Size);
	Light->SetIntensity(9000.0f * Size);
	Light->MaxDrawDistance = 9000.0f;
	Light->MaxDistanceFadeRange = 1500.0f;
}

void ABKFire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return;
	}
	// cards stand upright and turn to the eyes
	const FVector Eye = Camera->GetCameraLocation();
	auto Face = [&Eye](UStaticMeshComponent* Card)
	{
		const FVector Way = (Eye - Card->GetComponentLocation()).GetSafeNormal2D();
		if (!Way.IsNearlyZero())
		{
			Card->SetWorldRotation(FRotationMatrix::MakeFromZY(Way, FVector(0, 0, -1)).Rotator());
		}
	};
	Face(Smoke);
	if (bOnlySmoke || FVector::DistSquared(Eye, GetActorLocation()) > FMath::Square(16000.0))
	{
		return;
	}
	for (UStaticMeshComponent* It : Flames)
	{
		Face(It);
	}
	const float T = static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) + Seed * 7.0f;
	Light->SetIntensity(9000.0f * Size * (0.75f + 0.35f * FMath::PerlinNoise1D(T * 7.0f) + 0.2f * FMath::PerlinNoise1D(T * 17.0f)));
}
