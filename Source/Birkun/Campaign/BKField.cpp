// Bir kun: what is under the feet all over the city, the grass and litter round the player and the far crowd of the dead

#include "BKField.h"

#include "BKCampaign.h"
#include "BKEvening.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace BKGround
{
	static TArray<uint8> Map;		// two cells in a byte
	static int32 Side = -1;

	static void Load()
	{
		Side = 0;
		TArray<uint8> File;
		if (!FFileHelper::LoadFileToArray(File, *(FPaths::ProjectContentDir() / TEXT("Text/ground.bin"))) || File.Num() < 9)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: no map of the ground"));
			return;
		}
		int32 Size = 0;
		FMemory::Memcpy(&Size, File.GetData(), 4);
		if (Size < 16 || Size > 16000)
		{
			return;
		}
		Map.SetNumUninitialized(Size * Size / 2);
		if (FCompression::UncompressMemory(NAME_Zlib, Map.GetData(), Map.Num(), File.GetData() + 4, File.Num() - 4))
		{
			Side = Size;
		}
	}

	uint8 At(double X, double Y)
	{
		if (Side < 0)
		{
			Load();
		}
		const int32 U = FMath::FloorToInt32(X / 200.0) + Side / 2;
		const int32 V = FMath::FloorToInt32(-Y / 200.0) + Side / 2;
		if (U < 0 || V < 0 || U >= Side || V >= Side)
		{
			return House;
		}
		const int32 Index = V * Side + U;
		const uint8 Pair = Map[Index >> 1];
		return (Index & 1) ? (Pair >> 4) : (Pair & 15);
	}

	bool Walk(double X, double Y)
	{
		const uint8 K = At(X, Y);
		return K != House && K != Water && K != Ramp && K != Ariq;
	}
}

namespace
{
	TWeakObjectPtr<ABKField> GField;
	constexpr int32 FieldWide = 13;				// cells in a row
	constexpr double FieldCellSize = 1200.0;
	constexpr int32 FieldCrowdSize = 260;
	constexpr float FieldNear = 4200.0f;			// here a far one becomes a real one

	uint32 FieldHash(int32 X, int32 Y)
	{
		uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return H ^ (H >> 16);
	}
	float FieldSmooth(double X, double Y)
	{
		const int32 A = FMath::FloorToInt32(X), B = FMath::FloorToInt32(Y);
		float U = static_cast<float>(X - A), V = static_cast<float>(Y - B);
		U = U * U * (3 - 2 * U);
		V = V * V * (3 - 2 * V);
		auto H = [](int32 P, int32 Q) { return (FieldHash(P, Q) & 0xffff) / 65535.0f; };
		return FMath::Lerp(FMath::Lerp(H(A, B), H(A + 1, B), U), FMath::Lerp(H(A, B + 1), H(A + 1, B + 1), U), V);
	}
}

ABKField::ABKField()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

ABKField* ABKField::Get(const UObject* World)
{
	return GField.IsValid() && World && GField->GetWorld() == World->GetWorld() ? GField.Get() : nullptr;
}

void ABKField::BeginPlay()
{
	Super::BeginPlay();
	GField = this;
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Plant();
	for (int32 i = 0; i < 10; ++i)
	{
		UStaticMesh* Body = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Birkun/People/Far/SM_Far_%d"), i), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Body)
		{
			break;
		}
		UInstancedStaticMeshComponent* New = NewObject<UInstancedStaticMeshComponent>(this);
		New->SetStaticMesh(Body);
		New->SetupAttachment(RootComponent);
		New->SetMobility(EComponentMobility::Movable);
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetCanEverAffectNavigation(false);
		New->SetNumCustomDataFloats(5);
		New->SetHasPerInstancePrevTransforms(true);
		New->SetCastShadow(false);
		New->bAffectDistanceFieldLighting = false;
		New->RegisterComponent();
		Dead.Add(New);
	}
	// speeds of the baked clips lie beside the meshes
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Text/far.txt")));
	for (const FString& It : Lines)
	{
		TArray<FString> W;
		It.ParseIntoArrayWS(W);
		if (W.Num() > 1)
		{
			Walks.Add(FCString::Atof(*W[0]));
			Runs.Add(FCString::Atof(*W[1]));
			Seeds.Add(W.Num() > 2 ? FCString::Atoi(*W[2]) : 0);
		}
	}
	while (Walks.Num() < Dead.Num())
	{
		Walks.Add(90.0f);
		Runs.Add(420.0f);
		Seeds.Add(0);
	}
	Before.SetNum(Dead.Num());
	if (Dead.Num())
	{
		Far.SetNum(FieldCrowdSize);
		for (int32 i = 0; i < Far.Num(); ++i)
		{
			Far[i].Model = static_cast<uint8>(i % Dead.Num());
			Far[i].Fall = 99.0f;
		}
		const FTransform Nowhere(FRotator::ZeroRotator, FVector(0, 0, -90000), FVector(0.01));
		for (int32 m = 0; m < Dead.Num(); ++m)
		{
			TArray<FTransform> Start;
			Start.Init(Nowhere, (FieldCrowdSize + Dead.Num() - 1 - m) / Dead.Num());
			Dead[m]->AddInstances(Start, false, true);
		}
	}
}

