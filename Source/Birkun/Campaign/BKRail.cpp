// Bir kun: the underground railway

#include "BKRail.h"

#include "BKCampaign.h"
#include "BKNet.h"
#include "BKRide.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

static TWeakObjectPtr<ABKRail> GBKRail;

ABKRail::ABKRail()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ABKRail* ABKRail::Get(const UObject* World)
{
	const UWorld* In = World ? World->GetWorld() : nullptr;
	if (GBKRail.IsValid() && GBKRail->GetWorld() == In)
	{
		return GBKRail.Get();
	}
	if (In)
	{
		for (TActorIterator<ABKRail> It(In); It; ++It)
		{
			GBKRail = *It;
			return *It;
		}
	}
	return nullptr;
}

FVector ABKRail::Track(int32 Line, float Along, int32 Way) const
{
	if (!Lines.IsValidIndex(Line) || Lines[Line].Path.Num() < 2)
	{
		return FVector::ZeroVector;
	}
	const FBKTrackLine& L = Lines[Line];
	const float Place = FMath::Clamp(Along / L.Step, 0.0f, L.Path.Num() - 1.001f);
	const int32 i = FMath::FloorToInt32(Place);
	const float Part = Place - i;
	auto Point = [&L, Way](int32 k) -> FVector
	{
		const int32 A = FMath::Max(0, k - 1), B = FMath::Min(L.Path.Num() - 1, k + 1);
		const FVector Go = (L.Path[B] - L.Path[A]).GetSafeNormal2D();
		return L.Path[k] - FVector(Go.Y, -Go.X, 0.0) * (Way * (L.Side.IsValidIndex(k) ? L.Side[k] : 646.0f));
	};
	return FMath::Lerp(Point(i), Point(i + 1), Part);
}

bool ABKRail::Lurk(const FVector& From, float MinDistance, float MaxDistance, FVector& Out) const
{
	if (From.Z > -820.0)
	{
		return false;
	}
	int32 Line = -1, Best = 0;
	double Least = FMath::Square(4000.0);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		for (int32 k = 0; k < Lines[i].Path.Num() && !Lines[i].bOpenAir; k += 2)
		{
			const double Far = FVector::DistSquared(Lines[i].Path[k], From);
			if (Far < Least)
			{
				Least = Far;
				Line = i;
				Best = k;
			}
		}
	}
	if (Line < 0)
	{
		return false;
	}
	const FBKTrackLine& L = Lines[Line];
	const float Away = FMath::FRandRange(MinDistance, MaxDistance) * (FMath::RandBool() ? 1.0f : -1.0f);
	const float Along = Best * L.Step + Away;
	if (Along < 0.0f || Along > (L.Path.Num() - 1) * L.Step)
	{
		return false;
	}
	bool bHall = false;
	for (const float Stop : L.At)
	{
		bHall |= FMath::Abs(Stop - Along) < 4600.0f;
	}
	if (bHall && FMath::FRand() < 0.75f)
	{
		// on the platform
		Out = L.Path[FMath::Clamp(FMath::RoundToInt32(Along / L.Step), 0, L.Path.Num() - 1)] + FVector(FMath::FRandRange(-160.0f, 160.0f), FMath::FRandRange(-160.0f, 160.0f), 2.0f);
	}
	else
	{
		Out = Track(Line, Along, FMath::RandBool() ? 1 : -1) - FVector(0, 0, 100);
	}
	return true;
}

FString ABKRail::Change(const FString& Station)
{
	static const TCHAR* const Pairs[3][2] = { { TEXT("Paxtakor"), TEXT("Alisher Navoiy") }, { TEXT("Amir Temur xiyoboni"), TEXT("Yunus Rajabiy") }, { TEXT("Oybek"), TEXT("Mingoʻrik") } };
	for (const auto& It : Pairs)
	{
		if (Station == It[0]) { return It[1]; }
		if (Station == It[1]) { return It[0]; }
	}
	return FString();
}

// ---------------------------------------------------------------- Lamps

static constexpr float BKLampCell = 2500.0f;

ABKLamps::ABKLamps()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABKLamps::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Spots.Num(); ++i)
	{
		const FVector& At = Spots[i].At;
		Cells.FindOrAdd(FIntVector(FMath::FloorToInt32(At.X / BKLampCell), FMath::FloorToInt32(At.Y / BKLampCell), 0)).Add(i);
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetActorTickEnabled(false);
	}
}

