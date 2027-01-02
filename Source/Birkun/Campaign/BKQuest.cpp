// Bir kun: how the tasks go one after another, and the navigator of the phone

#include "BKTale.h"

#include "BKEvening.h"
#include "BKLife.h"
#include "BKNet.h"
#include "BKRail.h"
#include "BKRide.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"

namespace
{
	TWeakObjectPtr<ABKTale> GNowTale;
}

ABKTale::ABKTale()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABKTale::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKTale, Step);
	DOREPLIFETIME(ABKTale, Count);
	DOREPLIFETIME(ABKTale, Caller);
	DOREPLIFETIME(ABKTale, bOver);
}

ABKTale* ABKTale::Get(const UObject* World)
{
	return GNowTale.IsValid() && World && GNowTale->GetWorld() == World->GetWorld() ? GNowTale.Get() : nullptr;
}

void ABKTale::BeginPlay()
{
	Super::BeginPlay();
	GNowTale = this;
	FBKTask::All();
}

void ABKTale::EndPlay(const EEndPlayReason::Type Why)
{
	if (GNowTale.Get() == this)
	{
		GNowTale.Reset();
	}
	Super::EndPlay(Why);
}

const FBKTask* ABKTale::GetTask() const
{
	const TArray<FBKTask>& All = FBKTask::All();
	return All.IsValidIndex(Step) ? &All[Step] : nullptr;
}

bool ABKTale::IsCalm() const
{
	const FBKTask* T = GetTask();
	return !T || T->bCalm || bDone || T->Kind == EBKTask::Talk || T->Kind == EBKTask::Call || T->Kind == EBKTask::Answer || T->Kind == EBKTask::Phone || T->Kind == EBKTask::Arm || T->Kind == EBKTask::Ride;
}

void ABKTale::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Caller.IsEmpty() && Now > RingAt)
	{
		// it rings in the pocket of everybody
		RingAt = Now + 2.6;
		const ABKDirector* Director = ABKDirector::Get(this);
		const ABKHero* Me = Director ? Director->GetHero() : nullptr;
		BKAsset::Play2D(this, Me && Me->IsPhoneOut() ? TEXT("Ring") : TEXT("Buzz"), 0.75f);
	}
}

// ---------------------------------------------------------------- places

FVector ABKTale::Ground(const FVector& At) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKTaleGround), false);
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 130), At - FVector(0, 0, 320), ECC_Visibility, Params) && !Hit.bStartPenetrating)
	{
		return Hit.ImpactPoint;
	}
	return At;
}

FVector ABKTale::Free(const FVector& At, const FVector& Half, float Yaw) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKTaleFree), false);
	FCollisionObjectQueryParams What;
	What.AddObjectTypesToQuery(ECC_WorldStatic);
	What.AddObjectTypesToQuery(ECC_WorldDynamic);
	What.AddObjectTypesToQuery(ECC_Vehicle);
	What.AddObjectTypesToQuery(ECC_Destructible);
	const FCollisionShape Box = FCollisionShape::MakeBox(Half);
	const FQuat Turn(FRotator(0.0f, Yaw, 0.0f));
	const float Far = FMath::Clamp(static_cast<float>(FMath::Max(Half.X, Half.Y)) * 0.8f, 45.0f, 220.0f);
	for (int32 Ring = 0; Ring < 13; ++Ring)
	{
		const int32 Many = Ring == 0 ? 1 : Ring * 7;
		for (int32 i = 0; i < Many; ++i)
		{
			const float A = UE_TWO_PI * i / Many + Ring * 0.37f;
			const FVector Point = At + FVector(FMath::Cos(A), FMath::Sin(A), 0.0f) * (Ring * Far);
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByObjectType(Hit, Point + FVector(0, 0, 130), Point - FVector(0, 0, 260), What, Params) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.8)
			{
				continue;
			}
			if (!GetWorld()->OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0, 0, Half.Z + 22.0), Turn, What, Box, Params))
			{
				if (Ring * Far > 260.0f)
				{
					UE_LOG(LogTemp, Display, TEXT("BirKun: place %s moved by %.0f to %s"), *At.ToCompactString(), Ring * Far, *Hit.ImpactPoint.ToCompactString());
				}
				return Hit.ImpactPoint;
			}
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("BirKun: no free place near %s, task %d"), *At.ToCompactString(), this->Step);
	return Ground(At);
}

bool ABKTale::Reached(const FVector& At, float Near, float High) const
{
	for (const ABKHero* It : ABKDirector::Get(this)->GetHeroes())
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying() && FVector::Dist2D(It->GetActorLocation(), At) < Near && FMath::Abs(It->GetActorLocation().Z - At.Z) < High)
		{
			return true;
		}
	}
	return false;
}