void ABKField::EndPlay(const EEndPlayReason::Type Why)
{
	if (GField.Get() == this)
	{
		GField.Reset();
	}
	Super::EndPlay(Why);
}

// ---------------------------------------------------------------- grass, weeds, litter

void ABKField::Plant()
{
	auto Add = [this](const TCHAR* Path, uint8 Sort, int32 Each, float Small, float Big, float Cull, bool bShadow)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: no plant %s"), Path);
			return;
		}
		UInstancedStaticMeshComponent* New = NewObject<UInstancedStaticMeshComponent>(this);
		New->SetStaticMesh(Mesh);
		New->SetupAttachment(RootComponent);
		New->SetMobility(EComponentMobility::Movable);
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetCanEverAffectNavigation(false);
		New->SetCastShadow(bShadow);
		New->bAffectDistanceFieldLighting = false;
		New->SetCullDistances(static_cast<int32>(Cull * 0.75f), static_cast<int32>(Cull));
		New->RegisterComponent();
		const FTransform Nowhere(FRotator::ZeroRotator, FVector(0, 0, -90000), FVector(0.01));
		TArray<FTransform> Start;
		Start.Init(Nowhere, FieldWide * FieldWide * Each);
		New->AddInstances(Start, false, true);
		Meshes.Add(New);
		FKind Kind;
		Kind.Mesh = New;
		Kind.Each = Each;
		Kind.Small = Small;
		Kind.Big = Big;
		Kind.Sort = Sort;
		Kinds.Add(Kind);
	};
	const FString Yard = TEXT("/Game/Birkun/City2/Yard/SM_YD_Tuft_");
	for (int32 i = 0; i < 4; ++i)
	{
		Add(*(Yard + FString::FromInt(i)), 0, i == 3 ? 7 : 12, 0.9f, 2.0f, 7000.0f, false);
	}
	for (const TCHAR* It : { TEXT("SM_PH_GrassA_2"), TEXT("SM_PH_GrassA_9"), TEXT("SM_PH_GrassA_17"), TEXT("SM_PH_GrassB_1") })
	{
		Add(*(FString(TEXT("/Game/Birkun/Props/Mesh/")) + It), 0, 5, 0.9f, 1.7f, 5200.0f, false);
	}
	for (const TCHAR* It : { TEXT("SM_PH_Weed_0"), TEXT("SM_PH_Weed_2"), TEXT("SM_PH_Dandelion_1"), TEXT("SM_PH_Dandelion_3"), TEXT("SM_PH_Nettle_1") })
	{
		Add(*(FString(TEXT("/Game/Birkun/Props/Mesh/")) + It), 1, 3, 0.9f, 1.6f, 6000.0f, false);
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Add(*FString::Printf(TEXT("/Game/Birkun/Street/SM_DB_Litter_%d"), i), 2, 1, 0.8f, 1.3f, 7500.0f, false);
		Add(*FString::Printf(TEXT("/Game/Birkun/Street/SM_DB_Rock_%d"), i), 3, 2, 0.10f, 0.42f, 6500.0f, false);
	}
	Cells.Init(FIntPoint(MAX_int32, 0), FieldWide * FieldWide);
}

