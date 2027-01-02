// Bir kun: runs the campaign. The host thinks for everybody, the others only see the result

#include "BKBreak.h"
#include "BKLife.h"
#include "BKRail.h"
#include "BKCampaign.h"
#include "BKField.h"
#include "BKEvening.h"
#include "BKTale.h"

#include "BKNet.h"
#include "BKRide.h"
#include "BKTest.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Net/UnrealNetwork.h"

namespace BK
{
	bool OnNav(const UWorld* World, const FVector& At);
}

// ---------------------------------------------------------------- Director

static TWeakObjectPtr<ABKDirector> GBKDirector;
static TAutoConsoleVariable<int32> CVarTale(TEXT("bk.Tale"), -1, TEXT("From which task the story goes, 0..59. For checks"));
static TAutoConsoleVariable<int32> CVarMall(TEXT("bk.Mall"), 1, TEXT("0: a new game begins on the street at once"));

ABKDirector::ABKDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.0f);
}

void ABKDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKDirector, Objective);
	DOREPLIFETIME(ABKDirector, ObjectiveLocation);
	DOREPLIFETIME(ABKDirector, Countdown);
	DOREPLIFETIME(ABKDirector, bFinale);
	DOREPLIFETIME(ABKDirector, bVictory);
	DOREPLIFETIME(ABKDirector, Kills);
}

bool ABKDirector::IsShared() const
{
	return GetNetMode() != NM_Standalone;
}

void ABKDirector::Forget(AActor* It)
{
	Infected.Remove(Cast<ABKInfected>(It));
	Friends.Remove(Cast<ABKFriend>(It));
	Heroes.Remove(Cast<ABKHero>(It));
}

void ABKDirector::EndPlay(const EEndPlayReason::Type Why)
{
	BKLan::Stop();
	Super::EndPlay(Why);
}

ABKDirector* ABKDirector::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (GBKDirector.IsValid() && GBKDirector->GetWorld() == World)
	{
		return GBKDirector.Get();
	}
	if (World)
	{
		for (TActorIterator<ABKDirector> It(World); It; ++It)
		{
			GBKDirector = *It;
			return *It;
		}
	}
	return nullptr;
}

void ABKDirector::BeginPlay()
{
	Super::BeginPlay();
	MaxAlive = 58;
	HordeSize = 24;
	GBKDirector = this;
	// those who came before the director
	for (TActorIterator<ABKHero> It(GetWorld()); It; ++It) { Enlist(*It); }
	for (TActorIterator<ABKFriend> It(GetWorld()); It; ++It) { Enlist(*It); }
	for (TActorIterator<ABKInfected> It(GetWorld()); It; ++It) { Enlist(*It); }
	BKLan::Watch();
	const double Now = GetWorld()->GetTimeSeconds();
	NextHorde = Now + 50.0;
	NextSpecial = Now + 35.0;
	NextAmbient = Now + 1.0;

	// every machine has its own grass and its own far crowd
	if (!ABKField::Get(this))
	{
		GetWorld()->SpawnActor<ABKField>();
	}
	if (HasAuthority() && !ABKBreak::Get(this))
	{
		GetWorld()->SpawnActor<ABKBreak>();
	}
	Boot();
	ABKTest::Start(GetWorld());
}

void ABKDirector::Say(const FString& InText, float Seconds)
{
	MulticastSay(InText, Seconds);
}

void ABKDirector::Whisper(const FString& InText, float Seconds)
{
	MulticastSay_Implementation(InText, Seconds);
}

void ABKDirector::MulticastSay_Implementation(const FString& InText, float Seconds)
{
	Message = InText;
	MessageUntil = GetWorld()->GetRealTimeSeconds() + Seconds;
}

void ABKDirector::MulticastTalk_Implementation(const FString& Who, const FString& InText)
{
	Lines.Add({ Who, InText });
}

void ABKDirector::MulticastSound_Implementation(const FString& Name, FVector_NetQuantize At, float Volume, float Pitch, float Range)
{
	BKAsset::Play(this, *Name, At, Volume, Pitch, Range);
}

void ABKDirector::MulticastBlast_Implementation(FVector_NetQuantize At)
{
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		Fx->Blast(At);
	}
	if (ABKField* Field = ABKField::Get(this))
	{
		Field->Blast(At, 800.0f);
	}
	if (ABKBreak* City = ABKBreak::Get(this))
	{
		City->Scorch(At, 190.0f);
	}
	BKAsset::Play(this, TEXT("Blast"), At, 1.0f, FMath::FRandRange(0.92f, 1.06f), 16000.0f);
	if (Hero.IsValid())
	{
		Hero->Shake(FMath::GetMappedRangeValueClamped(FVector2D(300.0, 2600.0), FVector2D(9.0, 0.0), FVector::Dist(Hero->GetActorLocation(), At)));
	}
}

void ABKDirector::MulticastEnding_Implementation()
{
	Open(EBKScreen::Ending);
}