ABKHero* ABKTale::Anyone() const
{
	for (ABKHero* It : ABKDirector::Get(this)->GetHeroes())
	{
		if (IsValid(It) && It->IsUp() && !It->IsFlying())
		{
			return It;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- one after another

void ABKTale::Start(int32 InStep, bool bPlace)
{
	Step = FMath::Clamp(InStep, FBKTask::Mall, FBKTask::All().Num() - 1);
	Begin(bPlace);
}

void ABKTale::Jump(int32 To)
{
	Clean(true);
	Start(To, true);
}

FVector ABKTale::Restart()
{
	const FBKTask* T = GetTask();
	for (const TWeakObjectPtr<ABKSpot>& It : Spots)
	{
		if (It.IsValid())
		{
			It->Destroy();
		}
	}
	Led.Reset();
	Begin(false);
	return T ? T->Home : GetActorLocation();
}

void ABKTale::Clean(bool bAll)
{
	for (const TWeakObjectPtr<ABKSpot>& It : Spots)
	{
		if (It.IsValid() && (bAll || It->bMan || !It->IsDone() || FVector::Dist2D(It->GetActorLocation(), GetTask() ? GetTask()->At : FVector::ZeroVector) > 9000.0))
		{
			It->Destroy();
		}
	}
	Spots.Reset();
	if (bAll)
	{
		const TArray<ABKSoldier*> Men = Troops;
		for (ABKSoldier* It : Men)
		{
			if (IsValid(It))
			{
				It->Destroy();
			}
		}
		Troops.Reset();
		for (AActor* It : Props)
		{
			if (IsValid(It))
			{
				It->Destroy();
			}
		}
		Props.Reset();
		if (IsValid(Wagon))
		{
			Wagon->Destroy();
		}
		Wagon = nullptr;
	}
	Wait.Reset();
	Herds.Reset();
}

void ABKTale::Begin(bool bPlace)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	if (!Director || !T)
	{
		return;
	}
	Clean(false);
	const double Now = GetWorld()->GetTimeSeconds();
	BeganAt = Now;
	EndAt = NextWave = NextHerd = InsideAt = 0.0;
	Count = Killed = 0;
	Left = T->Seconds;
	bDone = bFlag = bTold = false;
	Caller.Reset();
	Director->Countdown = -1;
	Director->HordeLeft = 0;
	if (bPlace)
	{
		if (Step == FBKTask::Mall || Step == FBKTask::Mall + 1)
		{
			for (ABKHero* It : Director->GetHeroes())
			{
				if (IsValid(It))
				{
					It->Strip();		// the guns are in the patrol car
				}
			}
		}
		int32 i = 0;
		auto Spot = [&]() { const FVector At = Free(T->Home + FRotator(0.0f, T->HomeYaw, 0.0f).RotateVector(FVector(-130.0f * (i / 3) - (i % 3 ? 90.0f : 0.0f), 115.0f * (i % 3 == 0 ? 0 : i % 3 == 1 ? 1 : -1), 0.0f)), FVector(38, 38, 84)) + FVector(0, 0, 110); ++i; return At; };
		for (ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It) && !It->IsFlying())
			{
				if (It->GetCar())
				{
					It->GetCar()->Leave(It);
				}
				It->Place(Spot(), T->HomeYaw);
			}
		}
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->Raise();
				It->SetActorLocation(Spot(), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
	if (T->Number == 1)
	{
		for (ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It) && It->IsUp())
			{
				It->Heal(1000.0f);
			}
		}
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->Heal(1000.0f);
			}
		}
		Director->Announce(FString::Printf(TEXT("Глава %d. %s"), T->Chapter, *FBKTask::Chapter_(T->Chapter)), 6.0f);
	}
	else
	{
		Director->Announce(FString::Printf(TEXT("%d.%d  %s"), T->Chapter, T->Number, *T->Title), 4.0f);
	}
	Director->Speak(FString::Printf(TEXT("Глава %d.%d"), T->Chapter, T->Number));
	Director->NextHorde = FMath::Max(Director->NextHorde, Now + 45.0);
	if (Director->Save)
	{
		Director->Save->Step = Step;
		Director->Save->Best = FMath::Max(Director->Save->Best, Step);
		Director->Save->Write();
	}
	Spawn();
	Aim();
	ForceNetUpdate();
	UE_LOG(LogTemp, Display, TEXT("BirKun: task %d.%d %s"), T->Chapter, T->Number, *T->Title);
}