void ABKField::Cell(int32 Slot, const FIntPoint& Where)
{
	Cells[Slot] = Where;
	FRandomStream Dice(static_cast<int32>(FieldHash(Where.X, Where.Y)));
	// the grass grows in patches
	FVector2D Heart[9];
	for (FVector2D& It : Heart)
	{
		It = FVector2D((Where.X + Dice.FRand()) * FieldCellSize, (Where.Y + Dice.FRand()) * FieldCellSize);
	}
	TArray<FTransform> New;
	for (const FKind& Kind : Kinds)
	{
		New.Reset();
		for (int32 i = 0; i < Kind.Each; ++i)
		{
			FVector2D At;
			if (Kind.Sort == 0 && Dice.FRand() < 0.72f)
			{
				const float Turn = Dice.FRandRange(0.0f, UE_TWO_PI), Way = 170.0f * FMath::Sqrt(Dice.FRand());
				At = Heart[Dice.RandHelper(9)] + FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * Way;
			}
			else
			{
				At = FVector2D((Where.X + Dice.FRand()) * FieldCellSize, (Where.Y + Dice.FRand()) * FieldCellSize);
			}
			const float Luck = Dice.FRand(), Turn = Dice.FRandRange(0.0f, 360.0f), Size = Dice.FRandRange(Kind.Small, Kind.Big);
			const uint8 K = BKGround::At(At.X, At.Y);
			const float Lush = FieldSmooth(At.X / 900.0, At.Y / 900.0);
			float Want = 0.0f;
			switch (K)
			{
			case BKGround::Grass: Want = Kind.Sort == 0 ? 0.95f : Kind.Sort == 1 ? 0.55f : Kind.Sort == 2 ? 0.22f : 0.2f; break;
			case BKGround::Wood: Want = Kind.Sort == 0 ? 1.0f : Kind.Sort == 1 ? 0.8f : Kind.Sort == 2 ? 0.2f : 0.35f; break;
			case BKGround::Farm: Want = Kind.Sort == 0 ? 0.9f : Kind.Sort == 1 ? 0.6f : Kind.Sort == 2 ? 0.05f : 0.3f; break;
			case BKGround::Pitch: Want = Kind.Sort == 2 ? 0.08f : 0.0f; break;
			case BKGround::Road: Want = Kind.Sort == 2 ? 0.16f : Kind.Sort == 3 ? 0.10f : 0.0f; break;
			case BKGround::Pave: Want = Kind.Sort == 2 ? 0.25f : Kind.Sort == 3 ? 0.18f : Kind.Sort == 0 ? 0.02f : 0.015f; break;
			case BKGround::Rail: Want = Kind.Sort == 0 ? 0.25f : Kind.Sort == 1 ? 0.3f : 0.3f; break;
			case BKGround::Bare: case BKGround::Yard: case BKGround::Works: Want = (Kind.Sort == 0 ? 0.35f + 0.75f * Lush : Kind.Sort == 1 ? 0.7f * Lush : Kind.Sort == 2 ? 0.45f : 0.65f); break;
			default: break;
			}
			if (Luck < Want)
			{
				New.Emplace(FRotator(0.0f, Turn, 0.0f), FVector(At.X, At.Y, Kind.Sort == 3 ? -4.0f * Size : -1.0f), FVector(Size));
			}
			else
			{
				New.Emplace(FRotator::ZeroRotator, FVector(At.X, At.Y, -90000.0), FVector(0.01));
			}
		}
		Kind.Mesh->BatchUpdateInstancesTransforms(Slot * Kind.Each, New, true, false, true);
	}
}

void ABKField::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	const bool bLow = Eye.Z > -600.0 && Eye.Z < 6500.0;
	for (UInstancedStaticMeshComponent* It : Meshes)
	{
		if (It->IsVisible() != bLow)
		{
			It->SetVisibility(bLow);
		}
	}
	if (bLow && Kinds.Num())
	{
		const FIntPoint Mid(FMath::FloorToInt32(Eye.X / FieldCellSize), FMath::FloorToInt32(Eye.Y / FieldCellSize));
		int32 Budget = bStarted ? 2 : FieldWide * FieldWide;
		for (int32 Ring = 0; Ring <= FieldWide / 2 && Budget > 0; ++Ring)
		{
			for (int32 X = -Ring; X <= Ring && Budget > 0; ++X)
			{
				for (int32 Y = -Ring; Y <= Ring && Budget > 0; ++Y)
				{
					if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) != Ring)
					{
						continue;
					}
					const FIntPoint Where = Mid + FIntPoint(X, Y);
					const int32 Slot = ((Where.X % FieldWide + FieldWide) % FieldWide) * FieldWide + (Where.Y % FieldWide + FieldWide) % FieldWide;
					if (Cells[Slot] != Where)
					{
						Cell(Slot, Where);
						--Budget;
					}
				}
			}
		}
	}
	if (Dead.Num())
	{
		Crowd(FMath::Min(DeltaSeconds, 0.1f));
	}
	bStarted = true;
}