FString ABKDirector::GetObjective() const
{
	if (Countdown >= 0)
	{
		return FString::Printf(TEXT("%s: %d сек"), *Objective, Countdown);
	}
	if (Objective.IsEmpty() || bVictory || !Hero.IsValid() || ObjectiveLocation.IsZero())
	{
		return Objective;
	}
	return FString::Printf(TEXT("%s: %d м"), *Objective, FMath::RoundToInt32(FVector::Dist2D(Hero->GetActorLocation(), ObjectiveLocation) / 100.0f));
}

/** Friends who are not taken by players go by themselves */
void ABKDirector::SpawnFriends()
{
	const ABKHero* Near = nullptr;
	for (const ABKHero* It : Heroes)
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying() && !It->GetCar())
		{
			Near = It;
			break;
		}
	}
	if (!Near)
	{
		return;
	}
	bFriendsCame = true;
	for (int32 i = 0; i < 4; ++i)
	{
		const EBKFriend Who = static_cast<EBKFriend>(i);
		const bool bTaken = Heroes.ContainsByPredicate([i](const ABKHero* It) { return IsValid(It) && It->GetPerson() == i + 1; }) || Friends.ContainsByPredicate([Who](const ABKFriend* It) { return IsValid(It) && It->GetWho() == Who; });
		if (bTaken)
		{
			continue;
		}
		const FVector Side = Near->GetActorRightVector() * (i % 2 ? 90.0f : -90.0f) - Near->GetActorForwardVector() * (30.0f + 90.0f * (i / 2));
		const FTransform Spot(Near->GetActorRotation(), Near->GetActorLocation() + Side);
		if (ABKFriend* Friend = GetWorld()->SpawnActorDeferred<ABKFriend>(ABKFriend::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
		{
			Friend->Setup(Who);
			Friend->FinishSpawning(Spot);
			Friend->SpawnDefaultController();
			for (ABKFriend* Other : Friends)
			{
				if (IsValid(Other) && Other != Friend)
				{
					Friend->MoveIgnoreActorAdd(Other);
					Other->MoveIgnoreActorAdd(Friend);
				}
			}
			Friends.AddUnique(Friend);
		}
	}
}

/** Every new player becomes one of the friends and appears near the others */
void ABKDirector::Welcome()
{
	for (ABKHero* It : Heroes)
	{
		if (!IsValid(It) || It->GetPerson() >= 0 || !It->GetController())
		{
			continue;
		}
		int32 Free = 0;
		while (Free < 4 && Heroes.ContainsByPredicate([Free](const ABKHero* Other) { return IsValid(Other) && Other->GetPerson() == Free; }))
		{
			++Free;
		}
		It->SetPerson(Free);
		const ABKHero* Old = nullptr;
		for (const ABKHero* Other : Heroes)
		{
			if (IsValid(Other) && Other != It && Other->GetPerson() >= 0 && Other->IsUp() && !Other->IsFlying())
			{
				Old = Other;
				break;
			}
		}
		// the friend who went by himself gives his place to the player
		FVector At = Old ? Old->GetActorLocation() - Old->GetActorForwardVector() * 120.0f + FVector(0, 0, 20) : FVector::ZeroVector;
		const TArray<ABKFriend*> Copy = Friends;
		for (ABKFriend* Bot : Copy)
		{
			if (IsValid(Bot) && static_cast<int32>(Bot->GetWho()) + 1 == Free)
			{
				if (!Bot->IsRiding() && !Bot->IsDown())
				{
					At = Bot->GetActorLocation() + FVector(0, 0, 10);
				}
				Friends.Remove(Bot);
				Bot->Destroy();
			}
		}
		const ABKTale* Tale = ABKTale::Get(this);
		if (At.IsZero() && Tale && Tale->GetTask())
		{
			At = Tale->GetTask()->Home + FVector(0, 0, 110);
		}
		if (At.IsZero() && NextCheckpoint > 1 && Checkpoints.IsValidIndex(NextCheckpoint - 1))
		{
			At = Checkpoints[NextCheckpoint - 1] + FVector(0, 0, 110);
		}
		if (!At.IsZero())
		{
			It->Place(At, It->GetActorRotation().Yaw);
		}
		if (IsShared() && Heroes.Num() > 1)
		{
			Say(FString::Printf(TEXT("%s теперь с нами"), *It->GetNick()), 4.0f);
		}
	}
}

void ABKDirector::Farewell(ABKHero* Who)
{
	if (IsValid(Who))
	{
		if (Who->GetCar())
		{
			Who->GetCar()->Leave(Who);
		}
		Say(FString::Printf(TEXT("%s вышел из игры"), *Who->GetNick()), 4.0f);
		Heroes.Remove(Who);
	}
	bFriendsCame = false;	// his friend comes back
}

bool ABKDirector::FindSpawnPoint(float MinDistance, float MaxDistance, FVector& Out) const
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	TArray<const ABKHero*, TInlineAllocator<5>> Eyes;
	for (const ABKHero* It : Heroes)
	{
		if (IsValid(It) && !It->IsDead() && !It->IsFlying())
		{
			Eyes.Add(It);
		}
	}
	if (Eyes.IsEmpty() && Heroes.Num() && IsValid(Heroes[0]))
	{
		Eyes.Add(Heroes[0]);	// the street behind the menu
	}
	if (!Nav || Eyes.IsEmpty())
	{
		return false;
	}
	const ABKHero* Focus = Eyes[FMath::RandRange(0, Eyes.Num() - 1)];
	const FVector Origin = Focus->GetActorLocation();
	const float ToObjective = (ObjectiveLocation - Origin).Rotation().Yaw;
	const bool bWild = !BK::OnNav(GetWorld(), Origin);
	const float Feet = static_cast<float>(Origin.Z) - 96.0f;

	for (int32 i = 0; i < 24; ++i)
	{
		// more often ahead of the team than behind it
		const float Yaw = FMath::FRand() < 0.6f ? ToObjective + FMath::FRandRange(-70.0f, 70.0f) : FMath::FRandRange(0.0f, 360.0f);
		const float Distance = FMath::FRandRange(MinDistance, MaxDistance);
		FVector Candidate = Origin + FRotator(0.0f, Yaw, 0.0f).Vector() * Distance;
		Candidate.Z = 20.0f;

		FNavLocation Point;
		const ABKRail* Rail = Origin.Z < -820.0 ? ABKRail::Get(this) : nullptr;
		if (Rail)
		{
			// under the ground they come out of the dark of the tunnels
			if (!Rail->Lurk(Origin, MinDistance * 0.7f, MaxDistance * 0.8f, Point.Location))
			{
				continue;
			}
		}
		else if (bWild)
		{
			// the rest of the city has no navigation mesh: any open ground is good
			FHitResult Floor;
			FCollisionQueryParams Down(SCENE_QUERY_STAT(BKFloor), false, Focus);
			const FVector Top(Candidate.X, Candidate.Y, Feet + 6000.0f);
			if (!GetWorld()->LineTraceSingleByChannel(Floor, Top, Top - FVector(0, 0, 6500), ECC_Visibility, Down) || FMath::Abs(Floor.ImpactPoint.Z - Feet) > 180.0f)
			{
				continue;
			}
			Point.Location = Floor.ImpactPoint;
		}
		else if (!Nav->ProjectPointToNavigation(Candidate, Point, FVector(250.0f, 250.0f, 200.0f)))
		{
			continue;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSpawn), false, Focus);
		// a roof above means the point is inside a building
		if (!Rail && GetWorld()->LineTraceTestByChannel(Point.Location + FVector(0, 0, 30000), Point.Location + FVector(0, 0, 260), ECC_Visibility, Params))
		{
			continue;
		}
		const FVector Head = Point.Location + FVector(0, 0, 150);
		bool bUnseen = true, bClose = false;
		for (const ABKHero* It : Eyes)
		{
			const FVector EyeAt = It->GetActorLocation() + FVector(0, 0, 60);
			bClose |= FVector::Dist(EyeAt, Head) < MinDistance * 0.7f;
			const bool bBehind = FVector::DotProduct((Head - EyeAt).GetSafeNormal(), It->GetBaseAimRotation().Vector()) < 0.25f;
			bUnseen &= bBehind || GetWorld()->LineTraceTestByChannel(EyeAt, Head, ECC_Visibility, Params);
		}
		if (bClose)
		{
			continue;
		}
		// never appear in front of the player, unless far away
		if (bUnseen || (i > 12 && Distance > 3500.0f))
		{
			Out = Point.Location;
			return true;
		}
	}
	return false;
}

