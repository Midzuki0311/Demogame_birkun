// Bir kun: the first chapter. An evening in the mall, one drop in a cup of coffee, and the way out with bare hands

#include "BKEvening.h"

#include "BKAnim.h"
#include "BKCampaign.h"
#include "BKLife.h"
#include "BKNet.h"
#include "BKPeople.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DecalActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"

static TWeakObjectPtr<ABKEvening> GBKEvening;

// ---------------------------------------------------------------- The box on the wall

ABKSwitch::ABKSwitch()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	Box = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABKSwitch::BeginPlay()
{
	Super::BeginPlay();
	Box->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Hands/SM_HND_Panel")));
}

FString ABKSwitch::GetPrompt(const ABKHero* Hero) const
{
	return BKStory::Word(TEXT("Пульт"), TEXT("[E] Открыть ворота"));
}

bool ABKSwitch::CanUse(const ABKHero* Hero) const
{
	const ABKEvening* Evening = ABKEvening::Get(this);
	return Evening && Evening->GetPart() == EBKPart::First;
}

void ABKSwitch::Use(ABKHero* Hero)
{
	if (ABKEvening* Evening = ABKEvening::Get(this))
	{
		Evening->Press();
	}
}

// ---------------------------------------------------------------- Places

ABKEvening::ABKEvening()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.0f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

ABKEvening* ABKEvening::Get(const UObject* World)
{
	const UWorld* Now = World ? World->GetWorld() : nullptr;
	return GBKEvening.IsValid() && GBKEvening->GetWorld() == Now ? GBKEvening.Get() : nullptr;
}

void ABKEvening::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKEvening, Part);
	DOREPLIFETIME(ABKEvening, Gate);
}

void ABKEvening::Read()
{
	if (bRead)
	{
		return;
	}
	bRead = true;
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Text/mall.txt"))))
	{
		UE_LOG(LogTemp, Warning, TEXT("BirKun: no places of the mall"));
		return;
	}
	static const TMap<FString, EBKItem> Names = {
		{ TEXT("Knife"), EBKItem::Knife }, { TEXT("Cleaver"), EBKItem::Cleaver }, { TEXT("Pan"), EBKItem::Pan }, { TEXT("Pin"), EBKItem::Pin }, { TEXT("Bat"), EBKItem::Bat }, { TEXT("Stick"), EBKItem::Stick },
		{ TEXT("Extinguisher"), EBKItem::Extinguisher }, { TEXT("Bottle"), EBKItem::Bottle }, { TEXT("Axe"), EBKItem::Axe }, { TEXT("Crowbar"), EBKItem::Crowbar }, { TEXT("Sledge"), EBKItem::Sledge }, { TEXT("Wrench"), EBKItem::Wrench }, { TEXT("Spade"), EBKItem::Spade } };
	for (const FString& Line : Lines)
	{
		TArray<FString> W;
		Line.ParseIntoArrayWS(W);
		if (W.Num() < 3 || W[0].StartsWith(TEXT("#")))
		{
			continue;
		}
		const auto F = [&W](int32 i) { return W.IsValidIndex(i) ? FCString::Atof(*W[i]) : 0.0f; };
		const FString& K = W[0];
		if (K == TEXT("walk")) { Walks[FMath::Clamp(static_cast<int32>(F(1)), 0, 3)].Add(FVector(F(2), F(3), F(1) * 600.0f)); }
		else if (K == TEXT("seat")) { Seats.Add({ FVector(F(1), F(2), F(3)), F(4) }); }
		else if (K == TEXT("item") && Names.Contains(W[1])) { Things.Add({ Names[W[1]], FVector(F(2), F(3), F(4)), F(5) }); }
		else if (K == TEXT("gate")) { Gates.Add({ FVector(F(1), F(2), F(3)), F(4), F(5) }); }
		else if (K == TEXT("jam")) { Jams.Add({ FVector(F(1), F(2), F(3)), F(4) }); }
		else if (K == TEXT("table")) { Table = FVector(F(1), F(2), F(3)); }
		else if (K == TEXT("order")) { Order = FVector(F(1), F(2), F(3)); }
		else if (K == TEXT("set")) { Cafe = FVector(F(1), F(2), 0.0f); }
		else if (K == TEXT("down")) { DownTop = FVector(F(1), F(2), 1200.0f); DownEnd = FVector(F(3), F(4), 600.0f); }
		else if (K == TEXT("blocked")) { Blocked = FVector(F(1), F(2), 600.0f); }
		else if (K == TEXT("open")) { OpenTop = FVector(F(1), F(2), 600.0f); OpenEnd = FVector(F(3), F(4), 0.0f); }
		else if (K == TEXT("guard")) { GuardAt = { FVector(F(1), F(2), F(3)), F(4) }; }
		else if (K == TEXT("panel")) { PanelAt = { FVector(F(1), F(2), F(3)), F(4) }; }
		else if (K == TEXT("exit")) { Exit = FVector(F(1), F(2), 0.0f); }
		else if (K == TEXT("box")) { Bounds = FBox2D(FVector2D(F(1), F(2)), FVector2D(F(3), F(4))); }
		else if (K == TEXT("wall")) { Walls.Add(FVector2D(F(1), F(2))); }
	}
}

bool ABKEvening::IsInside(const FVector& At) const
{
	if (At.Z < -60.0 || At.Z > 2700.0 || !Bounds.IsInside(FVector2D(At)) || Walls.Num() < 3)
	{
		return false;
	}
	bool bIn = false;
	for (int32 i = 0, j = Walls.Num() - 1; i < Walls.Num(); j = i++)
	{
		const FVector2D& A = Walls[i];
		const FVector2D& B = Walls[j];
		if ((A.Y > At.Y) != (B.Y > At.Y) && At.X < (B.X - A.X) * (At.Y - A.Y) / (B.Y - A.Y) + A.X)
		{
			bIn = !bIn;
		}
	}
	return bIn;
}