void ABKTale::Spawn()
{
	const FBKTask* T = GetTask();
	ABKDirector* Director = ABKDirector::Get(this);
	const bool bThings = T->Kind == EBKTask::Take || T->Kind == EBKTask::Use || T->Kind == EBKTask::Plant || T->Kind == EBKTask::Talk;
	for (int32 i = 0; bThings && i < T->Spots.Num(); ++i)
	{
		const FBKTask::FSpot& It = T->Spots[i];
		const bool bMan = T->Kind == EBKTask::Talk;
		UStaticMesh* Shape = !bMan && It.Model.Len() > 1 ? BKAsset::Mesh(It.Model[0] == TEXT('/') ? It.Model : TEXT("/Game/Birkun/Army/SM_AR_") + It.Model) : nullptr;
		const FVector Half = Shape ? FVector(Shape->GetBounds().BoxExtent) : FVector(30, 30, 80);
		const FTransform At(FRotator(0.0f, It.Yaw, 0.0f), bMan ? Ground(It.At) : Free(It.At, Half, It.Yaw));
		if (ABKSpot* New = GetWorld()->SpawnActor<ABKSpot>(ABKSpot::StaticClass(), At))
		{
			New->Index = i;
			New->bMan = bMan;
			New->Setup(It.Text, bMan ? FString() : It.Model, It.Seconds, T->Kind == EBKTask::Take);
			Spots.Add(New);
		}
	}

	for (const FBKTask::FSpot& It : T->Decor)
	{
		bool bHere = false;
		for (const AActor* Old : Props)
		{
			const ABKSpot* Thing = Cast<ABKSpot>(Old);
			bHere |= IsValid(Thing) && Thing->GetModel() == It.Model && FVector::Dist2D(Thing->Meant, It.At) < 200.0;
		}
		UStaticMesh* Shape = bHere ? nullptr : BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_") + It.Model);
		if (!Shape)
		{
			continue;
		}
		const FTransform At(FRotator(0.0f, It.Yaw, 0.0f), Free(It.At, FVector(Shape->GetBounds().BoxExtent) * 0.9, It.Yaw));
		if (ABKSpot* New = GetWorld()->SpawnActor<ABKSpot>(ABKSpot::StaticClass(), At))
		{
			New->Setup(FString(), It.Model, 0.0f, false);
			New->Still();
			New->Meant = It.At;
			Props.Add(New);
		}
	}

	// the army: those who are already here take new places
	TArray<ABKSoldier*> Ready;
	for (ABKSoldier* It : Troops)
	{
		if (IsValid(It) && !It->IsDown())
		{
			Ready.Add(It);
		}
	}
	const ABKHero* Hero = Anyone();
	TArray<ACharacter*> Mates;
	for (ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It))
		{
			Mates.Add(It);
		}
	}
	for (ABKSoldier* It : Troops)
	{
		if (IsValid(It))
		{
			Mates.Add(It);
		}
	}
	for (int32 i = 0; i < T->Men.Num(); ++i)
	{
		const FBKTask::FMan& Man = T->Men[i];
		ABKSoldier* Who = nullptr;
		for (ABKSoldier* It : Ready)
		{
			if (It->GetKind() == Man.Kind && FVector::Dist(It->GetActorLocation(), Man.Mode == 1 && Hero ? Hero->GetActorLocation() : Man.At) < 7000.0)
			{
				Who = It;
				break;
			}
		}
		if (Who)
		{
			Ready.Remove(Who);
		}
		else
		{
			const FTransform At(FRotator(0.0f, Man.Yaw, 0.0f), Free(Man.Mode == 1 && Hero ? Hero->GetActorLocation() - Hero->GetActorForwardVector() * 400.0 - FVector(0, 0, 90) : Man.At, FVector(36, 36, 84)) + FVector(0, 0, 97));
			Who = GetWorld()->SpawnActorDeferred<ABKSoldier>(ABKSoldier::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			if (!Who)
			{
				continue;
			}
			Who->Enlist_(Man.Kind, Man.Mode, Man.At, Man.Yaw, Step * 31 + i * 7 + 3);
			Who->FinishSpawning(At);
			if (!Who->GetController())
			{
				Who->SpawnDefaultController();
			}
			for (ACharacter* It : Mates)
			{
				Who->MoveIgnoreActorAdd(It);
				It->MoveIgnoreActorAdd(Who);
			}
			Mates.Add(Who);
		}
		Who->Order(Man.Mode, Man.At);
		Who->Step = Step;
		// places in the line: shields first
		static const FVector Line[8] = { FVector(330, -130, 0), FVector(330, 130, 0), FVector(-180, -240, 0), FVector(-180, 240, 0), FVector(-340, 0, 0), FVector(300, 0, 0), FVector(-120, 420, 0), FVector(-120, -420, 0) };
		static const FVector Round[8] = { FVector(480, -260, 0), FVector(480, 260, 0), FVector(0, -330, 0), FVector(0, 330, 0), FVector(-420, -210, 0), FVector(-420, 210, 0), FVector(260, -340, 0), FVector(260, 340, 0) };
		Who->Place_ = Man.Mode == 2 ? Round[i % 8] : Line[i % 8];
	}
	// the others stay where they are as guards
	for (ABKSoldier* It : Ready)
	{
		if (It->GetMode() != 0)
		{
			It->Order(0, It->GetActorLocation());
		}
	}

	for (int32 i = 0; i < T->People.Num(); ++i)
	{
		const FBKTask::FPerson& Man = T->People[i];
		ABKCivil* Same = nullptr;
		for (AActor* It : Props)
		{
			ABKCivil* Old = Cast<ABKCivil>(It);
			Same = IsValid(Old) && Man.Seed && Old->GetSeed() == Man.Seed ? Old : Same;
		}
		if (Same)
		{
			if (Man.Mood == 5)
			{
				Same->Settle(3);
				Same->TeleportTo(Free(Man.At, FVector(34, 34, 84)) + FVector(0, 0, 96), FRotator(0.0f, Man.Yaw, 0.0f));
				Led.Add(Same);
			}
			continue;
		}
		const FTransform At(FRotator(0.0f, Man.Yaw, 0.0f), Free(Man.At, FVector(34, 34, 84)) + FVector(0, 0, Man.Mood == 2 || Man.Mood == 4 ? 70 : 96));
		if (ABKCivil* New = GetWorld()->SpawnActorDeferred<ABKCivil>(ABKCivil::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
		{
			New->bKept = true;
			New->Setup(Man.Seed ? Man.Seed : 7000 + Step * 13 + i);
			New->FinishSpawning(At);
			if (!New->GetController())
			{
				New->SpawnDefaultController();
			}
			New->Settle(Man.Mood == 5 ? 3 : Man.Mood);
			Props.Add(New);
			if (Man.Mood == 5)
			{
				Led.Add(New);
			}
			if (Man.Mood == 4)
			{
				ABKFx::Pool(GetWorld(), At.GetLocation() - FVector(0, 0, 50), 60.0f, 600.0f);
			}
		}
	}

	for (const FBKTask::FWheels& It : T->Cars)
	{
		bool bHere = false;
		for (TActorIterator<ABKCar> Car(GetWorld()); Car; ++Car)
		{
			bHere |= FVector::Dist2D(Car->GetActorLocation(), It.At) < 900.0;
		}
		if (!bHere)
		{
			const FTransform At(FRotator(0.0f, It.Yaw, 0.0f), Ground(It.At) + FVector(0, 0, 10));
			if (ABKCar* New = GetWorld()->SpawnActorDeferred<ABKCar>(ABKCar::StaticClass(), At))
			{
				New->Body = It.Body;
				New->Paint = 3;
				New->FinishSpawning(At);
			}
		}
	}
	if (T->Kind == EBKTask::Convoy && T->Road.Num() > 1)
	{
		if (IsValid(Wagon))
		{
			Wagon->Destroy();
		}
		const FTransform At((T->Road[1] - T->Road[0]).Rotation(), T->Road[0]);
		Wagon = GetWorld()->SpawnActor<ABKWagon>(ABKWagon::StaticClass(), At);
		Wagon->Go(T->Road);
		for (ABKSoldier* It : Troops)
		{
			if (IsValid(It) && It->GetMode() == 2)
			{
				It->Wagon = Wagon;
			}
		}
	}
	if (Step == FBKTask::Mall || Step == FBKTask::Mall + 1)
	{
		if (!bGuns)
		{
			bGuns = true;
			Director->LayGuns(FBKTask::All()[FBKTask::Mall].Home);
		}
	}
	Wait = T->Packs;
	if (T->bGuns)
	{
		if (ABKHeli* Heli = GetWorld()->SpawnActor<ABKHeli>())
		{
			Heli->Go(2, T->At, FMath::Max(40.0f, T->Seconds * 0.8f));
		}
	}
}

/** What the players see as their goal */
void ABKTale::Aim()
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	FString Goal = T->Goal;
	FVector At = T->At;
	switch (T->Kind)
	{
	case EBKTask::Take: case EBKTask::Use: case EBKTask::Plant: case EBKTask::Talk:
	{
		double Least = 1.0e12;
		const ABKHero* Hero = Anyone();
		for (const TWeakObjectPtr<ABKSpot>& It : Spots)
		{
			const double Far = It.IsValid() && !It->IsDone() && Hero ? FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) : 1.0e12;
			if (Far < Least)
			{
				Least = Far;
				At = It->GetActorLocation();
			}
		}
		if (T->Need > 1)
		{
			Goal += FString::Printf(TEXT(" (%d из %d)"), Count, T->Need);
		}
		break;
	}
	case EBKTask::Kill: case EBKTask::Boss:
		if (bFlag)
		{
			Goal += FString::Printf(TEXT(". Осталось %d"), FMath::Max(0, Count));
		}
		break;
	case EBKTask::Ride:
	{
		const ABKHero* Hero = Anyone();
		if (Hero && T->Spots.Num() && FVector::Dist(Hero->GetActorLocation(), T->At) > 6000.0)
		{
			bool bIn = false;
			for (TActorIterator<ABKTrain> It(GetWorld()); It; ++It)
			{
				bIn |= It->HasInside(Hero->GetActorLocation() - FVector(0, 0, 90));
			}
			if (!bIn)
			{
				Goal = T->Spots[0].Text;
				At = T->Spots[0].At;
			}
		}
		break;
	}
	case EBKTask::Drive:
	{
		const ABKHero* Hero = Anyone();
		if (Hero && !Hero->GetCar() && FVector::Dist2D(Hero->GetActorLocation(), T->At) > 16000.0)
		{
			double Least = 9000.0;
			for (TActorIterator<ABKCar> It(GetWorld()); It; ++It)
			{
				const double Far = FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation());
				if (Far < Least && It->GetHealth() > 0.1f)
				{
					Least = Far;
					At = It->GetActorLocation();
					Goal = TEXT("Сядьте в машину");
				}
			}
		}
		break;
	}
	case EBKTask::Lead:
		for (const TWeakObjectPtr<ABKCivil>& It : Led)
		{
			if (It.IsValid() && It->GetMood() == 3)
			{
				At = It->GetActorLocation();
				Goal = T->Who.IsEmpty() ? FString(TEXT("Найдите людей")) : T->Who;
				break;
			}
		}
		break;
	case EBKTask::Convoy:
		if (IsValid(Wagon))
		{
			At = Wagon->GetActorLocation();
			Goal += FString::Printf(TEXT(": %d%%"), FMath::RoundToInt(Wagon->GetPart() * 100.0f));
		}
		break;
	case EBKTask::Phone: case EBKTask::Call: case EBKTask::Answer: case EBKTask::Arm:
		At = T->Kind == EBKTask::Arm && T->Spots.Num() ? T->Spots[0].At : FVector::ZeroVector;
		break;
	default:
		break;
	}
	Director->Objective = Goal;
	Director->ObjectiveLocation = At;
}