// ---------------------------------------------------------------- the far crowd

int32 ABKField::Count() const
{
	int32 Out = 0;
	for (const FBKFar& It : Far)
	{
		Out += It.Fall < 0.0f ? 1 : 0;
	}
	return Out;
}

bool ABKField::Birth(FBKFar& Out, const FVector& Eye, const FVector& Look, bool bFirst) const
{
	const float Turn = FMath::FRandRange(0.0f, UE_TWO_PI);
	const float Way = FMath::FRandRange(5400.0f, 17500.0f);
	const FVector2D At(Eye.X + FMath::Cos(Turn) * Way, Eye.Y + FMath::Sin(Turn) * Way);
	for (int32 i = 0; i < 5; ++i)
	{
		if (!BKGround::Walk(At.X + (i == 1 ? 220.0 : i == 2 ? -220.0 : 0.0), At.Y + (i == 3 ? 220.0 : i == 4 ? -220.0 : 0.0)))
		{
			return false;
		}
	}
	// never out of the air in front of the eyes
	if (!bFirst && Way < 11000.0f && FVector2D::DotProduct(FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)), FVector2D(Look).GetSafeNormal()) > 0.45)
	{
		return false;
	}
	// most of them keep to the streets
	const uint8 K = BKGround::At(At.X, At.Y);
	if (K != BKGround::Road && K != BKGround::Pave && FMath::FRand() < 0.55f)
	{
		return false;
	}
	const uint8 Model = Out.Model;
	Out = FBKFar();
	Out.Model = Model;
	Out.At = At;
	Out.Yaw = Out.Aim = FMath::FRandRange(-180.0f, 180.0f);
	Out.Clock = FMath::FRand();
	Out.Size = FMath::FRandRange(0.94f, 1.04f);
	Out.bRun = false;
	Out.Speed = Walks[Model] * FMath::FRandRange(0.85f, 1.2f);
	Out.Think = FMath::FRandRange(0.0f, 4.0f);
	return true;
}