void ABKLamps::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return;
	}
	const FVector Eye = Camera->GetCameraLocation();
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now >= NextSort)
	{
		NextSort = Now + 0.14;
		TArray<TPair<float, int32>> Close;
		const int32 X = FMath::FloorToInt32(Eye.X / BKLampCell), Y = FMath::FloorToInt32(Eye.Y / BKLampCell), R = FMath::CeilToInt32(Reach / BKLampCell);
		for (int32 i = -R; i <= R; ++i)
		{
			for (int32 k = -R; k <= R; ++k)
			{
				if (const TArray<int32>* Cell = Cells.Find(FIntVector(X + i, Y + k, 0)))
				{
					for (const int32 n : *Cell)
					{
						FVector Way = Spots[n].At - Eye;
						Way.Z *= 2.2;	// other floors are less important
						const float Far = static_cast<float>(Way.Size());
						if (Far < Reach)
						{
							Close.Emplace(Far - Spots[n].Range * 0.5f - FMath::Min(1500.0f, Spots[n].Power * 14.0f), n);
						}
					}
				}
			}
		}
		Close.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		if (Close.Num() > Pool)
		{
			Close.SetNum(Pool);
		}
		while (Lights.Num() < FMath::Min(Pool, Close.Num() + 8) && Lights.Num() < Pool)
		{
			UPointLightComponent* New = NewObject<UPointLightComponent>(this);
			New->SetMobility(EComponentMobility::Movable);
			New->SetupAttachment(RootComponent);
			New->IntensityUnits = ELightUnits::Candelas;
			New->SetCastShadows(false);
			New->SetSourceRadius(18.0f);
			New->SetSoftSourceRadius(40.0f);
			New->SetVisibility(false);
			New->RegisterComponent();
			Lights.Add(New);
			Owner_.Add(-1);
			Bright.Add(0.0f);
		}
		TSet<int32> Wanted;
		for (const TPair<float, int32>& It : Close)
		{
			Wanted.Add(It.Value);
		}
		for (int32 i = 0; i < Lights.Num(); ++i)
		{
			if (Owner_[i] >= 0 && Wanted.Contains(Owner_[i]))
			{
				Wanted.Remove(Owner_[i]);
			}
			else if (Owner_[i] >= 0 && Bright[i] <= 0.02f)
			{
				Owner_[i] = -1;
				Lights[i]->SetVisibility(false);
			}
			else if (Owner_[i] >= 0)
			{
				Bright[i] = -FMath::Abs(Bright[i]);	// goes out
			}
		}
		for (const TPair<float, int32>& It : Close)
		{
			if (!Wanted.Contains(It.Value))
			{
				continue;
			}
			const int32 Free = Owner_.IndexOfByKey(-1);
			if (Free == INDEX_NONE)
			{
				break;
			}
			const FBKLampSpot& Spot = Spots[It.Value];
			Owner_[Free] = It.Value;
			Bright[Free] = Lights.Num() < 12 ? 1.0f : 0.02f;
			Lights[Free]->SetWorldLocation(Spot.At);
			Lights[Free]->SetLightColor(Spot.Color);
			Lights[Free]->SetAttenuationRadius(Spot.Range);
			Lights[Free]->SetIntensity(Spot.Power * Bright[Free]);
			Lights[Free]->SetVisibility(true);
		}
	}
	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		if (Owner_[i] < 0)
		{
			continue;
		}
		const float Was = Bright[i];
		if (Bright[i] < 0.0f)
		{
			Bright[i] = FMath::Min(0.0f, Bright[i] + DeltaSeconds * 3.0f);
			if (Bright[i] >= 0.0f)
			{
				Bright[i] = 0.0f;
			}
		}
		else if (Bright[i] < 1.0f)
		{
			Bright[i] = FMath::Min(1.0f, Bright[i] + DeltaSeconds * 3.0f);
		}
		if (Was != Bright[i])
		{
			Lights[i]->SetIntensity(Spots[Owner_[i]].Power * FMath::Abs(Bright[i]));
		}
	}
}

// ---------------------------------------------------------------- Train

static constexpr float BKGain = 115.0f;
// how far from the stop the train appears and how fast it comes
static float BKSoon(const FBKTrackLine& L) { return L.bOpenAir ? 40000.0f : 15000.0f; }
static float BKFast(const FBKTrackLine& L) { return L.bOpenAir ? 2900.0f : 1650.0f; }