void ABKTale::Finish()
{
	if (bDone)
	{
		return;
	}
	bDone = true;
	const FBKTask* T = GetTask();
	ABKDirector* Director = ABKDirector::Get(this);
	EndAt = GetWorld()->GetTimeSeconds() + 1.6;
	Director->Countdown = -1;
	Director->Speak(FString::Printf(TEXT("Глава %d.%d конец"), T->Chapter, T->Number));
	if (const ABKHero* Hero = Anyone())
	{
		Director->MulticastSound(TEXT("TaskDone"), Hero->GetActorLocation(), 0.8f, 1.0f, 30000.0f);
	}
	if (T->Kind == EBKTask::Take && T->Spots.Num() && T->Spots[0].Model == TEXT("Supply"))
	{
		// what the helicopter has brought
		static const EBKItem Gifts[] = { EBKItem::Carbine, EBKItem::Assault, EBKItem::Rifle, EBKItem::Medkit, EBKItem::Medkit, EBKItem::Grenade, EBKItem::Grenade, EBKItem::Ammo, EBKItem::Ammo, EBKItem::Launcher };
		for (int32 i = 0; i < UE_ARRAY_COUNT(Gifts); ++i)
		{
			const float A = UE_TWO_PI * i / UE_ARRAY_COUNT(Gifts);
			ABKPickup::Lay(GetWorld(), Gifts[i], ABKDirector::Get(this)->ObjectiveLocation + FVector(FMath::Cos(A) * 190.0f, FMath::Sin(A) * 190.0f, 160.0f), 36.0f * i, 320.0f);
		}
	}
	if (T->bFlight)
	{
		if (ABKHeli* Heli = GetWorld()->SpawnActor<ABKHeli>())
		{
			Heli->Go(1, T->At, 9.0f);
		}
	}
	for (const TWeakObjectPtr<ABKCivil>& It : Led)
	{
		if (It.IsValid() && It->GetMood() == 5)
		{
			It->Settle(3);
		}
	}
	Led.Reset();
}