bool ABKEvening::Stroll(const FVector& From, float Least, float Most, FVector& Out, const FVector& Way) const
{
	const int32 K = FMath::Clamp(FMath::RoundToInt32((From.Z - 95.0) / 600.0), 0, 3);
	if (FMath::Abs(From.Z - 95.0 - K * 600.0) > 130.0 || Walks[K].IsEmpty())
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKStroll), false);
	for (int32 i = 0; i < 26; ++i)
	{
		const FVector& Try = Walks[K][FMath::RandRange(0, Walks[K].Num() - 1)];
		const FVector Go = Try - From;
		const double Far = Go.Size2D();
		if (Far < Least || Far > Most || (!Way.IsZero() && i < 18 && FVector::DotProduct(Go.GetSafeNormal2D(), Way) < 0.25))
		{
			continue;
		}
		// a straight and open way: nobody walks through the rail of the gallery
		const FVector A(From.X, From.Y, K * 600.0 + 55.0), B(Try.X, Try.Y, K * 600.0 + 55.0);
		if (!GetWorld()->SweepTestByObjectType(A, B, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(22.0f), Params))
		{
			Out = Try + FVector(0, 0, 96);
			return true;
		}
	}
	return false;
}

int32 ABKEvening::Floor() const
{
	const ABKDirector* Director = ABKDirector::Get(this);
	double Low = 1.0e9;
	for (const ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && !It->IsDead() && !It->IsFlying())
		{
			Low = FMath::Min(Low, It->GetActorLocation().Z - 95.0);
		}
	}
	return Low > 1.0e8 ? 2 : FMath::Clamp(FMath::RoundToInt32(Low / 600.0), 0, 3);
}

bool ABKEvening::Reached(const FVector& Place, float Near, bool bFloor) const
{
	for (const ABKHero* It : ABKDirector::Get(this)->GetHeroes())
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying() && FVector::Dist2D(It->GetActorLocation(), Place) < Near && (!bFloor || FMath::Abs(It->GetActorLocation().Z - 95.0 - Place.Z) < 230.0))
		{
			return true;
		}
	}
	return false;
}

FVector ABKEvening::Home() const
{
	return (GetPart() >= EBKPart::First ? OpenEnd + (OpenEnd - OpenTop).GetSafeNormal2D() * 260.0 : GetPart() >= EBKPart::Second ? DownEnd + (DownEnd - DownTop).GetSafeNormal2D() * 260.0 : Table + FVector(0, 170, 0));
}

UStaticMeshComponent* ABKEvening::Thing(const TCHAR* Path, const FTransform& At, bool bHard)
{
	UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(this);
	New->SetMobility(EComponentMobility::Movable);
	New->SetStaticMesh(BKAsset::Mesh(Path));
	New->SetWorldTransform(At);
	New->RegisterComponent();
	New->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
	if (bHard)
	{
		New->SetCollisionProfileName(FName("BlockAllDynamic"));
	}
	else
	{
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	New->SetCanEverAffectNavigation(false);
	return New;
}

// ---------------------------------------------------------------- What stands in the mall that evening

void ABKEvening::BeginPlay()
{
	Super::BeginPlay();
	GBKEvening = this;
	Read();
	Build();
	OnRep_Part();
}

void ABKEvening::EndPlay(const EEndPlayReason::Type Why)
{
	EndScene();
	Super::EndPlay(Why);
}

void ABKEvening::Build()
{
	if (Shutters.Num())
	{
		return;
	}
	const auto Wall = [this](const FVector& At, float Yaw, const FVector& Half)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetMobility(EComponentMobility::Movable);
		Box->SetBoxExtent(Half);
		Box->SetWorldLocationAndRotation(At, FRotator(0.0f, Yaw, 0.0f));
		Box->SetCollisionProfileName(FName("BlockAllDynamic"));
		Box->SetCanEverAffectNavigation(false);
		Box->RegisterComponent();
		Box->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
		return Box;
	};
	// steel curtains on all four doors
	for (const FSpot& It : Gates)
	{
		UStaticMeshComponent* New = Thing(TEXT("/Game/Birkun/Hands/SM_HND_Shutter"), FTransform(FRotator(0.0f, It.Yaw, 0.0f), It.At + FVector(0, 0, 500), FVector(It.Wide / 100.0f, 1.0f, 1.0f)), false);
		Shutters.Add(New);
		UBoxComponent* Box = Wall(It.At + FVector(0, 0, 250), It.Yaw, FVector(It.Wide * 0.5f, 9.0f, 250.0f));
		Box->ComponentTags.Add(FName("Gate"));
		Box->AttachToComponent(New, FAttachmentTransformRules::KeepWorldTransform);
	}
	// the near ways down are blocked with everything people had at hand
	static const TCHAR* const Junk[] = { TEXT("/Game/Birkun/City2/Fur/SM_FU_Bench"), TEXT("/Game/Birkun/City2/Fur/SM_FU_Rack"), TEXT("/Game/Birkun/City2/Fur/SM_FU_Table"), TEXT("/Game/Birkun/City2/Fur/SM_FU_Gondola") };
	for (int32 k = 0; k < Jams.Num(); ++k)
	{
		const FSpot& It = Jams[k];
		FRandomStream Dice(77 + k);
		const FRotator Turn(0.0f, It.Yaw, 0.0f);
		for (int32 i = 0; i < 11; ++i)
		{
			const FVector Side = Turn.RotateVector(FVector(Dice.FRandRange(-30.0f, 120.0f), -165.0f + 33.0f * i, 0.0f));
			const FRotator Lean(Dice.FRandRange(-38.0f, 38.0f), It.Yaw + Dice.FRandRange(0.0f, 180.0f), Dice.FRandRange(-62.0f, 62.0f));
			UStaticMesh* Mesh = nullptr;
			for (int32 j = 0; j < 4 && !Mesh; ++j)
			{
				Mesh = BKAsset::Mesh(Junk[(i + j) % 4]);
			}
			UStaticMeshComponent* New = Thing(Junk[i % 4], FTransform(Lean, It.At + Side + FVector(0, 0, 25.0f + Dice.FRandRange(0.0f, 70.0f))), false);
			if (!New->GetStaticMesh())
			{
				New->SetStaticMesh(Mesh);
			}
		}
		JamWalls.Add(Wall(It.At + Turn.RotateVector(FVector(45, 0, 110)), It.Yaw, FVector(85.0f, 190.0f, 130.0f)));
	}
	// the first sheet of the doctor lies on the way to the guard
	const FVector Half = (OpenEnd + GuardAt.At) * 0.5;
	FVector Best = FVector::ZeroVector;
	for (const FVector& It : Walks[0])
	{
		if (Best.IsZero() || FVector::Dist2D(It, Half) < FVector::Dist2D(Best, Half))
		{
			Best = It;
		}
	}
	for (TActorIterator<ABKNote> It(GetWorld()); It; ++It)
	{
		if (It->Page == 0 && !Best.IsZero())
		{
			It->Sheet->SetMobility(EComponentMobility::Movable);
			It->SetActorLocation(Best + FVector(0, 0, 1.2));
		}
	}
	// the table of the friends and the small cafe under the food court
	for (int32 i = 0; i < 4; ++i)
	{
		USceneComponent* New = NewObject<USceneComponent>(this);
		New->SetMobility(EComponentMobility::Movable);
		New->RegisterComponent();
		const float Yaw = 45.0f + 90.0f * i;
		New->SetWorldLocationAndRotation(Table + FRotator(0.0f, Yaw, 0.0f).Vector() * 74.0f + FVector(0, 0, 9), FRotator(0.0f, Yaw + 180.0f, 0.0f));
		New->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
		Chairs.Add(New);
	}
	Thing(TEXT("/Game/Birkun/Hands/SM_HND_Saucer"), FTransform(Cafe + FVector(-24, 6, 77.2f)), false);
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Way = FRotator(0.0f, 20.0f + 90.0f * i, 0.0f).Vector();
		Thing(TEXT("/Game/Birkun/Hands/SM_HND_Saucer"), FTransform(Table + Way * 27.0f + FVector(0, 0, 77.2f)), false);
		Thing(TEXT("/Game/Birkun/Hands/SM_HND_Cup"), FTransform(FRotator(0.0f, 70.0f * i, 0.0f), Table + Way * 27.0f + FVector(0, 0, 77.2f)), false);
	}
	Cup = Thing(TEXT("/Game/Birkun/Hands/SM_HND_Cup"), FTransform(FRotator(0.0f, 40.0f, 0.0f), Cafe + FVector(0, 0, 80)), false);
	const TCHAR* const Kit[2] = { TEXT("/Game/Birkun/Props/Mesh/SM_PH_CafeTable"), TEXT("/Game/Birkun/Props/Mesh/SM_PH_CafeChair") };
	Thing(Kit[0], FTransform(FRotator::ZeroRotator, Cafe), true);
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector Way = FRotator(0.0f, 180.0f * i, 0.0f).Vector();
		Thing(Kit[1], FTransform(FRotator(0.0f, 180.0f * i + 90.0f, 0.0f), Cafe + Way * 72.0f), false);
	}
}