ABKTrain::ABKTrain()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.0f);
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Base->SetMobility(EComponentMobility::Movable);
	RootComponent = Base;
	auto Make = [this](const FString& Name, USceneComponent* Up, bool bHard) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* New = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		New->SetMobility(EComponentMobility::Movable);
		New->SetupAttachment(Up);
		New->SetCollisionProfileName(bHard ? FName("BlockAllDynamic") : FName("NoCollision"));
		New->SetCanEverAffectNavigation(false);
		return New;
	};
	for (int32 i = 0; i < MaxCars; ++i)
	{
		Body.Add(Make(FString::Printf(TEXT("Car%d"), i), Base, true));
		Glass.Add(Make(FString::Printf(TEXT("Glass%d"), i), Body[i], true));
		for (int32 k = 0; k < 4; ++k)
		{
			Leaves.Add(Make(FString::Printf(TEXT("Leaf%d_%d"), i, k), Body[i], true));
		}
		for (int32 k = 0; k < 2; ++k)
		{
			UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d_%d"), i, k));
			Lamp->SetupAttachment(Body[i]);
			Lamp->SetRelativeLocation(FVector(k ? 450.0f : -450.0f, 0.0f, 215.0f));
			Lamp->IntensityUnits = ELightUnits::Candelas;
			Lamp->SetIntensity(9.0f);
			Lamp->SetAttenuationRadius(720.0f);
			Lamp->SetLightColor(FLinearColor(0.95f, 0.97f, 1.0f));
			Lamp->SetCastShadows(false);
			Lamps.Add(Lamp);
		}
	}
	Head = CreateDefaultSubobject<USpotLightComponent>(TEXT("Head"));
	Head->SetupAttachment(Body[0]);
	Head->SetRelativeLocationAndRotation(FVector(1010.0f, 0.0f, 25.0f), FRotator(-3.0f, 0.0f, 0.0f));
	Head->IntensityUnits = ELightUnits::Candelas;
	Head->SetIntensity(900.0f);
	Head->SetAttenuationRadius(7000.0f);
	Head->SetOuterConeAngle(32.0f);
	Head->SetInnerConeAngle(12.0f);
	Head->SetCastShadows(false);
	Noise = CreateDefaultSubobject<UAudioComponent>(TEXT("Noise"));
	Noise->SetupAttachment(Body[1]);
	Noise->bAutoActivate = false;
	Noise->bAllowSpatialization = true;
}

void ABKTrain::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKTrain, Trip);
}

double ABKTrain::Clock() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void ABKTrain::Come(int32 Line, int32 Way, int32 Stop)
{
	const ABKRail* Rail = ABKRail::Get(this);
	if (!Rail || !Rail->Lines.IsValidIndex(Line) || !Rail->Lines[Line].At.IsValidIndex(Stop))
	{
		return;
	}
	Trip.Line = static_cast<uint8>(Line);
	Trip.Way = static_cast<int8>(Way);
	Trip.Goal = static_cast<uint8>(Stop);
	const FBKTrackLine& L = Rail->Lines[Line];
	Trip.From = FMath::Clamp(L.At[Stop] - Way * BKSoon(L), 3000.0f, (L.Path.Num() - 1) * L.Step - 3000.0f);
	Trip.bComing = true;
	Trip.bLeaving = false;
	Trip.Began = Clock() + 0.5;
	OnRep_Trip();
	ForceNetUpdate();
}

void ABKTrain::OnRep_Trip()
{
	bChimed = bTold = bGathered = bHorn = false;
	Dress();
}

const FBKTrackLine* ABKTrain::Mine() const
{
	const ABKRail* Rail = ABKRail::Get(this);
	return Rail && Rail->Lines.IsValidIndex(Trip.Line) ? &Rail->Lines[Trip.Line] : nullptr;
}

float ABKTrain::Long(int32 Car) const
{
	const FBKTrackLine* L = Mine();
	return !L ? 1956.0f : Car == 0 || Car == Cars - 1 ? L->HeadLong : L->CarLong;
}

float ABKTrain::Place(int32 Car) const
{
	const FBKTrackLine* L = Mine();
	if (!L)
	{
		return 0.0f;
	}
	const float All = L->HeadLong * 2.0f + L->CarLong * (Cars - 2);
	return All * 0.5f - (Car == 0 ? L->HeadLong * 0.5f : Car == Cars - 1 ? All - L->HeadLong * 0.5f : L->HeadLong + L->CarLong * (Car - 0.5f));
}