// ---------------------------------------------------------------- what comes from the players

void ABKTale::OnSpot(ABKSpot* Spot, ABKHero* Who)
{
	const FBKTask* T = GetTask();
	if (bDone || !T || !Spots.Contains(Spot))
	{
		return;
	}
	++Count;
	BKAsset::Play(this, TEXT("Equip"), Spot->GetActorLocation(), 0.7f);
	if (T->Kind == EBKTask::Talk)
	{
		Finish();
		return;
	}
	if (Count < T->Need)
	{
		ABKDirector::Get(this)->Speak(FString::Printf(TEXT("Глава %d.%d шаг %d"), T->Chapter, T->Number, Count));
		return;
	}
	if (T->Kind == EBKTask::Plant)
	{
		Left = 12.0f;
		bFlag = true;
		ABKDirector::Get(this)->Speak(FString::Printf(TEXT("Глава %d.%d шаг %d"), T->Chapter, T->Number, Count));
		return;
	}
	Finish();
}

void ABKTale::OnPhone(ABKHero* Who)
{
	const FBKTask* T = GetTask();
	if (T && T->Kind == EBKTask::Phone && GetWorld()->GetTimeSeconds() > BeganAt + 1.0)
	{
		Finish();
	}
}

void ABKTale::OnCall(ABKHero* Who, const FString& Name)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	if (!T || !Director)
	{
		return;
	}
	if (T->Kind == EBKTask::Call && T->Who == Name && !bDone)
	{
		Finish();
		return;
	}
	// anybody can be called at any time, people say what they know at this hour
	for (const FString& Part : { FString::Printf(TEXT("Звонок %s %d.%d"), *Name, T->Chapter, T->Number), FString::Printf(TEXT("Звонок %s %d"), *Name, T->Chapter), FString::Printf(TEXT("Звонок %s"), *Name) })
	{
		if (BKStory::Part(Part).Num())
		{
			Director->Speak(Part);
			return;
		}
	}
	Director->Speak(TEXT("Звонок нет связи"));
}

void ABKTale::OnAnswer(ABKHero* Who)
{
	const FBKTask* T = GetTask();
	if (T && !Caller.IsEmpty())
	{
		Caller.Reset();
		if (T->Kind == EBKTask::Answer)
		{
			Finish();
		}
	}
}

// ---------------------------------------------------------------- the dead of a task