ABKInfected* ABKDirector::Put(EBKInfectedType InType, bool bHunting, const FVector& Point)
{
	if (Infected.Num() >= MaxAlive)
	{
		return nullptr;
	}
	const FTransform Spot(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Point + FVector(0, 0, 96.0f));
	ABKInfected* New = GetWorld()->SpawnActorDeferred<ABKInfected>(ABKInfected::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (New)
	{
		New->Setup(InType, bHunting);
		New->FinishSpawning(Spot);
		if (!New->GetController())
		{
			New->SpawnDefaultController();
		}
		Infected.AddUnique(New);
	}
	return New;
}

void ABKDirector::Stock(double Now)
{
	if (Now < NextShop)
	{
		return;
	}
	if (NextShop <= 0.0)
	{
		TArray<FString> Rows;
		FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectContentDir() / TEXT("Text/shops.txt")));
		for (const FString& Line : Rows)
		{
			TArray<FString> W;
			Line.ParseIntoArrayWS(W);
			auto F = [&W](int32 i) { return W.IsValidIndex(i) ? FCString::Atod(*W[i]) : 0.0; };
			if (W.Num() > 2 && W[0] == TEXT("S"))
			{
				Shops.AddDefaulted_GetRef().At = FVector(F(1), F(2), 100.0);
			}
			else if (W.Num() > 5 && W[0] == TEXT("I") && Shops.Num())
			{
				FShop::FThing& New = Shops.Last().Things.AddDefaulted_GetRef();
				New.Item = static_cast<EBKItem>(FMath::Clamp(FCString::Atoi(*W[1]), 0, static_cast<int32>(EBKItem::Spade)));
				New.At = FVector(F(2), F(3), F(4));
				New.Yaw = static_cast<float>(F(5));
			}
			else if (W.Num() > 2 && W[0] == TEXT("Z") && Shops.Num())
			{
				Shops.Last().Dead.Add(FVector(F(1), F(2), 12.0));
			}
		}
	}
	NextShop = Now + 0.7;
	for (FShop& It : Shops)
	{
		if (It.bFull)
		{
			continue;
		}
		const ABKHero* Near = BK::Closest(this, It.At);
		if (!Near || FVector::Dist(Near->GetActorLocation(), It.At) > 8500.0)
		{
			continue;
		}
		It.bFull = true;
		int32 Laid = 0;
		for (const FShop::FThing& Thing : It.Things)
		{
			Laid += ABKPickup::Lay(GetWorld(), Thing.Item, Thing.At, Thing.Yaw, 190.0f) != nullptr;
		}
		for (const FVector& Spot : It.Dead)
		{
			Put(EBKInfectedType::Common, false, Spot);
		}
		UE_LOG(LogTemp, Display, TEXT("BirKun: a store is open, %d of %d things"), Laid, It.Things.Num());
		break;		// one in a beat
	}
}