/** The carriages of the train that goes on this line */
void ABKTrain::Dress()
{
	const FBKTrackLine* L = Mine();
	if (!L || Shown == L->Style)
	{
		return;
	}
	Shown = L->Style;
	Cars = FMath::Clamp(L->Count, 2, MaxCars);
	const bool bMetro = Shown == TEXT("TR");
	auto Mesh = [this, bMetro](const FString& Name) { return BKAsset::Mesh(FString::Printf(TEXT("/Game/Birkun/%s/SM_%s_%s"), bMetro ? TEXT("Metro") : TEXT("Places"), *Shown, *Name)); };
	static const TCHAR* const Leaf[4] = { TEXT("DoorRA"), TEXT("DoorRB"), TEXT("DoorLA"), TEXT("DoorLB") };
	for (int32 i = 0; i < MaxCars; ++i)
	{
		const bool bHas = i < Cars, bEnd = i == 0 || i == Cars - 1, bPeople = bHas && !(bEnd && L->bLoco);
		Body[i]->SetStaticMesh(bHas ? Mesh(bEnd ? TEXT("Head") : TEXT("Car")) : nullptr);
		Glass[i]->SetStaticMesh(!bPeople ? nullptr : bMetro ? Mesh(bEnd ? TEXT("HeadGlass") : TEXT("CarGlass")) : Mesh(bEnd ? TEXT("Head_G") : TEXT("Car_G")));
		for (int32 k = 0; k < 4; ++k)
		{
			Leaves[i * 4 + k]->SetStaticMesh(bPeople ? Mesh(Leaf[k]) : nullptr);
		}
		for (int32 k = 0; k < 2; ++k)
		{
			Lamps[i * 2 + k]->SetVisibility(bPeople);
			Lamps[i * 2 + k]->SetIntensity(L->bOpenAir ? 4.0f : 9.0f);
			Lamps[i * 2 + k]->SetRelativeLocation(FVector((k ? 0.23f : -0.23f) * Long(i), 0.0f, 212.0f));
		}
	}
	Head->SetRelativeLocation(FVector(L->HeadLong * 0.5f + 40.0f, 0.0f, 35.0f));
	Head->SetIntensity(L->bOpenAir ? 2600.0f : 900.0f);
	Head->SetAttenuationRadius(L->bOpenAir ? 11000.0f : 7000.0f);
	if (USoundBase* Sound = BKAsset::Sound(L->bOpenAir ? TEXT("TrainFast") : TEXT("TrainRun")))
	{
		Noise->Stop();
		Noise->AttenuationSettings = BKAsset::Attenuation(L->bOpenAir ? 14000.0f : 5200.0f);
		Noise->SetSound(Sound);
		Noise->Play();
		Noise->SetVolumeMultiplier(0.01f);
	}
}

/** Speeds up, goes evenly, slows down */
float ABKTrain::Passed(float Time, float& Speed, float& Total) const
{
	const ABKRail* Rail = ABKRail::Get(this);
	const FBKTrackLine& L = Rail->Lines[Trip.Line];
	const float Goal = L.At[Trip.Goal], Fast = BKFast(L);
	float Way = FMath::Abs(Goal - Trip.From);
	if (Trip.bLeaving)
	{
		Way = L.bOpenAir ? 33000.0f : 14000.0f;
	}
	if (Trip.bComing)
	{
		Total = 2.0f * Way / Fast;
		const float T = FMath::Clamp(Time, 0.0f, Total);
		Speed = Fast * (1.0f - T / Total);
		return Fast * T - 0.5f * Fast / Total * T * T;
	}
	const float Peak = FMath::Min(L.Top, FMath::Sqrt(Way * BKGain)), Rise = Peak / BKGain, Even = (Way - Peak * Rise) / Peak;
	Total = Rise * 2.0f + Even;
	const float T = FMath::Clamp(Time, 0.0f, Total);
	if (T < Rise)
	{
		Speed = BKGain * T;
		return 0.5f * BKGain * T * T;
	}
	if (T < Rise + Even)
	{
		Speed = Peak;
		return 0.5f * Peak * Rise + Peak * (T - Rise);
	}
	const float Left = Total - T;
	Speed = BKGain * Left;
	return Way - 0.5f * BKGain * Left * Left;
}