void ABKEvening::OnRep_Part()
{
	Mood();
}

/** What every machine shows by itself: bodies and blood come later, the music stops, the guns are not here yet */
void ABKEvening::Mood()
{
	if (!bRead)
	{
		return;
	}
	const bool bCalm = IsCalm();
	if (bCalm && Hidden.IsEmpty())
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			const bool bBad = It->IsA<ABKCorpse>() || It->IsA<ADecalActor>() || It->IsA<ABKFire>();
			if (bBad && IsInside(It->GetActorLocation()))
			{
				It->SetActorHiddenInGame(true);
				Hidden.Add(*It);
			}
		}
	}
	else if (!bCalm && Hidden.Num())
	{
		for (AActor* It : Hidden)
		{
			if (IsValid(It))
			{
				It->SetActorHiddenInGame(false);
			}
		}
		Hidden.Reset();
	}
	if (bCalm && !Air)
	{
		if (USoundBase* Sound = BKAsset::Sound(TEXT("MallAir")))
		{
			Air = UGameplayStatics::SpawnSound2D(this, Sound, 0.55f, 1.0f, 0.0f, nullptr, false, false);
		}
	}
	else if (!bCalm && Air)
	{
		Air->FadeOut(1.6f, 0.0f);
		Air = nullptr;
	}
	const bool bHowl = GetPart() == EBKPart::Alarm || GetPart() == EBKPart::Door;
	if (bHowl && !Siren)
	{
		if (USoundBase* Sound = BKAsset::Sound(TEXT("Siren")))
		{
			Siren = UGameplayStatics::SpawnSoundAtLocation(this, Sound, PanelAt.At + FVector(0, 0, 420), FRotator::ZeroRotator, 0.75f, 1.0f, 0.0f, BKAsset::Attenuation(16000.0f), nullptr, false);
		}
	}
	else if (!bHowl && Siren)
	{
		Siren->FadeOut(3.0f, 0.0f);
		Siren = nullptr;
	}
}

// ---------------------------------------------------------------- The host tells the story

void ABKEvening::Start(int32 Saved)
{
	Read();
	Lay();
	PartAt = GetWorld()->GetTimeSeconds();
	const EBKPart From = Saved >= 7 ? EBKPart::First : Saved >= 6 ? EBKPart::Second : Saved >= 5 ? EBKPart::Third : EBKPart::Dinner;
	if (ABKSwitch* New = GetWorld()->SpawnActor<ABKSwitch>(PanelAt.At + FVector(0, 0, 145), FRotator(0.0f, PanelAt.Yaw, 0.0f)))
	{
		New->SetOwner(this);
	}
	if (From == EBKPart::Dinner)
	{
		People();
	}
	Part = static_cast<uint8>(From);
	Gather(Home(), From == EBKPart::Dinner ? -90.0f : 0.0f);
	Part = 0;
	Set(From);
}

/** All guns of the mall are gone: only what shops and kitchens have */
void ABKEvening::Lay()
{
	TArray<ABKPickup*> Old;
	for (TActorIterator<ABKPickup> It(GetWorld()); It; ++It)
	{
		if (IsInside(It->GetActorLocation()) && It->Item != EBKItem::Naswai && It->Item != EBKItem::Medkit)
		{
			Old.Add(*It);
		}
	}
	for (ABKPickup* It : Old)
	{
		It->Destroy();
	}
	int32 Laid = 0;
	for (const FThing& It : Things)
	{
		const bool bFloor = It.Item == EBKItem::Extinguisher || It.Item == EBKItem::Axe || It.Item == EBKItem::Crowbar || It.Item == EBKItem::Sledge || It.Item == EBKItem::Spade;
		Laid += ABKPickup::Lay(GetWorld(), It.Item, It.At + FVector(0, 0, bFloor ? 60 : 168), It.Yaw, bFloor ? 120.0f : 175.0f) != nullptr;
	}
	UE_LOG(LogTemp, Display, TEXT("BirKun: the mall, %d guns away, %d things of %d laid"), Old.Num(), Laid, Things.Num());
}