void ABKDirector::Enlist(ABKCivil* It)
{
	Civils.AddUnique(It);
}

void ABKDirector::Lure(const FVector& Location, float Radius)
{
	for (ABKInfected* It : Infected)
	{
		if (IsValid(It) && FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(Radius))
		{
			It->Hear(Location);
		}
	}
}

/** Out of the mall. A police car stands at the door, its boot is open */
void ABKDirector::StartStreet(const FVector& Door)
{
	if (Checkpoints.Num())
	{
		Checkpoints[0] = Door;
	}
	NextCheckpoint = 1;
	const double Now = GetWorld()->GetTimeSeconds();
	NextHorde = Now + 50.0;
	NextSpecial = Now + 40.0;
	NextAmbient = Now + 1.0;
	// nobody is left in the building
	int32 Late = 0;
	for (ABKFriend* It : Friends)
	{
		if (IsValid(It) && (It->IsDown() || FVector::Dist(It->GetActorLocation(), Door) > 2600.0))
		{
			It->Raise();
			It->TeleportTo(Door + FVector(260.0 + 90.0 * (Late / 2), Late % 2 ? 110.0 : -110.0, 100.0), FRotator(0.0f, 180.0f, 0.0f));
			++Late;
		}
	}
	if (ABKTale* Tale = GetWorld()->SpawnActor<ABKTale>())
	{
		Tale->Start(FBKTask::Mall, false);
	}
}

/** The patrol car at the exit of the mall, the doors are open and the guns are on the ground */
void ABKDirector::LayGuns(const FVector& Door)
{
	GetWorld()->SpawnActor<ABKCar>(Door + FVector(-330.0f, 390.0f, 8.0f), FRotator(0.0f, 96.0f, 0.0f));
	static const EBKItem Boot[] = { EBKItem::Smg, EBKItem::Shotgun, EBKItem::Carbine, EBKItem::Assault, EBKItem::Pistol, EBKItem::Medkit, EBKItem::Medkit, EBKItem::Grenade, EBKItem::Ammo, EBKItem::Ammo };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Boot); ++i)
	{
		ABKPickup::Lay(GetWorld(), Boot[i], Door + FVector(-130.0f - 95.0f * (i / 5), -230.0f + 115.0f * (i % 5), 190.0f), 30.0f * i, 320.0f);
	}
}