void ABKTrain::Put(float Along)
{
	const ABKRail* Rail = ABKRail::Get(this);
	// everybody inside goes with the floor, however fast it is
	struct FRider
	{
		ACharacter* Who;
		int32 Car;
		FVector In;
		float Yaw;
	};
	TArray<FRider, TInlineAllocator<24>> Riders;
	const FVector Middle0 = Body[Cars / 2]->GetComponentLocation();
	const float Reach = Place(0) + Long(0);
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It) || It->GetAttachParentActor() || FVector::DistSquared2D(It->GetActorLocation(), Middle0) > FMath::Square(Reach) || !It->GetCharacterMovement() || !(It->IsLocallyControlled() || (HasAuthority() && !It->IsPlayerControlled())))
		{
			continue;
		}
		for (int32 i = 0; i < Cars; ++i)
		{
			const FTransform& Car = Body[i]->GetComponentTransform();
			const FVector In = Car.InverseTransformPosition(It->GetActorLocation());
			if (FMath::Abs(In.X) < Long(i) * 0.5f + 12.0f && FMath::Abs(In.Y) < 150.0f && In.Z > 62.0f && In.Z < 300.0f)
			{
				Riders.Add({ *It, i, In, static_cast<float>(Car.Rotator().Yaw) });
				break;
			}
		}
	}
	for (int32 i = 0; i < Cars; ++i)
	{
		const float Middle = Along + Trip.Way * Place(i), Axle = Long(i) * 0.322f;
		const FVector A = Rail->Track(Trip.Line, Middle - Trip.Way * Axle, Trip.Way), B = Rail->Track(Trip.Line, Middle + Trip.Way * Axle, Trip.Way);
		FRotator Look = (B - A).Rotation();
		const bool bBack = i == Cars - 1;
		if (bBack)
		{
			Look = FRotator(-Look.Pitch, Look.Yaw + 180.0f, 0.0f);
		}
		if (i == 0)
		{
			SetActorLocationAndRotation((A + B) * 0.5 + FVector(0, 0, 2.0), Look, false, nullptr, ETeleportType::None);
			Body[0]->SetRelativeTransform(FTransform::Identity);
		}
		else
		{
			Body[i]->SetWorldLocationAndRotation((A + B) * 0.5 + FVector(0, 0, 2.0), Look, false, nullptr, ETeleportType::None);
		}
	}
	for (const FRider& It : Riders)
	{
		const FTransform& Car = Body[It.Car]->GetComponentTransform();
		const float Turn = FMath::FindDeltaAngleDegrees(It.Yaw, static_cast<float>(Car.Rotator().Yaw));
		It.Who->SetActorLocation(Car.TransformPosition(It.In), false, nullptr, ETeleportType::TeleportPhysics);
		if (APlayerController* PC = Cast<APlayerController>(It.Who->GetController()))
		{
			PC->SetControlRotation(PC->GetControlRotation() + FRotator(0.0f, Turn, 0.0f));
		}
		else
		{
			It.Who->AddActorWorldRotation(FRotator(0.0f, Turn, 0.0f));
		}
		It.Who->GetCharacterMovement()->SaveBaseLocation();
	}
}

void ABKTrain::Doors(float InOpen)
{
	const FBKTrackLine* L = Mine();
	const float Slide = L ? L->Slide : 60.0f;
	for (int32 i = 0; i < Leaves.Num(); ++i)
	{
		Leaves[i]->SetRelativeLocation(FVector((i % 2 ? Slide : -Slide) * InOpen, (i % 4 < 2 ? 1.0f : -1.0f) * 4.5f * FMath::Min(1.0f, InOpen * 6.0f), 0.0f));
	}
}

bool ABKTrain::HasInside(const FVector& At) const
{
	for (int32 i = 0; i < Cars; ++i)
	{
		const FVector In = Body[i]->GetComponentTransform().InverseTransformPosition(At);
		if (FMath::Abs(In.X) < Long(i) * 0.5f + 12.0f && FMath::Abs(In.Y) < 150.0f && In.Z > -20.0f && In.Z < 300.0f)
		{
			return true;
		}
	}
	return false;
}

/** The friends do not stay on the platform when the player goes away */
void ABKTrain::Gather()
{
	const ABKDirector* Director = ABKDirector::Get(this);
	const ABKHero* Lead = nullptr;
	for (const ABKHero* It : Director ? Director->GetHeroes() : TArray<ABKHero*>())
	{
		if (IsValid(It) && HasInside(It->GetActorLocation()))
		{
			Lead = It;
			break;
		}
	}
	if (!Lead)
	{
		return;
	}
	const bool bLoco = Mine() && Mine()->bLoco;
	int32 Best = bLoco ? 1 : 0;
	for (int32 c = Best; c < Cars - (bLoco ? 1 : 0); ++c)
	{
		if (FVector::DistSquared(Body[c]->GetComponentLocation(), Lead->GetActorLocation()) < FVector::DistSquared(Body[Best]->GetComponentLocation(), Lead->GetActorLocation()))
		{
			Best = c;
		}
	}
	const UStaticMeshComponent* Car = Body[Best];
	const float Far = Long(Best) * 0.5f - 190.0f;
	const float X = static_cast<float>(Car->GetComponentTransform().InverseTransformPosition(Lead->GetActorLocation()).X);
	int32 i = 0;
	for (ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It) && !It->IsRiding() && !HasInside(It->GetActorLocation()) && FVector::Dist(It->GetActorLocation(), Lead->GetActorLocation()) < 9000.0f)
		{
			const float Place = FMath::Clamp(X + (X > 0.0f ? -1.0f : 1.0f) * (110.0f + 90.0f * i), -Far, FMath::Min(Far, 640.0f));
			It->SetActorLocation(Car->GetComponentTransform().TransformPosition(FVector(Place, i % 2 ? 22.0f : -22.0f, 100.0f)), false, nullptr, ETeleportType::TeleportPhysics);
			++i;
		}
	}
}