void ABKEvening::People()
{
	ABKDirector* Director = ABKDirector::Get(this);
	const auto Make = [this, Director](const FVector& Foot, float Yaw, uint8 InMood)
	{
		const FTransform Spot(FRotator(0.0f, Yaw, 0.0f), Foot + FVector(0, 0, InMood == 2 ? 101 : 96));
		ABKCivil* New = GetWorld()->SpawnActorDeferred<ABKCivil>(ABKCivil::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (New)
		{
			New->Setup();
			New->FinishSpawning(Spot);
			if (!New->GetController())
			{
				New->SpawnDefaultController();
			}
			New->Settle(InMood);
			Director->Enlist(New);
			Crowd.Add(New);
		}
	};
	// those who eat near the friends
	TArray<FSpot> Near = Seats;
	Near.Sort([this](const FSpot& A, const FSpot& B) { return FVector::DistSquared(A.At, Table) < FVector::DistSquared(B.At, Table); });
	for (int32 i = 0; i < FMath::Min(Near.Num(), 42); i += 3)
	{
		Make(Near[i].At, Near[i].Yaw, 2);
	}
	// those who walk: on the floor of the food court and below, where they are seen over the rail
	for (int32 k = 0; k < 3; ++k)
	{
		int32 Left = k == 2 ? 9 : k == 1 ? 3 : 5;
		for (int32 i = 0; i < 400 && Left > 0; ++i)
		{
			const FVector& At = Walks[k][FMath::RandRange(0, Walks[k].Num() - 1)];
			if (FVector::Dist2D(At, Table) < 3600.0 && FVector::Dist2D(At, Table) > 260.0 && FVector::Dist2D(At, Cafe) > 300.0)
			{
				Make(At, FMath::FRandRange(0.0f, 360.0f), 1);
				--Left;
			}
		}
	}
}

/** Everybody comes to this place */
void ABKEvening::Gather(const FVector& Around, float Yaw)
{
	ABKDirector* Director = ABKDirector::Get(this);
	int32 i = 0;
	for (ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && !It->IsFlying())
		{
			It->Place(Around + FVector(85.0f * (i % 3) - 85.0f * FMath::Min(1, static_cast<int32>(Director->GetHeroes().Num()) - 1), 85.0f * (i / 3), 100.0f), Yaw);
			++i;
		}
	}
	for (ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It) && !It->IsRiding())
		{
			It->SetActorLocation(Around + FVector(85.0f * (i % 3) - 85.0f, 85.0f * (i / 3), 100.0f), false, nullptr, ETeleportType::TeleportPhysics);
			++i;
		}
	}
}

void ABKEvening::Set(EBKPart New)
{
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Director || Part == static_cast<uint8>(New))
	{
		return;
	}
	const EBKPart Was = GetPart();
	Part = static_cast<uint8>(New);
	PartAt = GetWorld()->GetTimeSeconds();
	Said = 0;
	OnRep_Part();
	ForceNetUpdate();
	const auto Goal = [Director](const TCHAR* Key, const TCHAR* Otherwise, const FVector& At)
	{
		Director->Objective = BKStory::Word(Key, Otherwise);
		Director->ObjectiveLocation = At;
	};
	UE_LOG(LogTemp, Display, TEXT("BirKun: evening, part %d"), Part);
	switch (New)
	{
	case EBKPart::Dinner:
		Goal(TEXT("Молл заказ"), TEXT("Заберите заказ у стойки"), Order);
		Director->Announce(BKStory::Word(TEXT("Глава 0"), TEXT("Глава 1. Стакан кофе")), 6.0f);
		Director->Speak(TEXT("Молл вечер"));
		break;
	case EBKPart::Drop:
		Director->Objective.Reset();
		Director->ObjectiveLocation = FVector::ZeroVector;
		MulticastScene();
		break;
	case EBKPart::Back:
		Goal(TEXT("Молл стол"), TEXT("Вернитесь к друзьям"), Table);
		Director->Speak(TEXT("Молл заказ взят"));
		break;
	case EBKPart::Scream:
	{
		Goal(TEXT("Молл нож"), TEXT("Найдите, чем отбиваться"), Order);
		// the nearest knife
		double Least = 1.0e12;
		for (TActorIterator<ABKPickup> It(GetWorld()); It; ++It)
		{
			if (FBKBlade::Is(It->Item) && It->Item != EBKItem::Bottle && FMath::Abs(It->GetActorLocation().Z - Table.Z) < 260.0 && FVector::Dist2D(It->GetActorLocation(), Table) < Least)
			{
				Least = FVector::Dist2D(It->GetActorLocation(), Table);
				Director->ObjectiveLocation = It->GetActorLocation() - FVector(0, 0, 200);
			}
		}
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It) && It->IsRiding())
			{
				const float Yaw = It->GetActorRotation().Yaw;
				It->GetOff(It->GetActorLocation() - It->GetActorForwardVector() * 70.0f - FVector(0, 0, 40), Yaw);
			}
		}
		// the first ones fall a little way off and get up soon
		Crowd.RemoveAll([](const ABKCivil* It) { return !IsValid(It) || It->IsDead(); });
		int32 Ill = 4;
		for (ABKCivil* It : Crowd)
		{
			const double Far = FVector::Dist(It->GetActorLocation(), Table);
			if (Ill > 0 && Far > 1050.0 && Far < 3200.0 && FMath::Abs(It->GetActorLocation().Z - 95.0 - Table.Z) < 200.0)
			{
				--Ill;
				It->Doom(FMath::FRandRange(2.5f, 9.0f));
			}
			else
			{
				It->Settle(0);
			}
		}
		Director->MulticastSound(TEXT("ScreamF"), Cafe + FVector(0, 0, 150), 1.0f, 1.0f, 9000.0f);
		Director->MulticastSound(TEXT("ScreamM"), Cafe + FVector(300, 0, 150), 1.0f, 1.0f, 9000.0f);
		Director->MulticastSound(TEXT("Crash"), Cafe + FVector(0, 200, 100), 1.0f, 1.0f, 9000.0f);
		Director->Speak(TEXT("Молл крик"));
		NextCome = PartAt + 7.0;
		break;
	}
	case EBKPart::Third:
	{
		Goal(TEXT("Молл вниз"), TEXT("Спуститесь на второй этаж"), DownTop);
		static const EBKItem Kit[4] = { EBKItem::Pan, EBKItem::Cleaver, EBKItem::Pin, EBKItem::Knife };
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->Arm(static_cast<uint8>(FBKBlade::Of(Kit[static_cast<int32>(It->GetWho()) % 4])));
			}
		}
		Director->Speak(TEXT("Молл вниз"));
		Director->Save->Mall = 5;
		Director->Save->Write();
		break;
	}
	case EBKPart::Second:
	{
		Goal(TEXT("Молл этаж 1"), TEXT("Спуститесь на первый этаж"), Blocked);
		bSeenJam = false;
		static const EBKItem Kit[4] = { EBKItem::Bat, EBKItem::Cleaver, EBKItem::Stick, EBKItem::Axe };
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->Arm(static_cast<uint8>(FBKBlade::Of(Kit[static_cast<int32>(It->GetWho()) % 4])));
			}
		}
		Director->Speak(TEXT("Молл второй"));
		Director->Save->Mall = 6;
		Director->Save->Write();
		break;
	}
	case EBKPart::First:
	{
		Goal(TEXT("Молл охрана"), TEXT("Найдите охранника у западного выхода"), GuardAt.At);
		if (!IsValid(Guard))
		{
			const FTransform Spot(FRotator(0.0f, GuardAt.Yaw, 0.0f), GuardAt.At + FVector(0, 0, 70));
			Guard = GetWorld()->SpawnActorDeferred<ABKCivil>(ABKCivil::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Guard)
			{
				Guard->Setup(4242);
				Guard->FinishSpawning(Spot);
				Guard->Settle(4);
				ABKFx::Pool(GetWorld(), GuardAt.At + FVector(0, 0, 20), 70.0f, 600.0f);
			}
		}
		Director->Speak(TEXT("Молл первый"));
		Director->Save->Mall = 7;
		Director->Save->Write();
		break;
	}
	case EBKPart::Alarm:
		Director->Objective = BKStory::Word(TEXT("Молл ворота"), TEXT("Ворота поднимаются"));
		Director->ObjectiveLocation = FVector::ZeroVector;
		Director->Speak(TEXT("Молл ворота"));
		Director->Announce(BKStory::Word(TEXT("Молл сирена"), TEXT("Сирена! Они слышат её по всему зданию!")), 4.0f);
		NextWave = PartAt + 1.5;
		WaveLeft = 0;
		break;
	case EBKPart::Door:
		Director->Countdown = -1;
		Goal(TEXT("Молл выход"), TEXT("На улицу!"), Exit);
		Director->Speak(TEXT("Молл выход"));
		break;
	case EBKPart::Over:
		Director->Countdown = -1;
		Gate = 1.0f;
		if (IsValid(Guard))
		{
			Guard->Doom(1.0e6f);
		}
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->Arm(254);
			}
		}
		Director->Save->Mall = 99;
		Director->Save->Place = 1;
		Director->Save->Write();
		if (Was != EBKPart::None)
		{
			Director->StartStreet(Exit);
		}
		break;
	default:
		break;
	}
}