ABKInfected* ABKDirector::SpawnInfected(EBKInfectedType InType, bool bHunting, float MinDistance, float MaxDistance)
{
	FVector Point;
	if (Infected.Num() >= MaxAlive || !FindSpawnPoint(MinDistance, MaxDistance, Point))
	{
		return nullptr;
	}
	const FTransform Spot(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Point + FVector(0, 0, 96.0f));
	ABKInfected* New = GetWorld()->SpawnActorDeferred<ABKInfected>(ABKInfected::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (New)
	{
		New->Setup(InType, bHunting);
		if (!bHunting && InType == EBKInfectedType::Common && FMath::FRand() < 0.14f)
		{
			New->LieDown();
		}
		New->FinishSpawning(Spot);
		if (!New->GetController())
		{
			New->SpawnDefaultController();
		}
		Infected.AddUnique(New);
	}
	return New;
}

bool ABKDirector::Rise(const FVector& At, float Yaw, int32 Seed, bool bRun)
{
	// a few places are left for those who come with the story
	const ABKEvening* Evening = ABKEvening::Get(this);
	if (Infected.Num() >= MaxAlive - 6 || bVictory || (Evening && Evening->IsActive()))
	{
		return false;
	}
	FHitResult Floor;
	FCollisionQueryParams Down(SCENE_QUERY_STAT(BKFloor), false);
	if (!GetWorld()->LineTraceSingleByChannel(Floor, At + FVector(0, 0, 190), At - FVector(0, 0, 160), ECC_Visibility, Down) || Floor.bStartPenetrating)
	{
		return false;
	}
	const FTransform Spot(FRotator(0.0f, Yaw, 0.0f), Floor.ImpactPoint + FVector(0, 0, 98.0f));
	ABKInfected* New = GetWorld()->SpawnActorDeferred<ABKInfected>(ABKInfected::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!New)
	{
		return false;
	}
	New->Setup(EBKInfectedType::Common, bRun);
	New->Born(Seed, bRun ? 2 : 0);
	New->FinishSpawning(Spot);
	if (!New->GetController())
	{
		New->SpawnDefaultController();
	}
	Infected.AddUnique(New);
	return true;
}

void ABKDirector::OnInfectedDied(ABKInfected* Who)
{
	++Kills;
	Infected.Remove(Who);
	Bodies.RemoveAll([](const TWeakObjectPtr<ABKInfected>& It) { return !It.IsValid(); });
	Bodies.Add(Who);
	if (Bodies.Num() > 80)
	{
		// the bodies stay where they fell. When there are too many, the farthest one goes, and only out of sight
		int32 Worst = 0;
		double Most = -1.0;
		for (int32 i = 0; i < Bodies.Num() - 1; ++i)
		{
			double Near = 1.0e18;
			for (const ABKHero* It : Heroes)
			{
				if (IsValid(It))
				{
					const FVector Way = Bodies[i]->GetActorLocation() - It->GetActorLocation();
					const double Front = FVector::DotProduct(Way.GetSafeNormal(), It->GetBaseAimRotation().Vector()) > 0.3 ? 0.25 : 1.0;
					Near = FMath::Min(Near, Way.SizeSquared() * Front);
				}
			}
			if (Near > Most)
			{
				Most = Near;
				Worst = i;
			}
		}
		Bodies[Worst]->Destroy();
		Bodies.RemoveAt(Worst);
	}
}

void ABKDirector::AlertAround(const FVector& Location, float Radius)
{
	if (ABKField* Field = Radius > 2500.0f ? ABKField::Get(this) : nullptr)
	{
		Field->Noise(Location, Radius * 2.0f);
	}
	for (ABKInfected* It : Infected)
	{
		if (IsValid(It) && FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(Radius))
		{
			// those who are near run at once, the others go to look what it was
			const double Far = FVector::Dist(It->GetActorLocation(), Location);
			if (Far < Radius * 0.5f || FMath::FRand() < 0.35f)
			{
				It->Alert();
			}
			else
			{
				It->Hear(Location);
			}
		}
	}
}

void ABKDirector::ClearFar(float Distance)
{
	const TArray<ABKInfected*> Copy = Infected;
	for (ABKInfected* It : Copy)
	{
		bool bNear = false;
		for (const ABKHero* Player : Heroes)
		{
			bNear |= IsValid(Player) && IsValid(It) && FVector::Dist2D(It->GetActorLocation(), Player->GetActorLocation()) < Distance;
		}
		if (IsValid(It) && !bNear)
		{
			Infected.Remove(It);
			It->Destroy();
		}
	}
}

/** People who are still alive run through the streets */
void ABKDirector::Citizens(double Now)
{
	if (Now < NextCivil)
	{
		return;
	}
	NextCivil = Now + 0.7;
	const TArray<ABKCivil*> Copy = Civils;
	for (ABKCivil* It : Copy)
	{
		double Near = 1.0e9;
		for (const ABKHero* Player : Heroes)
		{
			Near = FMath::Min(Near, IsValid(Player) ? FVector::Dist(It->GetActorLocation(), Player->GetActorLocation()) : 1.0e9);
		}
		if (It->bKept)
		{
			continue;		// the story looks after them
		}
		if (Near > 10500.0)
		{
			Civils.Remove(It);
			It->Destroy();
		}
	}
	FVector Point;
	if (Civils.Num() < 13 && !bFinale && !bVictory && FindSpawnPoint(1900.0f, 6500.0f, Point))
	{
		// somebody rarely runs alone
		const int32 Count = FMath::Min(FMath::RandRange(1, 3), 13 - Civils.Num());
		for (int32 i = 0; i < Count; ++i)
		{
			const FTransform Spot(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Point + FVector(i * 75.0f, i % 2 ? 60.0f : 0.0f, 96.0f));
			if (ABKCivil* New = GetWorld()->SpawnActorDeferred<ABKCivil>(ABKCivil::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
			{
				New->Setup();
				New->FinishSpawning(Spot);
				if (!New->GetController())
				{
					New->SpawnDefaultController();
				}
				Civils.Add(New);
			}
		}
	}
}

/** Is there anybody who can still raise the others? */
bool ABKDirector::TeamStands() const
{
	return Heroes.ContainsByPredicate([](const ABKHero* It) { return IsValid(It) && It->IsUp(); }) || Friends.ContainsByPredicate([](const ABKFriend* It) { return IsValid(It) && !It->IsDown(); });
}

void ABKDirector::UpdateProgress()
{
	const double Now = GetWorld()->GetTimeSeconds();

	if (bFinale)
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt32(FinaleEnd - Now));
		Objective = BKStory::Word(TEXT("Цель ворота"), TEXT("Ворота метро открываются"));
		Countdown = Left;
		if (Wave == 0 && Left < FinaleSeconds * 0.55f)
		{
			Wave = 1;
			HordeLeft += 8;
			for (int32 i = 0; i < 4; ++i)
			{
				SpawnInfected(i == 0 ? EBKInfectedType::Strong : EBKInfectedType::Runner, true, 2000.0f, 6000.0f);
			}
			TalkAt(100);
		}
		if (Wave == 1 && Left < 25)
		{
			Wave = 2;
			TalkAt(101);
		}
		if (Left <= 0)
		{
			bFinale = false;
			bVictory = true;
			EndingAt = GetWorld()->GetRealTimeSeconds() + 5.0;
			HordeLeft = 0;
			Countdown = -1;
			Objective = BKStory::Word(TEXT("Цель вниз"), TEXT("Все в метро!"));
			Say(BKStory::Word(TEXT("Ворота открыты"), TEXT("Ворота открыты! Все вниз!")), 6.0f);
			Save->Place = 1;
			Save->Write();
			const TArray<ABKInfected*> Copy = Infected;
			for (ABKInfected* It : Copy)
			{
				if (IsValid(It))
				{
					It->Stun(999.0f);
				}
			}
		}
		return;
	}

	if (!Checkpoints.IsValidIndex(NextCheckpoint))
	{
		return;
	}
	ObjectiveLocation = Checkpoints[NextCheckpoint];
	Countdown = -1;
	float Distance = 1.0e9f;
	for (const ABKHero* It : Heroes)
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying())
		{
			Distance = FMath::Min(Distance, static_cast<float>(FVector::Dist2D(It->GetActorLocation(), ObjectiveLocation)));
		}
	}
	const bool bLast = NextCheckpoint == Checkpoints.Num() - 1;
	Objective = bLast ? BKStory::Word(TEXT("Цель метро"), TEXT("Дойдите до метро")) : BKStory::Word(FString::Printf(TEXT("Убежище %d"), NextCheckpoint), TEXT("Дойдите до убежища"));

	if (Distance < 700.0f)
	{
		++NextCheckpoint;
		for (ABKHero* It : Heroes)
		{
			if (IsValid(It) && It->IsUp())
			{
				It->Heal(1000.0f);
			}
			else if (IsValid(It))
			{
				It->Return(ObjectiveLocation + FVector(0, 0, 110), It->GetActorRotation().Yaw, 0.6f);
			}
		}
		for (ABKFriend* It : Friends)
		{
			if (IsValid(It))
			{
				It->Heal(1000.0f);
			}
		}
		HordeLeft = 0;
		if (bLast)
		{
			bFinale = true;
			Wave = 0;
			FinaleEnd = Now + FinaleSeconds;
			NextHorde = Now + 4.0;
			Say(BKStory::Word(TEXT("Финал"), TEXT("Держите площадь!")), 5.0f);
			TalkAt(NextCheckpoint - 1);
		}
		else
		{
			NextHorde = Now + 45.0;
			NextSpecial = Now + 30.0;
			Say(BKStory::Word(FString::Printf(TEXT("Глава %d"), NextCheckpoint), TEXT("Убежище")) + TEXT(". Игра сохранена"));
			TalkAt(NextCheckpoint - 1);
			Save->Place = NextCheckpoint;
			Save->Write();
		}
	}
}