double ABKTrain::Now() const
{
	return GetWorld()->GetTimeSeconds();
}

/** The carriage under these feet */
USceneComponent* ABKTrain::FloorOf(const UObject* World, const FVector& At)
{
	for (TActorIterator<ABKTrain> It(World->GetWorld()); It; ++It)
	{
		if (IsValid(*It) && It->HasInside(At))
		{
			for (int32 i = 0; i < It->Cars; ++i)
			{
				if (FMath::Abs(It->Body[i]->GetComponentTransform().InverseTransformPosition(At).X) < It->Long(i) * 0.5f + 12.0f)
				{
					return It->Body[i];
				}
			}
		}
	}
	return nullptr;
}

/** Whoever stands on the rails is thrown aside: never stays inside the train */
void ABKTrain::Shove(float Speed)
{
	const FVector Middle = Body[Cars / 2]->GetComponentLocation();
	const float HalfTrain = Place(0) + Long(0) * 0.5f;
	TArray<ACharacter*, TInlineAllocator<16>> Near;
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && FVector::DistSquared2D(It->GetActorLocation(), Middle) < FMath::Square(HalfTrain + 2200.0) && FMath::Abs(It->GetActorLocation().Z - Middle.Z) < 420.0 && !It->ActorHasTag(FName("Dead")))
		{
			Near.Add(*It);
		}
	}
	for (ACharacter* It : Near)
	{
		for (int32 i = 0; i < Cars; ++i)
		{
			const float CarLong = Long(i);
			const FTransform& Car = Body[i]->GetComponentTransform();
			const FVector In = Car.InverseTransformPosition(It->GetActorLocation());
			// those who stand on the floor of the carriage are passengers
			if (FMath::Abs(In.X) > CarLong * 0.5f + 70.0f || FMath::Abs(In.Y) > 172.0f || In.Z > 62.0f || In.Z < -260.0f)
			{
				continue;
			}
			const bool bMine = It->IsLocallyControlled();
			if (!HasAuthority() && !bMine)
			{
				break;
			}
			ABKHero* Hero = Cast<ABKHero>(It);
			if (!Hero && It->IsA<ABKInfected>())
			{
				const FVector Fly = GetActorForwardVector() * Speed * 0.5f + Car.GetUnitAxis(EAxis::Y) * (In.Y < 0.0 ? -500.0f : 500.0f);
				It->SetActorLocation(It->GetActorLocation() + Fly.GetSafeNormal() * 160.0f, false, nullptr, ETeleportType::TeleportPhysics);
				Cast<ABKInfected>(It)->Wound(2000.0f, Fly.GetSafeNormal(), false, this);
				break;
			}
			if (Hero && !bMine)
			{
				break;		// every player moves himself
			}
			// the nearest free place at the side: the platform first, then the edge of the tunnel
			FVector Best = FVector::ZeroVector;
			float Score = 1.0e9f;
			for (const float Side : { 250.0f, -250.0f, 320.0f, -320.0f, 400.0f, -400.0f })
			{
				for (const float Along : { 0.0f, 260.0f, -260.0f })
				{
					const FVector Top = Car.TransformPosition(FVector(FMath::Clamp(In.X, -CarLong * 0.5f, CarLong * 0.5f) + Along, Side, 170.0f));
					FHitResult Hit;
					FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSide), false, It);
					Params.AddIgnoredActor(this);
					if (!GetWorld()->LineTraceSingleByChannel(Hit, Top, Top - FVector(0, 0, 420), ECC_Pawn, Params) || Hit.bStartPenetrating)
					{
						continue;
					}
					const FVector Foot = Hit.ImpactPoint + FVector(0, 0, 99);
					if (GetWorld()->OverlapBlockingTestByChannel(Foot, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(33.0f, 93.0f), Params))
					{
						continue;
					}
					const float Now2 = static_cast<float>(FVector::Dist(Foot, It->GetActorLocation())) + ((Side > 0.0f) == (In.Y > 0.0) ? 0.0f : 120.0f);
					if (Now2 < Score)
					{
						Score = Now2;
						Best = Foot;
					}
				}
			}
			if (!Best.IsZero())
			{
				It->SetActorLocation(Best, false, nullptr, ETeleportType::TeleportPhysics);
				if (Hero)
				{
					Hero->ThrowOff(Best, Speed);
				}
			}
			break;
		}
	}
}