int32 ABKEvening::GetSub() const
{
	const ABKDirector* Director = ABKDirector::Get(this);
	const bool bPanel = Director && !PanelAt.At.IsZero() && FVector::Dist(Director->ObjectiveLocation, PanelAt.At) < 60.0;
	return Part >= 8 ? FMath::Min(10, Part + 1) : Part == 7 && bPanel ? 8 : FMath::Clamp<int32>(Part, 1, 10);
}

void ABKEvening::Press()
{
	if (GetPart() == EBKPart::First)
	{
		ABKDirector::Get(this)->MulticastSound(TEXT("Dry"), PanelAt.At + FVector(0, 0, 145), 1.0f, 0.7f, 2500.0f);
		Set(EBKPart::Alarm);
	}
}

/** One of them walks out of a place nobody looks at */
ABKInfected* ABKEvening::Come(int32 K, float Least, float Far, bool bHunting)
{
	ABKDirector* Director = ABKDirector::Get(this);
	K = FMath::Clamp(K, 0, 3);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKCome), false);
	for (int32 i = 0; i < 40; ++i)
	{
		const FVector Try = Walks[K][FMath::RandRange(0, Walks[K].Num() - 1)];
		bool bGood = false, bSeen = false;
		for (const ABKHero* It : Director->GetHeroes())
		{
			if (!IsValid(It) || It->IsDead() || It->IsFlying())
			{
				continue;
			}
			const double Away = FVector::Dist(It->GetActorLocation(), Try + FVector(0, 0, 95));
			if (Away < Least)
			{
				bSeen = true;
				break;
			}
			bGood |= Away < Far;
			const FVector Eye1 = It->GetActorLocation() + FVector(0, 0, 60), Head = Try + FVector(0, 0, 150);
			if (FVector::DotProduct((Head - Eye1).GetSafeNormal(), It->GetBaseAimRotation().Vector()) > 0.25 && !GetWorld()->LineTraceTestByChannel(Eye1, Head, ECC_Visibility, Params) && !(i > 30 && Away > 3200.0))
			{
				bSeen = true;
				break;
			}
		}
		if (bGood && !bSeen)
		{
			ABKInfected* New = Director->Put(FMath::FRand() < 0.06f ? EBKInfectedType::Runner : EBKInfectedType::Common, bHunting, Try);
			for (UBoxComponent* It : JamWalls)
			{
				if (New && It)
				{
					New->GetCapsuleComponent()->IgnoreComponentWhenMoving(It, true);
				}
			}
			return New;
		}
	}
	return nullptr;
}

/** Keeps so many of them on the floor of the team, and forgets those who stayed above */
void ABKEvening::Hunt(double Now, int32 Most, float Angry, float Least, float Far)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const int32 K = Floor();
	const TArray<ABKInfected*> Copy = Director->GetInfected();
	int32 Here = 0;
	for (ABKInfected* It : Copy)
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		double Near = 1.0e9;
		for (const ABKHero* Player : Director->GetHeroes())
		{
			Near = FMath::Min(Near, IsValid(Player) ? FVector::Dist(Player->GetActorLocation(), It->GetActorLocation()) : 1.0e9);
		}
		const bool bFloor = FMath::Abs(It->GetActorLocation().Z - 95.0 - K * 600.0) < 260.0;
		if ((!bFloor && Near > 1500.0) || Near > 8500.0)
		{
			It->Destroy();
			continue;
		}
		Here += bFloor;
	}
	if (Now >= NextCome && Here < Most)
	{
		NextCome = Now + FMath::FRandRange(0.5f, 1.3f);
		Come(K, Least, Far, FMath::FRand() < Angry);
	}
}