/** Those who have to be met in this place */
void ABKTale::Herd(double Now)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	for (int32 i = Herds.Num() - 1; i >= 0; --i)
	{
		ABKInfected* It = Herds[i].Get();
		if (!It)
		{
			// taken away because everybody was too far: comes again
			Herds.RemoveAtSwap(i);
			FBKTask::FPack& Again = Wait.AddDefaulted_GetRef();
			if (T->Packs.Num())
			{
				Again = T->Packs[i % T->Packs.Num()];
			}
			Again.Count = 1;
		}
		else if (It->IsDead())
		{
			Herds.RemoveAtSwap(i);
			++Killed;
		}
	}
	if (Now < NextHerd)
	{
		return;
	}
	NextHerd = Now + 0.2;
	for (int32 i = 0; i < Wait.Num(); ++i)
	{
		FBKTask::FPack& Pack = Wait[i];
		if (!Reached(Pack.At, 8500.0f, 2500.0f))
		{
			continue;
		}
		if (Director->Infected.Num() >= Director->MaxAlive - 4)
		{
			// the place is taken by somebody far away who does nothing here
			ABKInfected* Worst = nullptr;
			double Most = 2600.0;
			for (ABKInfected* It : Director->Infected)
			{
				const ABKHero* Hero = IsValid(It) && !Herds.Contains(It) ? BK::Closest(this, It->GetActorLocation()) : nullptr;
				const double Far = Hero ? FVector::Dist(Hero->GetActorLocation(), It->GetActorLocation()) : 0.0;
				if (Far > Most)
				{
					Most = Far;
					Worst = It;
				}
			}
			if (!Worst)
			{
				return;
			}
			Director->Infected.Remove(Worst);
			Worst->Destroy();
		}
		const float Turn = FMath::FRandRange(0.0f, UE_TWO_PI), Out = Pack.Wide * FMath::Sqrt(FMath::FRand());
		const FVector At = Ground(Pack.At + FVector(FMath::Cos(Turn) * Out, FMath::Sin(Turn) * Out, 0.0f));
		if (FMath::Abs(At.Z - Pack.At.Z) < 260.0)
		{
			if (ABKInfected* New = Director->Put(static_cast<EBKInfectedType>(FMath::Min<int32>(Pack.Type, 2)), Pack.bHunting, At))
			{
				if (T->Kind == EBKTask::Boss && Pack.Type == 2)
				{
					New->Giant();
				}
				Herds.Add(New);
				if (--Pack.Count <= 0)
				{
					Wait.RemoveAt(i);
				}
			}
		}
		return;
	}
}

/** They come in waves while the team holds the place */
void ABKTale::Waves(double Now)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	if (T->Wave > 0.0f && Now >= NextWave)
	{
		NextWave = Now + T->Wave;
		Director->HordeLeft = FMath::Max(Director->HordeLeft, T->Crowd + 2 * (Director->GetHeroes().Num() - 1));
	}
}

// ---------------------------------------------------------------- five times a second