/** Everybody goes back to the last shelter */
void ABKDirector::TeamReturn()
{
	const double Now = GetWorld()->GetTimeSeconds();
	WipedAt = 0.0;
	if (bFinale)
	{
		// the last stand starts over
		bFinale = false;
		Countdown = -1;
		NextCheckpoint = Checkpoints.Num() - 1;
	}
	const ABKEvening* Evening = ABKEvening::Get(this);
	ABKTale* Tale = ABKTale::Get(this);
	const FVector Home = Evening && Evening->IsActive() ? Evening->Home() : Tale && Tale->GetTask() ? Tale->Restart() : Checkpoints[FMath::Clamp(NextCheckpoint - 1, 0, Checkpoints.Num() - 1)];
	int32 i = 0;
	auto Spot = [&]() { const FVector At = Home + FVector(110.0f * (i % 3) - 110.0f, 110.0f * (i / 3), 110.0f); ++i; return At; };
	for (ABKHero* It : Heroes)
	{
		if (IsValid(It) && !It->IsFlying())
		{
			if (It->GetCar())
			{
				It->GetCar()->Leave(It);
			}
			It->Return(Spot(), It->GetActorRotation().Yaw, 1.0f);
		}
	}
	for (ABKFriend* It : Friends)
	{
		if (IsValid(It))
		{
			It->Raise();
			It->SetActorLocation(Spot(), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	// give the team a moment to breathe
	const TArray<ABKInfected*> Left = Infected;
	for (ABKInfected* It : Left)
	{
		if (IsValid(It) && FVector::Dist2D(It->GetActorLocation(), Home) < 4500.0f)
		{
			It->Destroy();
		}
	}
	HordeLeft = 0;
	NextHorde = Now + 40.0;
	NextSpecial = Now + 35.0;
	Say(TEXT("Вы вернулись назад. Ещё раз!"), 4.0f);
}

void ABKDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Real = FPlatformTime::Seconds();
	if (Real >= NextReport)
	{
		if (ReportFrame > 0)
		{
			UE_LOG(LogTemp, Display, TEXT("BirKun: fps %.1f, far %d, infected %d, kills %d, checkpoint %d, hero hp %.0f%%, horde left %d"), (GFrameCounter - ReportFrame) / (10.0 + Real - NextReport), ABKField::Get(this) ? ABKField::Get(this)->Count() : -1, Infected.Num(), Kills, NextCheckpoint, Hero.IsValid() ? Hero->GetHPPercent() * 100.0f : 0.0f, HordeLeft);
		}
		NextReport = Real + 10.0;
		ReportFrame = GFrameCounter;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	Hero = Cast<ABKHero>(UGameplayStatics::GetPlayerPawn(this, 0));
	Heroes.RemoveAll([](const ABKHero* It) { return !IsValid(It); });
	Friends.RemoveAll([](const ABKFriend* It) { return !IsValid(It); });
	Infected.RemoveAll([](const ABKInfected* It) { return !IsValid(It) || It->IsDead(); });
	if (!HasAuthority())
	{
		return;		// the host thinks for everybody
	}
	Echoes.RemoveAll([](const TWeakObjectPtr<AActor>& It) { return !It.IsValid(); });
	if (GetNetMode() == NM_ListenServer)
	{
		BKLan::Shout(BKLan::CleanName(Save->Nick), Heroes.Num(), GetWorld()->URL.Port);
	}
	Welcome();

	Targets.Reset();
	const bool bMenu = !IsShared() && (Screen == EBKScreen::Main || Screen == EBKScreen::Intro || Screen == EBKScreen::Net || Screen == EBKScreen::Wait || (Back == EBKScreen::Main && Screen != EBKScreen::None));
	for (ABKHero* It : Heroes)
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying() && !It->IsBusy() && !bMenu)
		{
			Targets.Add(It);
		}
	}
	for (ABKFriend* It : Friends)
	{
		if (IsValid(It) && !It->IsDown())
		{
			Targets.Add(It);
		}
	}
	Civils.RemoveAll([](const ABKCivil* It) { return !IsValid(It) || It->IsDead(); });
	ABKTale* Tale = ABKTale::Get(this);
	for (ABKCivil* It : Civils)
	{
		if (!It->bKept)
		{
			Targets.Add(It);
		}
	}
	if (Tale)
	{
		for (ABKSoldier* It : Tale->GetTroops())
		{
			if (IsValid(It) && !It->IsDown())
			{
				Targets.Add(It);
			}
		}
	}
	Targets.Append(Echoes);
	ABKEvening* Evening = ABKEvening::Get(this);
	if (!bMenu && !(Evening && Evening->IsActive()) && !(Hero.IsValid() && Hero->GetActorLocation().Z < -500.0))
	{
		Citizens(Now);
	}

	if (Heroes.IsEmpty())
	{
		return;
	}
	if (bMenu || (Screen == EBKScreen::Ending && !IsShared()))
	{
		if (Now >= NextAmbient && Infected.Num() < 24)
		{
			NextAmbient = Now + 0.3;
			SpawnInfected(EBKInfectedType::Common, false, 1200.0f, 6000.0f);
		}
		NextHorde = Now + 50.0;
		NextSpecial = Now + 35.0;
		return;
	}
	if (bTour && Hero.IsValid())
	{
		bTour = false;
		Hero->SetFly(true);
	}
	if (!Heroes.ContainsByPredicate([](const ABKHero* It) { return IsValid(It) && !It->IsFlying(); }))
	{
		NextHorde = FMath::Max(NextHorde, Now + 15.0);
		Objective = FString();
		HordeLeft = 0;
		return;
	}
	if (!bEveningAsked && Hero.IsValid() && Hero->GetPerson() >= 0)
	{
		// the story begins in the mall, not on the street
		bEveningAsked = true;
		const int32 From = CVarTale.GetValueOnGameThread() >= 0 ? CVarTale.GetValueOnGameThread() : Save->Step;
		if (From >= FBKTask::Mall && FBKTask::All().Num() > FBKTask::Mall)
		{
			ClearFar(0.0f);
			bGreeted = true;
			Tale = GetWorld()->SpawnActor<ABKTale>();
			Tale->Start(From, true);
		}
		else if (NextCheckpoint <= 1 && Save->Mall < 99 && CVarMall.GetValueOnGameThread() > 0)
		{
			ClearFar(0.0f);
			for (ABKCivil* It : TArray<ABKCivil*>(Civils))
			{
				It->Destroy();
			}
			Civils.Reset();
			Evening = GetWorld()->SpawnActor<ABKEvening>();
			bGreeted = true;
			Evening->Start(Save->Mall);
		}
	}
	if (!bGreeted && Hero.IsValid() && !Hero->IsBusy())
	{
		bGreeted = true;
		Say(BKStory::Word(FString::Printf(TEXT("Глава %d"), FMath::Max(1, NextCheckpoint)), TEXT("Глава 1")), 6.0f);
		if (NextCheckpoint <= 1)
		{
			TalkAt(0);
		}
	}
	if (!bFriendsCame)
	{
		SpawnFriends();
	}
	if (bVictory)
	{
		if (EndingAt > 0.0 && GetWorld()->GetRealTimeSeconds() >= EndingAt)
		{
			EndingAt = 0.0;
			MulticastEnding();
		}
		return;
	}

	// the wounded and the dead
	if (!TeamStands())
	{
		if (WipedAt <= 0.0)
		{
			WipedAt = Now;
			Say(TEXT("Никто не устоял на ногах"), 4.0f);
		}
		else if (Now > WipedAt + 4.5)
		{
			TeamReturn();
		}
		return;
	}
	WipedAt = 0.0;
	const TArray<ABKHero*> All = Heroes;
	for (ABKHero* It : All)
	{
		if (!IsValid(It) || !It->IsDead())
		{
			continue;
		}
		ABKHero* Alive = BK::Closest(this, It->GetActorLocation());
		if (Alive && Now > It->DeadAt + 12.0)
		{
			It->Return(Alive->GetActorLocation() - Alive->GetActorForwardVector() * 130.0f + FVector(0, 0, 30), Alive->GetActorRotation().Yaw, 0.5f);
		}
		else if (!Alive && Now > It->DeadAt + 5.0)
		{
			TeamReturn();
			return;
		}
	}

	if (Evening && Evening->IsActive())
	{
		Evening->Work(Now);
		return;
	}
	if (Tale)
	{
		Tale->Work(Now);
	}
	else
	{
		UpdateProgress();
	}
	if (bVictory)
	{
		return;
	}
	Stock(Now);

	// remove the ones left far behind
	ClearFar(11000.0f);

	// wandering infected around the route
	const bool bCalm = Tale && Tale->IsCalm();
	const FBKTask* Task = Tale ? Tale->GetTask() : nullptr;
	const bool bBusy = Task && Task->Wave > 0.0f;		// the task sends its own waves
	if (Now >= NextAmbient)
	{
		NextAmbient = Now + 0.3;
		if (Infected.Num() < (bCalm ? 12 : Tale ? 26 : 30))
		{
			SpawnInfected(EBKInfectedType::Common, false, bCalm ? 4200.0f : 2000.0f, 7000.0f);
		}
	}
	if (bCalm || bBusy)
	{
		NextHorde = FMath::Max(NextHorde, Now + 45.0);
		NextSpecial = FMath::Max(NextSpecial, Now + (bCalm ? 30.0 : 12.0));
	}

	// hordes
	if (Now >= NextHorde)
	{
		HordeLeft = (bFinale ? HordeSize + 4 : Tale ? HordeSize * 2 / 3 : HordeSize) + 3 * (Heroes.Num() - 1);
		NextHorde = Now + (bFinale ? 24.0 : Tale ? FMath::FRandRange(120.0f, 180.0f) : FMath::FRandRange(60.0f, 85.0f));
		if (!bFinale)
		{
			Say(BKStory::Word(TEXT("Орда"), TEXT("Слышите? Они идут!")), 3.5f);
		}
	}
	for (int32 i = 0; i < 3 && HordeLeft > 0; ++i)
	{
		if (SpawnInfected(EBKInfectedType::Common, true, 2200.0f, 5000.0f))
		{
			--HordeLeft;
		}
	}

	// special infected
	if (Now >= NextSpecial)
	{
		NextSpecial = Now + (Tale ? FMath::FRandRange(60.0f, 95.0f) : FMath::FRandRange(38.0f, 55.0f));
		SpawnInfected(FMath::RandBool() ? EBKInfectedType::Runner : EBKInfectedType::Strong, true, 2500.0f, 5500.0f);
	}
}