void ABKEvening::Work(double Now)
{
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Director)
	{
		return;
	}
	const double Age = Now - PartAt;
	Director->Countdown = -1;
	// those who eat with the hero sit down as soon as they come
	if (IsCalm())
	{
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It) && !It->IsRiding() && Chairs.IsValidIndex(static_cast<int32>(It->GetWho())))
			{
				It->Arm(255);
				It->Sit(Chairs[static_cast<int32>(It->GetWho())]->GetComponentTransform());
			}
		}
	}
	else
	{
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It) && It->HasGun() && GetPart() < EBKPart::Over)
			{
				It->Arm(static_cast<uint8>(FBKBlade::Of(EBKItem::Pan)));
			}
		}
	}
	bool bArmed = false;
	for (const ABKHero* It : Director->GetHeroes())
	{
		bArmed |= IsValid(It) && (It->IsLocallyControlled() ? It->IsArmed() : It->HoldsThing());
	}
	switch (GetPart())
	{
	case EBKPart::Dinner:
		if (Reached(Order, 300.0f) || Age > 110.0)
		{
			Set(EBKPart::Drop);
		}
		break;
	case EBKPart::Drop:
		if (Age > 21.5 || (Director->GetHumans() == 1 && !Director->bScene && Age > 1.0))
		{
			Set(EBKPart::Back);
		}
		break;
	case EBKPart::Back:
		if ((Reached(Table, 330.0f) && Age > 7.0) || Age > 28.0)
		{
			Set(EBKPart::Scream);
		}
		break;
	case EBKPart::Scream:
		Hunt(Now, 5, 0.5f, 1300.0f, 4200.0f);
		if (bArmed && !Said)
		{
			Said = 1;
			PartAt = Now;
			Director->Speak(TEXT("Молл нож взят"));
		}
		if ((Said && Age > 6.0) || Age > 75.0)
		{
			Set(EBKPart::Third);
		}
		break;
	case EBKPart::Third:
		Hunt(Now, 9, 0.35f, 1500.0f, 4600.0f);
		if (Floor() <= 1)
		{
			Set(EBKPart::Second);
		}
		break;
	case EBKPart::Second:
		Hunt(Now, 15, 0.22f, 1500.0f, 5200.0f);
		if (!bSeenJam && (Reached(Blocked, 900.0f) || Age > 60.0))
		{
			bSeenJam = true;
			Director->ObjectiveLocation = OpenTop;
			Director->Speak(TEXT("Молл завал"));
		}
		if (Floor() <= 0)
		{
			Set(EBKPart::First);
		}
		break;
	case EBKPart::First:
		Hunt(Now, 18, 0.25f, 1600.0f, 5600.0f);
		if (!Said && Reached(GuardAt.At, 520.0f))
		{
			Said = 1;
			Director->Speak(TEXT("Молл охранник"));
			Director->Objective = BKStory::Word(TEXT("Молл пульт"), TEXT("Включите подъём ворот"));
			Director->ObjectiveLocation = PanelAt.At;
			const FTransform Spot(FRotator(0.0f, 40.0f, 0.0f), GuardAt.At + FRotator(0.0f, GuardAt.Yaw, 0.0f).Vector() * 75.0f + FVector(0, 0, 40));
			if (ABKPickup* Gun = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Gun->Item = EBKItem::Pistol;
				Gun->Mag = 8;
				Gun->Reserve = 0;
				Gun->FinishSpawning(Spot);
				Gun->SetLifeSpan(0.0f);
				Gun->Throw(FVector(0, 0, 30));
			}
		}
		if (!Reached(Exit, 1.0e6f, false))
		{
			break;
		}
		break;
	case EBKPart::Alarm:
	{
		const float Long = 32.0f;
		Gate = FMath::Clamp(static_cast<float>(Age) / Long, 0.0f, 1.0f);
		Director->Countdown = FMath::Max(0, FMath::CeilToInt32(Long - Age));
		if (Now >= NextWave)
		{
			NextWave = Now + 11.0;
			WaveLeft += 7 + 2 * Director->GetHumans();
		}
		if (WaveLeft > 0 && Now >= NextCome && Director->GetInfected().Num() < 30)
		{
			NextCome = Now + 0.35;
			if (Come(0, 1500.0f, 5200.0f, true))
			{
				--WaveLeft;
			}
		}
		Hunt(Now, 12, 0.8f, 1600.0f, 5600.0f);
		if (Age > Long)
		{
			Set(EBKPart::Door);
		}
		break;
	}
	case EBKPart::Door:
		Gate = 1.0f;
		Hunt(Now, 20, 0.9f, 1600.0f, 5600.0f);
		break;
	default:
		break;
	}
	// somebody is already outside: through the gate or through a broken window
	if (GetPart() >= EBKPart::Third)
	{
		for (const ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It) && It->IsUp() && !It->IsFlying() && It->GetActorLocation().Z < 420.0 && !IsInside(It->GetActorLocation()) && !IsInside(It->GetActorLocation() + FVector(120, 0, 0)) && !IsInside(It->GetActorLocation() - FVector(120, 0, 0)))
			{
				Set(EBKPart::Over);
				break;
			}
		}
	}
}

// ---------------------------------------------------------------- Every frame, on every machine

void ABKEvening::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Director || !Part)
	{
		return;
	}
	ABKHero* Mine = Director->GetHero();
	if (!bStripped && Mine && Mine->GetPerson() >= 0 && IsActive())
	{
		bStripped = true;
		Mine->Strip();
	}
	// the curtain rolls up into its box
	if (Shutters.Num())
	{
		const float Was = static_cast<float>(Shutters[0]->GetRelativeScale3D().Z);
		const float Want = FMath::Max(0.05f, 1.0f - Gate);
		if (!FMath::IsNearlyEqual(Was, Want, 0.0005f))
		{
			const float Next = FMath::FInterpConstantTo(Was, Want, DeltaSeconds, 0.12f);
			FVector Size = Shutters[0]->GetRelativeScale3D();
			Size.Z = Next;
			Shutters[0]->SetRelativeScale3D(Size);
			const double Now = GetWorld()->GetTimeSeconds();
			if (Now > NextTalk)
			{
				NextTalk = Now + 1.15;
				BKAsset::Play(this, TEXT("GateRoll"), Gates[0].At + FVector(0, 0, 400), 0.8f, 1.0f, 6000.0f);
			}
		}
	}
	if (SceneAt > 0.0)
	{
		Scene(DeltaSeconds);
	}
}

// ---------------------------------------------------------------- One drop