void ABKTale::Work(double Now)
{
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = GetTask();
	if (!Director || !T || bOver)
	{
		return;
	}
	const float Beat = 0.2f;
	if (Now > NextClean)
	{
		NextClean = Now + 3.0;
		const TArray<ABKSoldier*> Men = Troops;
		for (ABKSoldier* It : Men)
		{
			if (IsValid(It) && It->Step < Step && !Reached(It->GetActorLocation(), 15000.0f, 1.0e6f))
			{
				It->Destroy();
			}
		}
		for (int32 i = Props.Num() - 1; i >= 0; --i)
		{
			if (!IsValid(Props[i]))
			{
				Props.RemoveAtSwap(i);
			}
			else if (!Led.Contains(Cast<ABKCivil>(Props[i])) && !Reached(Props[i]->GetActorLocation(), 17000.0f, 1.0e6f) && !(T->At - Props[i]->GetActorLocation()).IsNearlyZero(9000.0))
			{
				Props[i]->Destroy();
				Props.RemoveAtSwap(i);
			}
		}
	}
	if (bDone)
	{
		if (Now > EndAt && (Director->Lines.IsEmpty() || Now > EndAt + 13.0))
		{
			if (Step + 1 >= FBKTask::All().Num())
			{
				bOver = true;
				Director->bVictory = true;
				Director->Objective = FString();
				Director->EndingAt = GetWorld()->GetRealTimeSeconds() + 6.0;
				Director->Save->Step = FBKTask::Mall;
				Director->Save->Write();
				return;
			}
			++Step;
			Begin(false);
		}
		return;
	}
	Aim();
	Herd(Now);

	switch (T->Kind)
	{
	case EBKTask::Go:
	case EBKTask::Drive:
		if (Reached(T->At, T->Near))
		{
			Finish();
		}
		break;
	case EBKTask::Ride:
		if (Reached(T->At, T->Near, 350.0f))
		{
			Finish();
		}
		break;
	case EBKTask::Phone:
		if (Now > BeganAt + 45.0)
		{
			Finish();		// nobody has to look for a key for ever
		}
		break;
	case EBKTask::Arm:
		for (const ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It) && It->GetShown() < FBKGun::Num && Now > BeganAt + 3.0)
			{
				Finish();
				break;
			}
		}
		break;
	case EBKTask::Answer:
		if (Caller.IsEmpty() && Now > BeganAt + 2.5)
		{
			Caller = T->Who;
			ForceNetUpdate();
		}
		if (Now > BeganAt + 70.0)
		{
			OnAnswer(nullptr);
		}
		break;
	case EBKTask::Take:
	case EBKTask::Use:
		if (T->Seconds > 0.0f)
		{
			Left -= Beat;
			Director->Countdown = FMath::Max(0, FMath::CeilToInt32(Left));
			if (Left <= 0.0f)
			{
				Director->Announce(TEXT("Не успели. Ещё раз"), 4.0f);
				Director->TeamReturn();
				return;
			}
		}
		Waves(Now);
		break;
	case EBKTask::Plant:
		if (bFlag)
		{
			Left -= Beat;
			Director->Countdown = FMath::Max(0, FMath::CeilToInt32(Left));
			if (Left <= 0.0f)
			{
				for (const TWeakObjectPtr<ABKSpot>& It : Spots)
				{
					if (It.IsValid())
					{
						ABKGrenade::Explode(GetWorld(), It->GetActorLocation() + FVector(0, 0, 60), this, 1100.0f, 420.0f);
						It->Destroy();
					}
				}
				Spots.Reset();
				for (AActor* It : Props)
				{
					const ABKSpot* Wall = Cast<ABKSpot>(It);
					if (IsValid(Wall) && Wall->GetModel() == TEXT("Barricade") && FVector::Dist2D(Wall->GetActorLocation(), T->At) < 2500.0)
					{
						It->Destroy();
					}
				}
				Finish();
				return;
			}
		}
		Waves(Now);
		break;
	case EBKTask::Kill:
	case EBKTask::Boss:
	{
		int32 Rest = Herds.Num();
		for (const FBKTask::FPack& It : Wait)
		{
			Rest += It.Count;
		}
		bFlag = bFlag || Reached(T->At, 6000.0f, 2500.0f);
		Count = Rest;
		if (T->Kind == EBKTask::Boss)
		{
			Waves(Now);
		}
		if (Rest == 0 && Now > BeganAt + 2.0)
		{
			Finish();
		}
		break;
	}
	case EBKTask::Hold:
	{
		const bool bIn = Reached(T->At, bFlag ? T->Near * 1.5f : T->Near);
		if (bIn && !bFlag)
		{
			bFlag = true;
			Director->Speak(FString::Printf(TEXT("Глава %d.%d шаг 1"), T->Chapter, T->Number));
			NextWave = Now + 2.0;
		}
		if (bFlag)
		{
			Waves(Now);
			if (bIn)
			{
				Left -= Beat;
				Director->Countdown = FMath::Max(0, FMath::CeilToInt32(Left));
				if (!bTold && Left < T->Seconds * 0.45f)
				{
					bTold = true;
					Director->Speak(FString::Printf(TEXT("Глава %d.%d шаг 2"), T->Chapter, T->Number));
				}
			}
			else
			{
				Director->Countdown = -1;
				Director->Objective = TEXT("Вернитесь, место нельзя оставлять");
			}
			if (Left <= 0.0f)
			{
				Finish();
			}
		}
		break;
	}
	case EBKTask::Lead:
	{
		int32 Here = 0, All = 0;
		for (const TWeakObjectPtr<ABKCivil>& It : Led)
		{
			if (!It.IsValid())
			{
				continue;
			}
			++All;
			if (It->GetMood() == 3 && Reached(It->GetActorLocation(), 520.0f))
			{
				It->Settle(5);
				++Count;
				if (Count == Led.Num())
				{
					Director->Speak(FString::Printf(TEXT("Глава %d.%d шаг 1"), T->Chapter, T->Number));
				}
			}
			Here += It->GetMood() == 5 && FVector::Dist2D(It->GetActorLocation(), T->At) < T->Near ? 1 : 0;
		}
		if (All == 0 || (Here >= FMath::Min(T->Need, All) && Reached(T->At, T->Near * 1.3f)))
		{
			Finish();
		}
		Waves(Now);
		break;
	}
	case EBKTask::Convoy:
		Waves(Now);
		if (!IsValid(Wagon) || Wagon->GetPart() >= 0.999f)
		{
			Finish();
		}
		break;
	case EBKTask::Board:
	{
		if (Now > NextWave)
		{
			// the driver brings the train by himself, and again when somebody was late
			NextWave = Now + 12.0;
			ABKHero* Hero = Anyone();
			for (TActorIterator<ABKCall> It(GetWorld()); It && Hero; ++It)
			{
				if (It->Line == 3 && FVector::Dist(It->GetActorLocation(), T->At) < 20000.0)
				{
					It->Use(Hero);
					break;
				}
			}
		}
		bool bAway = false;
		for (TActorIterator<ABKTrain> It(GetWorld()); It; ++It)
		{
			for (const ABKHero* Hero : Director->GetHeroes())
			{
				bAway |= It->GetTrip().Line == 3 && !It->IsOpen() && IsValid(Hero) && It->HasInside(Hero->GetActorLocation() - FVector(0, 0, 90));
			}
		}
		if (!bAway)
		{
			InsideAt = Now;
		}
		else if (Now > InsideAt + 6.0)
		{
			Finish();
		}
		break;
	}
	default:
		break;
	}
}

// ---------------------------------------------------------------- the navigator

namespace BKWay
{
	static TArray<FVector2f> Nodes;
	static TArray<int32> First, Other;		// edges of every node, one after another
	static TArray<uint8> Sort;
	static TMap<FIntPoint, TArray<int32>> Cells;
	static bool bLoaded = false;
	constexpr double Wide = 12000.0;