void ABKTrain::Say(const FString& Words)
{
	const APawn* Me = UGameplayStatics::GetPlayerPawn(this, 0);
	ABKDirector* Director = ABKDirector::Get(this);
	if (Me && Director && FVector::Dist(Me->GetActorLocation(), Body[Cars / 2]->GetComponentLocation()) < Place(0) + 3500.0f)
	{
		Director->Whisper(Words, 5.0f);
	}
}

void ABKTrain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ABKRail* Rail = ABKRail::Get(this);
	if (!Rail || !Rail->Lines.IsValidIndex(Trip.Line) || Trip.Began <= 0.0 || !Body[0]->GetStaticMesh())
	{
		return;
	}
	const FBKTrackLine& L = Rail->Lines[Trip.Line];
	float Speed = 0.0f, Total = 0.0f;
	const float Time = static_cast<float>(Clock() - Trip.Began);
	const float Along = Trip.From + Trip.Way * Passed(Time, Speed, Total);
	Put(Along);

	const float Here = Time - Total;	// how long it stands
	const float Want = !Trip.bLeaving && Here > 0.8f && Here < Stand - 2.0f ? 1.0f : 0.0f;
	const float Was = Open;
	Open = FMath::FInterpConstantTo(Open, Want, DeltaSeconds, 0.9f);
	if (Open != Was || Time < 1.0f)
	{
		Doors(Open);
	}
	const FString& Name = L.Stops[Trip.Goal];
	const bool bLast = Trip.Way > 0 ? Trip.Goal == L.Stops.Num() - 1 : Trip.Goal == 0;
	if (Here > 0.2f && !bTold && !Trip.bLeaving)
	{
		bTold = true;
		const FString To = ABKRail::Change(Name);
		Say(FString::Printf(TEXT("Станция «%s»%s%s"), *BKStory::Place(Name), To.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(". Переход на станцию «%s»"), *BKStory::Place(To)), bLast ? TEXT(". Конечная, выходите") : TEXT("")));
	}
	if (Here > Stand - 4.2f && !bChimed && !Trip.bLeaving)
	{
		bChimed = true;
		if (Heard > 0.3f)
		BKAsset::Play(this, TEXT("Chime"), Body[1]->GetComponentLocation() + FVector(0, 0, 150), 0.8f, 1.0f, 5000.0f);
		if (!bLast)
		{
			Say(FString::Printf(TEXT("Осторожно, двери закрываются. Следующая станция «%s»"), *BKStory::Place(L.Stops[Trip.Goal + Trip.Way])));
		}
	}
	// the horn: before the platform and before the way
	if (L.bOpenAir && !bHorn && (Trip.bComing ? Time > 6.0f : Here > Stand - 1.2f || (Trip.bLeaving && Time > 1.0f)))
	{
		bHorn = true;
		BKAsset::Play(this, TEXT("TrainHorn"), Body[0]->GetComponentLocation() + FVector(0, 0, 200), 1.0f, 1.0f, 26000.0f);
	}
	// the noise of the wheels
	if (Noise->IsPlaying())
	{
		// comes from the nearest carriage and does not go through the ground
		const APlayerCameraManager* Ear = UGameplayStatics::GetPlayerCameraManager(this, 0);
		const FVector Me = Ear ? Ear->GetCameraLocation() : FVector::ZeroVector;
		const UStaticMeshComponent* Close = Body[0];
		for (int32 i = 1; i < Cars; ++i)
		{
			if (FVector::DistSquared(Body[i]->GetComponentLocation(), Me) < FVector::DistSquared(Close->GetComponentLocation(), Me))
			{
				Close = Body[i];
			}
		}
		Noise->SetWorldLocation(Close->GetComponentLocation() + FVector(0, 0, 40));
		const bool bUnder = L.bOpenAir ? Me.Z > -300.0 : Me.Z < Close->GetComponentLocation().Z + 420.0;
		Heard = FMath::FInterpTo(Heard, bUnder ? 1.0f : 0.0f, DeltaSeconds, 2.5f);
		Noise->SetVolumeMultiplier(FMath::Clamp(Speed / (L.bOpenAir ? 2200.0f : 1100.0f), 0.015f, 1.0f) * FMath::Max(0.001f, Heard));
		Noise->SetPitchMultiplier(FMath::Lerp(0.55f, 1.12f, FMath::Clamp(Speed / L.Top, 0.0f, 1.0f)));
	}
	if (Speed > 60.0f)
	{
		Shove(Speed);
	}
	if (!HasAuthority())
	{
		return;
	}
	// nobody needs it any more: goes to the depot
	if (Now() > NextNeed)
	{
		NextNeed = Now() + 2.0;
		bool bNeed = false;
		const ABKDirector* Director = ABKDirector::Get(this);
		for (const ABKHero* It : Director ? Director->GetHeroes() : TArray<ABKHero*>())
		{
			bNeed |= IsValid(It) && It->GetActorLocation().Z < Body[0]->GetComponentLocation().Z + 900.0 && FVector::Dist2D(It->GetActorLocation(), Body[1]->GetComponentLocation()) < 70000.0;
		}
		Lonely = bNeed ? 0 : Lonely + 1;
		if (Lonely > 8)
		{
			Destroy();
			return;
		}
	}
	if (!bGathered && Here > Stand - 2.4f && !bLast && !Trip.bLeaving)
	{
		bGathered = true;
		Gather();
	}
	if (Trip.bLeaving && Here > 0.0f)
	{
		Destroy();
		return;
	}
	if (Here > Stand)
	{
		Trip.From = Along;
		Trip.bComing = false;
		Trip.Began = Clock();
		if (bLast)
		{
			Trip.bLeaving = true;
		}
		else
		{
			Trip.Goal = static_cast<uint8>(Trip.Goal + Trip.Way);
		}
		OnRep_Trip();
		ForceNetUpdate();
	}
}