void ABKEvening::MulticastScene_Implementation()
{
	ABKDirector* Director = ABKDirector::Get(this);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Director || !PC || SceneAt > 0.0)
	{
		return;
	}
	SceneAt = GetWorld()->GetRealTimeSeconds();
	Shot = -1;
	bDripped = bFell = false;
	Director->bScene = true;
	const auto Actor = [this](const FVector& Foot, float Yaw, int32 Who, uint8 InMood)
	{
		const FTransform Spot(FRotator(0.0f, Yaw, 0.0f), Foot + FVector(0, 0, InMood == 2 ? 101 : 96));
		ABKCivil* New = GetWorld()->SpawnActorDeferred<ABKCivil>(ABKCivil::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (New)
		{
			New->SetReplicates(false);
			New->bPuppet = true;
			New->AutoPossessAI = EAutoPossessAI::Disabled;
			New->Setup(Who);
			New->FinishSpawning(Spot);
			New->Settle(InMood);
			New->SetActorEnableCollision(false);
			New->GetCharacterMovement()->DisableMovement();
		}
		return New;
	};
	Guest = Actor(Cafe - FVector(74, 0, 0), 0.0f, 918273, 2);
	Doctor = Actor(Cafe + FVector(26, 92, 0), -128.0f, 551177, 3);
	Passer = Actor(Cafe + FVector(420, 185, 0), 180.0f, 330099, 3);
	if (Guest)
	{
		FBKLook Look;
		Look.Build = 0;
		Look.Face = 2;
		Look.Top = TEXT("crewneck");
		Look.Legs = TEXT("jeans");
		Look.Shirt = FLinearColor(0.30f, 0.10f, 0.06f);
		Look.Trousers = FLinearColor(0.02f, 0.03f, 0.06f);
		Look.Beard = 1;
		BKPeople::Dress(Guest->GetMesh(), Look);
		Guest->Settle(2);
	}
	if (Doctor)
	{
		// a thin man of about sixty in a grey coat
		FBKLook Look;
		Look.Build = 2;
		Look.Face = 3;
		Look.Top = TEXT("buttonDown_blazer");
		Look.Legs = TEXT("slacks");
		Look.Jacket = FLinearColor(0.16f, 0.165f, 0.175f);
		Look.Shirt = FLinearColor(0.55f, 0.56f, 0.58f);
		Look.Trousers = FLinearColor(0.05f, 0.05f, 0.055f);
		Look.Dark = 0.95f;
		Look.Grey = 0.45f;
		Look.Skin = FVector2f(0.34f, 0.42f);
		BKPeople::Dress(Doctor->GetMesh(), Look);
		if (UBKAnim* Body = Cast<UBKAnim>(Doctor->GetMesh()->GetAnimInstance()))
		{
			Body->Rig = EBKRig::Person;
			Body->bCivil = true;
			Body->Stance = 0;
			Body->Raise = 1.0f;
			Body->Nod = 0.0f;
		}
	}
	Flask = Thing(TEXT("/Game/Birkun/Hands/SM_HND_Flask"), FTransform(Cafe + FVector(0, 60, 130)), false);
	Drip = Thing(TEXT("/Game/Birkun/Hands/SM_HND_Drop"), FTransform(FRotator::ZeroRotator, Cafe, FVector(0.001f)), false);
	Cup->SetWorldLocationAndRotation(Cafe + FVector(-24, 6, 77.2f), FRotator(0.0f, 200.0f, 0.0f));
	if (!Eye)
	{
		Eye = GetWorld()->SpawnActor<ACameraActor>();
		Eye->GetCameraComponent()->SetConstraintAspectRatio(false);
	}
	Director->Lines.Reset();
	PC->SetViewTarget(Eye);
}

void ABKEvening::EndScene()
{
	if (SceneAt <= 0.0)
	{
		return;
	}
	SceneAt = -1.0;
	ABKDirector* Director = ABKDirector::Get(this);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (Director)
	{
		Director->bScene = false;
		if (PC && Director->GetHero())
		{
			PC->SetViewTarget(Director->GetHero());
			Director->GetHero()->Dark = 1.2f;
		}
	}
	for (ABKCivil* It : { Guest, Doctor, Passer })
	{
		if (IsValid(It))
		{
			It->Destroy();
		}
	}
	Guest = Doctor = Passer = nullptr;
	for (UStaticMeshComponent* It : { Flask, Drip })
	{
		if (It)
		{
			It->DestroyComponent();
		}
	}
	Flask = Drip = nullptr;
}