	static void Load()
	{
		bLoaded = true;
		TArray<uint8> File;
		if (!FFileHelper::LoadFileToArray(File, *(FPaths::ProjectContentDir() / TEXT("Text/roads.bin"))) || File.Num() < 16)
		{
			return;
		}
		int32 Size = 0;
		FMemory::Memcpy(&Size, File.GetData(), 4);
		if (Size < 16 || Size > 64000000)
		{
			return;
		}
		TArray<uint8> Raw;
		Raw.SetNumUninitialized(Size);
		if (!FCompression::UncompressMemory(NAME_Zlib, Raw.GetData(), Size, File.GetData() + 4, File.Num() - 4))
		{
			return;
		}
		const uint8* At = Raw.GetData();
		int32 N = 0, E = 0;
		FMemory::Memcpy(&N, At, 4);
		FMemory::Memcpy(&E, At + 4, 4);
		At += 8;
		Nodes.SetNumUninitialized(N);
		for (int32 i = 0; i < N; ++i, At += 4)
		{
			int16 P[2];
			FMemory::Memcpy(P, At, 4);
			Nodes[i] = FVector2f(P[0] * 25.0f, -P[1] * 25.0f);
			Cells.FindOrAdd(FIntPoint(FMath::FloorToInt32(Nodes[i].X / Wide), FMath::FloorToInt32(Nodes[i].Y / Wide))).Add(i);
		}
		TArray<FIntPoint> Pairs;
		Pairs.SetNumUninitialized(E);
		First.Init(0, N + 1);
		for (int32 i = 0; i < E; ++i, At += 8)
		{
			FMemory::Memcpy(&Pairs[i], At, 8);
			++First[Pairs[i].X + 1];
			++First[Pairs[i].Y + 1];
		}
		for (int32 i = 0; i < N; ++i)
		{
			First[i + 1] += First[i];
		}
		TArray<int32> Next = First;
		Other.SetNumUninitialized(E * 2);
		Sort.SetNumUninitialized(E * 2);
		for (int32 i = 0; i < E; ++i)
		{
			const int32 A = Next[Pairs[i].X]++, B = Next[Pairs[i].Y]++;
			Other[A] = Pairs[i].Y;
			Other[B] = Pairs[i].X;
			Sort[A] = Sort[B] = At[i];
		}
	}

	static int32 Near(const FVector2D& P)
	{
		int32 Best = INDEX_NONE;
		double Least = 1.0e18;
		const FIntPoint Mid(FMath::FloorToInt32(P.X / Wide), FMath::FloorToInt32(P.Y / Wide));
		for (int32 x = -2; x <= 2; ++x)
		{
			for (int32 y = -2; y <= 2; ++y)
			{
				if (const TArray<int32>* Cell = Cells.Find(Mid + FIntPoint(x, y)))
				{
					for (const int32 i : *Cell)
					{
						const double Far = FVector2D::DistSquared(FVector2D(Nodes[i]), P);
						if (Far < Least)
						{
							Least = Far;
							Best = i;
						}
					}
				}
			}
		}
		return Best;
	}

	bool Find(const FVector2D& From, const FVector2D& To, TArray<FVector2D>& Out)
	{
		Out.Reset();
		if (!bLoaded)
		{
			Load();
		}
		if (Nodes.IsEmpty() || FVector2D::Distance(From, To) < 1500.0)
		{
			Out = { From, To };
			return false;
		}
		const int32 A = Near(From), B = Near(To);
		if (A == INDEX_NONE || B == INDEX_NONE || A == B)
		{
			Out = { From, To };
			return false;
		}
		static TArray<float> Cost;
		static TArray<int32> Back;
		Cost.Init(1.0e12f, Nodes.Num());
		Back.Init(INDEX_NONE, Nodes.Num());
		struct FOpen { float Sum; int32 Id; bool operator<(const FOpen& Q) const { return Sum < Q.Sum; } };
		TArray<FOpen> Heap;
		Cost[A] = 0.0f;
		Heap.HeapPush({ FVector2f::Distance(Nodes[A], Nodes[B]), A });
		while (Heap.Num())
		{
			FOpen Top;
			Heap.HeapPop(Top, EAllowShrinking::No);
			if (Top.Id == B)
			{
				break;
			}
			if (Top.Sum > Cost[Top.Id] + FVector2f::Distance(Nodes[Top.Id], Nodes[B]) + 1.0f)
			{
				continue;
			}
			for (int32 i = First[Top.Id]; i < First[Top.Id + 1]; ++i)
			{
				const int32 Id = Other[i];
				const float New = Cost[Top.Id] + FVector2f::Distance(Nodes[Top.Id], Nodes[Id]) * (Sort[i] == 1 ? 1.0f : Sort[i] == 2 ? 1.25f : 1.15f);
				if (New < Cost[Id])
				{
					Cost[Id] = New;
					Back[Id] = Top.Id;
					Heap.HeapPush({ New + FVector2f::Distance(Nodes[Id], Nodes[B]), Id });
				}
			}
		}
		if (Back[B] == INDEX_NONE)
		{
			Out = { From, To };
			return false;
		}
		Out.Add(To);
		for (int32 i = B; i != INDEX_NONE; i = Back[i])
		{
			Out.Add(FVector2D(Nodes[i]));
		}
		Out.Add(From);
		Algo::Reverse(Out);
		// the nearest crossing may be behind the back
		if (Out.Num() > 3 && FVector2D::DotProduct((Out[1] - Out[0]).GetSafeNormal(), (Out[2] - Out[1]).GetSafeNormal()) < -0.3)
		{
			Out.RemoveAt(1);
		}
		return true;
	}
}