void ABKField::Crowd(float DT)
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Look = PC->PlayerCameraManager->GetCameraRotation().Vector();
	ABKDirector* Director = ABKDirector::Get(this);
	const ABKEvening* Evening = ABKEvening::Get(this);
	const bool bUnder = Eye.Z < -600.0 || (Evening && Evening->IsCalm());		// nobody is ill yet
	const bool bServer = HasAuthority() && GetNetMode() != NM_Client;
	const ABKHero* Me = PC->GetPawn() ? Cast<ABKHero>(PC->GetPawn()) : nullptr;
	const bool bPrey = Me && Me->IsUp() && !Me->IsFlying() && Eye.Z < 2500.0;
	for (UInstancedStaticMeshComponent* It : Dead)
	{
		if (It->IsVisible() == bUnder)
		{
			It->SetVisibility(!bUnder);
		}
	}
	if (bUnder)
	{
		return;
	}
	int32 Births = bStarted ? 3 : FieldCrowdSize * 4;
	int32 Turned = 0;
	TArray<TArray<FTransform>, TInlineAllocator<10>> Places;
	Places.SetNum(Dead.Num());
	const FTransform Nowhere(FRotator::ZeroRotator, FVector(Eye.X, Eye.Y, -90000), FVector(0.01));
	for (int32 i = 0; i < Far.Num(); ++i)
	{
		FBKFar& It = Far[i];
		const float ClockWas = It.Clock;
		const bool bRunWas = It.bRun;
		TArray<FTransform>& Row = Places[It.Model];
		const int32 Index = Row.Num();
		const double Away = FVector2D::Distance(It.At, FVector2D(Eye));
		const bool bSeen = FVector::DotProduct(FVector(It.At.X - Eye.X, It.At.Y - Eye.Y, 0).GetSafeNormal(), Look) > 0.55;
		if (It.Fall >= 0.0f)
		{
			It.Fall += DT;
			if (It.Fall > 98.0f || (It.Fall > 45.0f && !bSeen) || Away > 26000.0)
			{
				It.Fall = 99.0f;
				bool bBorn = false;
				while (!bBorn && Births > 0)
				{
					--Births;
					bBorn = Birth(It, Eye, Look, !bStarted);
				}
				if (!bBorn)
				{
					It.Fall = 99.0f;
					Row.Add(Nowhere);
					continue;
				}
			}
		}
		else if (Away > 24000.0)
		{
			It.Fall = 99.0f;
			Row.Add(Nowhere);
			continue;
		}
		if (It.Fall < 0.0f)
		{
			It.Think -= DT;
			if (It.Think <= 0.0f)
			{
				It.Think = FMath::FRandRange(1.5f, 5.0f);
				const bool bWas = It.bRun;
				if (bPrey && Away < (It.bRun ? 11000.0 : 7000.0) && FMath::FRand() < (It.bRun ? 0.95f : 0.42f))
				{
					It.bRun = true;
					It.Aim = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Eye.Y - It.At.Y, Eye.X - It.At.X))) + FMath::FRandRange(-14.0f, 14.0f);
				}
				else if (bPrey && FMath::FRand() < 0.35f)
				{
					// drifts to where the living are
					It.bRun = false;
					It.Aim = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Eye.Y - It.At.Y, Eye.X - It.At.X))) + FMath::FRandRange(-70.0f, 70.0f);
				}
				else
				{
					It.bRun = false;
					It.Aim = It.Yaw + FMath::FRandRange(-55.0f, 55.0f);
				}
				if (bWas != It.bRun)
				{
					It.Speed = (It.bRun ? Runs : Walks)[It.Model] * FMath::FRandRange(0.88f, 1.15f);
				}
			}
			if (Away < FieldNear && Eye.Z < 2500.0)
			{
				// close enough to be a real one
				if (bServer && Director && Turned < 1 && Director->Rise(FVector(It.At.X, It.At.Y, 0.0), It.Yaw, Seeds[It.Model], It.bRun))
				{
					++Turned;
					It.Fall = 99.0f;
					Row.Add(Nowhere);
					continue;
				}
				// there is no place for one more: waits farther away
				It.Aim = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(It.At.Y - Eye.Y, It.At.X - Eye.X))) + (i % 2 ? 60.0f : -60.0f);
				if (Away < FieldNear * 0.72f && !bSeen)
				{
					It.Fall = 99.0f;
					Row.Add(Nowhere);
					continue;
				}
			}
			const FVector2D Way(FMath::Cos(FMath::DegreesToRadians(It.Yaw)), FMath::Sin(FMath::DegreesToRadians(It.Yaw)));
			// houses, water and other people
			const FVector2D Ahead = It.At + Way * (It.bRun ? 330.0 : 210.0);
			if (!BKGround::Walk(Ahead.X, Ahead.Y))
			{
				const float Side = (i % 2) ? 48.0f : -48.0f;
				bool bFound = false;
				for (int32 Try = 1; Try <= 3 && !bFound; ++Try)
				{
					for (const float S : { Side, -Side })
					{
						const float A = FMath::DegreesToRadians(It.Yaw + S * Try);
						if (BKGround::Walk(It.At.X + FMath::Cos(A) * 330.0, It.At.Y + FMath::Sin(A) * 330.0))
						{
							It.Aim = It.Yaw + S * Try;
							bFound = true;
							break;
						}
					}
				}
				if (!bFound)
				{
					It.Aim = It.Yaw + 180.0f;
				}
				It.Think = FMath::Max(It.Think, 0.8f);
			}
			It.Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(It.Yaw, It.Aim), -150.0f * DT, 150.0f * DT);
			const FVector2D Next = It.At + Way * It.Speed * DT;
			if (BKGround::Walk(Next.X, Next.Y))
			{
				It.At = Next;
			}
			It.Clock += DT * It.Speed / FMath::Max(20.0f, (It.bRun ? Runs : Walks)[It.Model]);
		}
		// the shot throws him on the back or on the face
		const float Down = It.Fall < 0.0f ? 0.0f : FMath::Min(1.0f, It.Fall / 0.62f);
		FQuat Turn = FRotator(0.0f, It.Yaw, 0.0f).Quaternion();
		FVector At(It.At.X, It.At.Y, 0.0);
		if (Down > 0.0f)
		{
			const float Angle = Down * Down * (3.0f - 2.0f * Down) * 88.0f;
			const FVector Axis = FRotator(0.0f, It.FallYaw + 90.0f, 0.0f).Vector();
			Turn = FQuat(Axis, FMath::DegreesToRadians(Angle)) * Turn;
			At.Z += 13.0 * Down;
		}
		Row.Emplace(Turn, At, FVector(It.Size));
		const float Data[5] = { It.Clock, It.bRun ? 1.0f : 0.0f, static_cast<float>(i) * 0.137f, It.Fall < 0.0f ? 1.0f : 0.0f, bRunWas == It.bRun ? ClockWas : It.Clock };
		Dead[It.Model]->SetCustomData(Index, TArrayView<const float>(Data, 5), false);
	}
	for (int32 m = 0; m < Dead.Num(); ++m)
	{
		// the place a frame ago gives a clean picture in motion
		TArray<FTransform>& Was = Before[m];
		if (Was.Num() != Places[m].Num())
		{
			Was = Places[m];
		}
		for (int32 i = 0; i < Was.Num(); ++i)
		{
			if (FVector::DistSquared(Was[i].GetLocation(), Places[m][i].GetLocation()) > 40000.0)
			{
				Was[i] = Places[m][i];
			}
		}
		Dead[m]->BatchUpdateInstancesTransforms(0, Places[m], Was, true, false, false);
		Was = Places[m];
	}
}