// ---------------------------------------------------------------- The post with a button

ABKCall::ABKCall()
{
	PrimaryActorTick.bCanEverTick = false;
	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	RootComponent = Shape;
	Shape->SetCollisionProfileName(FName("BlockAll"));
}

static ABKTrain* BKTrainOf(const UObject* World, int32 Line, int32 Way)
{
	for (TActorIterator<ABKTrain> It(World->GetWorld()); It; ++It)
	{
		if (IsValid(*It) && It->GetTrip().Line == Line && It->GetTrip().Way == Way && !It->GetTrip().bLeaving)
		{
			return *It;
		}
	}
	return nullptr;
}

bool ABKCall::CanUse(const ABKHero* Hero) const
{
	const ABKRail* Rail = ABKRail::Get(this);
	return Rail && Rail->Lines.IsValidIndex(Line) && !(Way > 0 ? Stop == Rail->Lines[Line].Stops.Num() - 1 : Stop == 0);
}

FString ABKCall::GetPrompt(const ABKHero* Hero) const
{
	const ABKRail* Rail = ABKRail::Get(this);
	if (!CanUse(Hero))
	{
		return FString();
	}
	const FBKTrackLine& L = Rail->Lines[Line];
	const ABKTrain* Train = BKTrainOf(this, Line, Way);
	if (Train && Train->GetTrip().Goal == Stop)
	{
		return Train->IsOpen() ? TEXT("Поезд здесь, заходите в двери") : TEXT("Поезд уже идёт");
	}
	return FString::Printf(TEXT("[E] Вызвать поезд в сторону «%s»"), *BKStory::Place(Way > 0 ? L.Stops.Last() : L.Stops[0]));
}

void ABKCall::Use(ABKHero* Hero)
{
	if (!CanUse(Hero))
	{
		return;
	}
	ABKTrain* Train = BKTrainOf(this, Line, Way);
	if (Train && Train->GetTrip().Goal == Stop)
	{
		return;
	}
	if (Train)
	{
		// nobody inside: it can be sent here
		const ABKDirector* Director = ABKDirector::Get(this);
		for (const ABKHero* It : Director ? Director->GetHeroes() : TArray<ABKHero*>())
		{
			if (IsValid(It) && Train->HasInside(It->GetActorLocation()))
			{
				return;
			}
		}
	}
	else
	{
		Train = GetWorld()->SpawnActor<ABKTrain>();
	}
	if (Train)
	{
		Train->Come(Line, Way, Stop);
	}
}