/** Five shots, twenty seconds */
void ABKEvening::Scene(float DT)
{
	ABKDirector* Director = ABKDirector::Get(this);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const float T = static_cast<float>(GetWorld()->GetRealTimeSeconds() - SceneAt);
	if (!Director || !PC || !Eye || !Guest || !Doctor || !Passer || T > 21.0f || (T > 0.8f && (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::Escape))))
	{
		EndScene();
		return;
	}
	const auto Look = [this](const FVector& From, const FVector& To, float Fov, float Focus = 0.0f)
	{
		Eye->SetActorLocationAndRotation(From, (To - From).Rotation());
		UCameraComponent* Lens = Eye->GetCameraComponent();
		Lens->SetFieldOfView(Fov);
		Lens->PostProcessSettings.bOverride_DepthOfFieldFocalDistance = Focus > 0.0f;
		Lens->PostProcessSettings.DepthOfFieldFocalDistance = Focus;
		Lens->PostProcessSettings.bOverride_DepthOfFieldFstop = Focus > 0.0f;
		Lens->PostProcessSettings.DepthOfFieldFstop = Focus > 0.0f && Focus < 90.0f ? 5.6f : 2.2f;
	};
	const FVector Coffee = Cafe + FVector(-24, 6, 77.2f + 6.4f);
	// between the thumb and the first finger
	const FVector Fist = (Doctor->GetMesh()->GetBoneLocation(FName("thumb_03_r")) + Doctor->GetMesh()->GetBoneLocation(FName("index_03_r"))) * 0.5 + FVector(0, 0, 0.5);
	UBKAnim* Drinker = Cast<UBKAnim>(Guest->GetMesh()->GetAnimInstance());
	UBKAnim* Old = Cast<UBKAnim>(Doctor->GetMesh()->GetAnimInstance());
	const int32 Was = Shot;
	Shot = T < 5.0f ? 0 : T < 8.2f ? 1 : T < 12.0f ? 2 : T < 17.0f ? 3 : 4;
	if (Shot != Was)
	{
		const TArray<FString>& Words = BKStory::Part(TEXT("Сцена капля"));
		if (Words.IsValidIndex(Shot))
		{
			FString Who, What;
			Director->Lines.Reset();
			Director->LineAt = 0.0;
			if (Words[Shot].Split(TEXT("|"), &Who, &What) && !What.TrimStartAndEnd().IsEmpty())
			{
				Director->Lines.Add({ Who.TrimStartAndEnd(), What.TrimStartAndEnd() });
			}
		}
	}

	// somebody in a hurry passes behind the doctor and pushes his elbow at 7.2 s
	const float Step = FMath::Clamp((T - 3.6f) / 7.0f, 0.0f, 1.0f);
	Passer->SetActorLocation(Cafe + FVector(FMath::Lerp(420.0f, -560.0f, Step), 158.0f, 96.0f));
	if (UBKAnim* Legs = Cast<UBKAnim>(Passer->GetMesh()->GetAnimInstance()))
	{
		if (Step > 0.0f && Step < 1.0f && !Legs->IsActing())
		{
			Legs->Play(TEXT("Human/Walk02"), 1.0f, true, false, 0.0f, 0.1f);
		}
	}
	if (Flask)
	{
		if (T < 7.2f)
		{
			Flask->SetWorldLocationAndRotation(Fist, FRotator(FMath::Sin(T * 1.7f) * 9.0f, -128.0f, 12.0f + FMath::Sin(T * 2.3f) * 7.0f));
		}
		else
		{
			if (!bFell)
			{
				bFell = true;
				if (Old)
				{
					Old->Flinch(-FVector::YAxisVector, 30.0f);
					Old->Raise = 0.35f;
				}
				BKAsset::Play2D(this, TEXT("Thud"), 0.5f, 1.2f);
			}
			// turns in the air, hits the edge of the saucer and lies on the table
			const float F = FMath::Clamp((T - 8.2f) / 0.95f, 0.0f, 1.0f);
			const FVector A = Coffee + FVector(9.0f, 15.0f, 26.0f), B = Cafe + FVector(-10.0f, 20.0f, 78.4f);
			Flask->SetWorldLocationAndRotation(FMath::Lerp(A, B, F) + FVector(0, 0, -10.0f * F * (1.0f - F)), FRotator(FMath::Lerp(20.0f, 90.0f, F) + (F < 1.0f ? T * 260.0f : 0.0f), 50.0f, 0.0f));
			Flask->SetVisibility(T >= 8.2f);
			if (F >= 0.72f && !bDripped)
			{
				bDripped = true;
				BKAsset::Play2D(this, TEXT("Clink"), 0.9f, 1.25f);
			}
		}
	}
	if (Drip)
	{
		// slower than in life: everybody has to see it
		const float F = FMath::Clamp((T - 9.0f) / 1.15f, 0.0f, 1.0f);
		const bool bSeen = T > 9.0f && F < 1.0f;
		Drip->SetWorldLocation(Coffee + FVector(1.5f, 1.0f, 11.5f * (1.0f - F * F)));
		Drip->SetWorldScale3D(FVector(bSeen ? 0.85f : 0.001f));
		if (F >= 1.0f && Said != 77)
		{
			Said = 77;
			BKAsset::Play2D(this, TEXT("DropIn"), 1.0f);
			if (ABKFx* Fx = ABKFx::Get(this))
			{
				Fx->Chips(Coffee + FVector(1.5f, 1.0f, 0.6f), FVector::UpVector, 4, FLinearColor(0.03f, 0.012f, 0.004f), 0.35f, false, 46.0f);
			}
		}
	}
	if (Drinker)
	{
		Drinker->Sip = T > 13.0f && T < 15.9f ? 1.0f : 0.0f;
		Drinker->Nod = T > 17.6f ? 34.0f : T < 12.0f ? 12.0f : 0.0f;
	}
	if (T > 12.9f && T < 16.3f)
	{
		const FVector Palm = Guest->GetMesh()->GetBoneLocation(FName("hand_r"));
		Cup->SetWorldLocationAndRotation(Palm + Guest->GetActorForwardVector() * 8.0f + Guest->GetActorRightVector() * -5.0f + FVector(0, 0, -2), FRotator(T > 14.0f && T < 15.6f ? -28.0f : 0.0f, 200.0f, 0.0f));
	}
	else
	{
		Cup->SetWorldLocationAndRotation(Cafe + FVector(-24, 6, 77.2f), FRotator(0.0f, 200.0f, 0.0f));
	}
	if (T > 12.0f)
	{
		// the doctor has already put it into his pocket and goes away
		const float Away = FMath::Clamp((T - 12.0f) / 5.0f, 0.0f, 1.0f);
		Doctor->SetActorLocationAndRotation(Cafe + FVector(26.0f + 520.0f * Away, 92.0f + 90.0f * Away, 96.0f), FRotator(0.0f, 10.0f, 0.0f));
		if (Flask)
		{
			Flask->SetVisibility(false);
		}
		if (Old)
		{
			Old->Raise = 0.0f;
			if (!Old->IsActing() && Away < 1.0f)
			{
				Old->Play(TEXT("Human/Walk04"), 1.0f, true, false, 0.0f, 0.1f);
			}
		}
	}

	switch (Shot)
	{
	case 0:
	{
		// over the cafe: two men who do not know each other
		const float A = FMath::SmoothStep(0.0f, 5.0f, T);
		Look(Cafe + FVector(300.0f - 70.0f * A, -330.0f + 50.0f * A, 175.0f - 18.0f * A), Cafe + FVector(-10, 30, 117), 45.0f, 380.0f);
		break;
	}
	case 1:
		Look(Fist + FVector(-42.0f, -62.0f, 7.0f) + FVector(0, 0, T * 0.6f), Fist + FVector(0, 0, 2), 34.0f, 74.0f);
		break;
	case 2:
	{
		const float A = (T - 8.2f) / 3.8f;
		Look(Coffee + FVector(27.0f - 4.0f * A, -33.0f + 4.0f * A, 21.0f - 2.0f * A), Coffee + FVector(3, 4, 2.0f), 34.0f, 44.0f);
		break;
	}
	case 3:
		Look(Cafe + FVector(112.0f, -96.0f, 128.0f), Cafe + FVector(-62, 4, 112), 36.0f, 200.0f);
		break;
	default:
	{
		const float A = (T - 17.0f) / 4.0f;
		Look(Cafe + FVector(26.0f - 16.0f * A, -34.0f, 104.0f), Cafe + FVector(-64, 2, 113), 40.0f, 92.0f);
		break;
	}
	}
}