float ABKField::Shot(const FVector& From, const FVector& To, bool& bHead, int32& Who) const
{
	float Best = -1.0f;
	Who = INDEX_NONE;
	for (int32 i = 0; i < Far.Num(); ++i)
	{
		const FBKFar& It = Far[i];
		if (It.Fall >= 0.0f)
		{
			continue;
		}
		const FVector Foot(It.At.X, It.At.Y, 8.0), Top(It.At.X, It.At.Y, 172.0 * It.Size);
		FVector P, Q;
		FMath::SegmentDistToSegmentSafe(From, To, Foot, Top, P, Q);
		const bool bSkull = Q.Z > 150.0 * It.Size;
		if (FVector::DistSquared(P, Q) < FMath::Square(bSkull ? 14.0 : 24.0))
		{
			const float Way = static_cast<float>(FVector::Dist(From, P));
			if (Best < 0.0f || Way < Best)
			{
				Best = Way;
				Who = i;
				bHead = bSkull;
			}
		}
	}
	return Best;
}

void ABKField::Kill(int32 Who, const FVector& Way)
{
	if (Far.IsValidIndex(Who) && Far[Who].Fall < 0.0f)
	{
		Far[Who].Fall = 0.0f;
		Far[Who].FallYaw = static_cast<float>(Way.Rotation().Yaw);
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			Director->FarKill();
		}
	}
}

void ABKField::Blast(const FVector& At, float Radius)
{
	for (int32 i = 0; i < Far.Num(); ++i)
	{
		const FVector Way(Far[i].At.X - At.X, Far[i].At.Y - At.Y, 0.0);
		if (Far[i].Fall < 0.0f && Way.SizeSquared() < FMath::Square(Radius) && FMath::Abs(At.Z) < Radius)
		{
			Kill(i, Way);
		}
	}
	Noise(At, 14000.0f);
}

void ABKField::Noise(const FVector& At, float Radius)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextCall)
	{
		return;
	}
	NextCall = Now + 0.6;
	for (FBKFar& It : Far)
	{
		if (It.Fall < 0.0f && FVector2D::DistSquared(It.At, FVector2D(At)) < FMath::Square(Radius) && FMath::FRand() < 0.3f)
		{
			It.Aim = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(At.Y - It.At.Y, At.X - It.At.X))) + FMath::FRandRange(-10.0f, 10.0f);
			if (!It.bRun)
			{
				It.bRun = true;
				It.Speed = Runs[It.Model] * FMath::FRandRange(0.88f, 1.15f);
			}
			It.Think = FMath::FRandRange(3.0f, 7.0f);
		}
	}
}
