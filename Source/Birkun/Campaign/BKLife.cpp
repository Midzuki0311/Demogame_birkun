// Bir kun: living people of the city, lifts and the owner's key

#include "BKLife.h"

#include "AIController.h"
#include "BKAnim.h"
#include "BKGuns.h"
#include "BKPeople.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "BKNet.h"
#include "BKEvening.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Net/UnrealNetwork.h"

bool BKOwner::MayFly()
{
	static const bool bMay = []()
	{
#if !UE_BUILD_SHIPPING
		return true;
#else
		FString Key;
		const FString File = FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA")) / TEXT("Birkun/owner.key");
		if (!FFileHelper::LoadFileToString(Key, *File))
		{
			return false;
		}
		Key.TrimStartAndEndInline();
		const FTCHARToUTF8 Raw(*Key);
		uint8 Sum[20];
		FSHA1::HashBuffer(Raw.Get(), Raw.Length(), Sum);
		return BytesToHex(Sum, 20).ToLower() == TEXT("3b29a2fcb7beae824c20e96d764440d40b2d6544");
#endif
	}();
	return bMay;
}

// ---------------------------------------------------------------- A living man

ABKCivil::ABKCivil()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(32.0f, 92.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);		// a running crowd is not a wall
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -92.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 420.0f, 0.0f);
	Move->bRequestedMoveUseAcceleration = true;
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 160.0f;
	Move->MaxWalkSpeed = 460.0f;
	Move->MaxAcceleration = 1300.0f;
	Move->BrakingDecelerationWalking = 900.0f;
	Move->MaxStepHeight = 48.0f;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bReplicates = true;
	SetNetUpdateFrequency(15.0f);
	SetMinNetUpdateFrequency(4.0f);
	SetNetCullDistanceSquared(FMath::Square(12000.0f));
}

void ABKCivil::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKCivil, Seed);
	DOREPLIFETIME(ABKCivil, bDead);
	DOREPLIFETIME(ABKCivil, bHides);
	DOREPLIFETIME(ABKCivil, Mood);
}

void ABKCivil::Settle(uint8 InMood)
{
	Mood = InMood;
	if (Mood == 2 || Mood == 4)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else if (GetCharacterMovement()->MovementMode == MOVE_None)
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	if (Mood == 0)
	{
		Pace = FMath::FRandRange(430.0f, 570.0f);
		Calm = GetWorld()->GetTimeSeconds() + FMath::FRandRange(9.0f, 20.0f);
		NextScream = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.2f, 4.0f);
		Goal = FVector::ZeroVector;
		NextThink = 0.0;
	}
	OnRep_Mood();
}

void ABKCivil::OnRep_Mood()
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = Mood == 2 || Mood == 4 ? EBKRig::Seat : EBKRig::Person;
		Body->Nod = Mood == 4 ? 16.0f : 0.0f;
	}
}

void ABKCivil::Doom(float Seconds)
{
	if (bDead)
	{
		return;
	}
	if (Mood == 2)
	{
		Settle(0);
	}
	bDead = true;
	RiseAt = GetWorld()->GetTimeSeconds() + Seconds;
	MulticastScream();
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	Fall();
	ForceNetUpdate();
}

void ABKCivil::Setup(int32 InSeed)
{
	Seed = InSeed ? InSeed : FMath::RandRange(1, MAX_int32 - 1);
	Pace = FMath::FRandRange(410.0f, 560.0f);
	Side = FMath::RandBool() ? 1.0f : -1.0f;
	OnRep_Seed();
}

void ABKCivil::BeginPlay()
{
	Super::BeginPlay();
	const double Now = GetWorld()->GetTimeSeconds();
	NextThink = Now + FMath::FRandRange(0.0f, 0.4f);
	NextScream = Now + FMath::FRandRange(0.5f, 5.0f);
	Calm = Now + FMath::FRandRange(6.0f, 16.0f);
	GetMesh()->bEnableUpdateRateOptimizations = true;
	if (Seed)
	{
		OnRep_Seed();
	}
}

void ABKCivil::OnRep_Seed()
{
	if (Seed == 0)
	{
		return;
	}
	// the same order of dice as the infected have: later he stands up with the same face
	FRandomStream Dice(Seed);
	Dice.FRandRange(430.0f, 560.0f);
	SetActorScale3D(FVector(Dice.FRandRange(0.94f, 1.04f)));
	const FBKLook Look = FBKLook::Random(Dice, false);
	bWoman = Look.bWoman;
	BKPeople::Dress(GetMesh(), Look);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		Body->Seed = 0.1f + 9.7f * FMath::Frac(Seed * 0.00017);
		Body->bCivil = true;
		Body->Stance = 0;
	}
	OnRep_Mood();
}

void ABKCivil::MulticastScream_Implementation()
{
	BKAsset::Play(this, bWoman ? TEXT("ScreamF") : TEXT("ScreamM"), GetActorLocation() + FVector(0, 0, 60), 0.75f, FMath::FRandRange(0.92f, 1.1f), 5200.0f);
}

void ABKCivil::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (bDead)
	{
		if (HasAuthority() && RiseAt > 0.0 && Now > RiseAt)
		{
			// one more of them
			RiseAt = 0.0;
			const FVector Hips = GetMesh()->GetBoneLocation(FName("pelvis"));
			FHitResult Floor;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BKRise), false, this);
			const FVector Spot = GetWorld()->LineTraceSingleByChannel(Floor, Hips + FVector(0, 0, 60), Hips - FVector(0, 0, 200), ECC_Visibility, Params) ? FVector(Floor.ImpactPoint) + FVector(0, 0, 96) : GetActorLocation();
			const FTransform At(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Spot);
			if (ABKInfected* New = GetWorld()->SpawnActorDeferred<ABKInfected>(ABKInfected::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
			{
				New->Turned(Seed);
				New->FinishSpawning(At);
				if (!New->GetController())
				{
					New->SpawnDefaultController();
				}
			}
			Destroy();
		}
		return;
	}
	const APlayerController* Me = GetWorld()->GetFirstPlayerController();
	const float Far = Me && Me->PlayerCameraManager ? static_cast<float>(FVector::Dist(Me->PlayerCameraManager->GetCameraLocation(), GetActorLocation())) : 0.0f;
	if ((Far > (bCheap ? 2300.0f : 2700.0f)) != bCheap)
	{
		bCheap = !bCheap;
		BKPeople::Cheap(GetMesh(), bCheap);
		GetMesh()->VisibilityBasedAnimTickOption = bCheap ? EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered : EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->bScared = bHides;
		Body->bCrouch = bHides;
	}
	if (Speed > 90.0f && Now > NextFoot && Far < 2600.0f)
	{
		NextFoot = Now + FMath::GetMappedRangeValueClamped(FVector2f(120.0f, 560.0f), FVector2f(0.6f, 0.32f), Speed);
		BKAsset::Play(this, FMath::RandBool() ? TEXT("StepA") : TEXT("StepB"), GetActorLocation() - FVector(0, 0, 85), 0.32f, FMath::FRandRange(0.92f, 1.15f), 1700.0f);
	}
	if (!HasAuthority())
	{
		return;
	}
	if (Now >= NextThink)
	{
		NextThink = Now + FMath::FRandRange(0.28f, 0.5f);
		if (bPuppet || Mood > 1)
		{
			if (Mood == 5)
			{
				Follow();
			}
			return;
		}
		Think();
		BK::Glide(this, Far > 1900.0f && !bOffRoad);
	}
	if (Mood == 5 && !Goal.IsZero())
	{
		BK::Steer(this, Goal, 240.0f + 40.0f * (Seed % 4), Side);
		return;
	}
	if (bOffRoad && !bHides && !Goal.IsZero())
	{
		if (Now >= NextStep)
		{
			NextStep = Now + 0.12;
			Step = BK::Around(this, Goal, 120.0f, Side);
			if (Step.IsZero())
			{
				Goal = FVector::ZeroVector;
			}
		}
		if (!Step.IsZero())
		{
			AddMovementInput(Step);
		}
		if (Speed > 40.0f)
		{
			StillAt = Now;
		}
		else if (Now > StillAt + 0.8)
		{
			StillAt = Now;
			Side = -Side;
			Goal = FVector::ZeroVector;
		}
	}
}

/** Goes after the nearest player */
void ABKCivil::Follow()
{
	const ABKHero* Hero = BK::Closest(this, GetActorLocation());
	if (!Hero)
	{
		Goal = FVector::ZeroVector;
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const double Far = FVector::Dist(Hero->GetActorLocation(), GetActorLocation());
	Goal = Hero->GetActorLocation();
	GetCharacterMovement()->MaxWalkSpeed = FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 900.0f), FVector2f(230.0f, 600.0f), static_cast<float>(Far));
	if (Far < 500.0 || GetVelocity().Size2D() > 60.0)
	{
		StillAt = Now;
	}
	else if (Now > StillAt + 2.5)
	{
		// lost: appears behind his back
		StillAt = Now;
		Side = -Side;
		if (Far > 1100.0 || Hero->GetMovementBase() == nullptr)
		{
			TeleportTo(Hero->GetActorLocation() - Hero->GetActorForwardVector() * 230.0 + FVector(0, 0, 20), GetActorRotation());
		}
	}
}

/** Away from all of them at once */
void ABKCivil::Think()
{
	const ABKDirector* Director = ABKDirector::Get(this);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Director || !AI)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const ABKEvening* Evening = ABKEvening::Get(this);
	if (Mood == 1)
	{
		// a walk past the shops: from one window to another, a little rest at each
		GetCharacterMovement()->MaxWalkSpeed = 95.0f + 60.0f * FMath::Frac(Seed * 0.0007);
		if (Goal.IsZero() && Now > RestUntil && Evening)
		{
			bOffRoad = true;
			StillAt = Now;
			if (!Evening->Stroll(GetActorLocation(), 400.0f, 1700.0f, Goal))
			{
				RestUntil = Now + 2.0;
			}
			RestUntil = FMath::Max(RestUntil, Now + FMath::FRandRange(5.0f, 15.0f));
		}
		return;
	}
	FVector Push = FVector::ZeroVector;
	float Least = 1.0e9f;
	for (const ABKInfected* It : Director->GetInfected())
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		const FVector Way = GetActorLocation() - It->GetActorLocation();
		const float Far = static_cast<float>(Way.Size());
		if (Far < 2200.0f)
		{
			Push += Way.GetSafeNormal2D() * FMath::Square(1.0f - Far / 2300.0f);
			Least = FMath::Min(Least, Far);
		}
	}
	const bool bDanger = Least < 1900.0f;
	if (bDanger)
	{
		Calm = Now + FMath::FRandRange(7.0f, 15.0f);
		if (Now > NextScream && Least < 1300.0f)
		{
			NextScream = Now + FMath::FRandRange(5.0f, 13.0f);
			MulticastScream();
		}
	}
	if (bHides)
	{
		if (Least < 700.0f)
		{
			bHides = false;		// found: runs again
			Goal = FVector::ZeroVector;
		}
		else
		{
			return;
		}
	}
	if (!bDanger && Now > Calm)
	{
		// far from them: sits down behind something or walks away quickly
		if (FMath::FRand() < 0.45f)
		{
			bHides = true;
			AI->StopMovement();
			Goal = FVector::ZeroVector;
			return;
		}
		Calm = Now + FMath::FRandRange(8.0f, 20.0f);
		Pace = FMath::FRandRange(150.0f, 230.0f);
	}
	else if (bDanger && Pace < 300.0f)
	{
		Pace = FMath::FRandRange(430.0f, 570.0f);
	}
	GetCharacterMovement()->MaxWalkSpeed = Pace;

	const bool bIdle = bOffRoad ? Goal.IsZero() : AI->GetMoveStatus() == EPathFollowingStatus::Idle;
	const bool bWrong = bDanger && Least < 900.0f && !Goal.IsZero() && FVector::DotProduct((Goal - GetActorLocation()).GetSafeNormal2D(), Push.GetSafeNormal2D()) < 0.1f;
	if (!bIdle && !bWrong)
	{
		return;
	}
	FVector Way = bDanger ? Push.GetSafeNormal2D() : GetActorForwardVector();
	if (Way.IsNearlyZero())
	{
		Way = FMath::VRand().GetSafeNormal2D();
	}
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	bOffRoad = !BK::OnNav(GetWorld(), GetActorLocation());
	FVector Shop;
	if (Evening && Evening->IsInside(GetActorLocation()) && Evening->Stroll(GetActorLocation(), 700.0f, 2600.0f, Shop, Way))
	{
		// under a roof: along the gallery, away from them
		bOffRoad = true;
		Goal = Shop;
		StillAt = Now;
		return;
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector To = GetActorLocation() + Way.RotateAngleAxis(FMath::FRandRange(-30.0f, 30.0f) * (1.0f + i * 0.7f), FVector::UpVector) * FMath::FRandRange(1300.0f, 2600.0f) * (1.0f - 0.1f * i);
		if (bOffRoad)
		{
			Goal = To;
			StillAt = Now;
			return;
		}
		FNavLocation Point;
		if (Nav && Nav->ProjectPointToNavigation(To, Point, FVector(400.0f, 400.0f, 300.0f)) && AI->MoveToLocation(Point.Location, 80.0f, false, true, true, false) != EPathFollowingRequestResult::Failed)
		{
			Goal = Point.Location;
			return;
		}
	}
	bHides = bDanger ? false : true;
}

float ABKCivil::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bDead || bKept || !DamageCauser || !DamageCauser->IsA<ABKInfected>())
	{
		return 0.0f;
	}
	HP -= Damage;
	bHides = false;
	MulticastScream();
	if (HP <= 0.0f)
	{
		bDead = true;
		RiseAt = GetWorld()->GetTimeSeconds() + FMath::FRandRange(6.0f, 14.0f);
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
		Fall();
		ForceNetUpdate();
	}
	return Damage;
}

void ABKCivil::OnRep_Dead()
{
	if (bDead)
	{
		Fall();
	}
}

void ABKCivil::Fall()
{
	if (bFell)
	{
		return;
	}
	bFell = true;
	Tags.Add(FName("Dead"));
	const FVector Moved = GetVelocity();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	SetReplicateMovement(false);
	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsLinearVelocity(Moved * 0.5f);
	ABKFx::Pool(GetWorld(), GetActorLocation() - FVector(0, 0, 60), FMath::FRandRange(50.0f, 85.0f), 90.0f);
}

// ---------------------------------------------------------------- Lift

ABKLift::ABKLift()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(8.0f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent->SetMobility(EComponentMobility::Movable);
	auto Make = [this](const TCHAR* Name, USceneComponent* Up)
	{
		UStaticMeshComponent* New = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		New->SetupAttachment(Up);
		New->SetMobility(EComponentMobility::Movable);
		New->SetCollisionProfileName(FName("BlockAllDynamic"));
		New->SetCanEverAffectNavigation(false);
		return New;
	};
	Cabin = Make(TEXT("Cabin"), RootComponent);
	DoorA = Make(TEXT("DoorA"), Cabin);
	DoorB = Make(TEXT("DoorB"), Cabin);
}

void ABKLift::BeginPlay()
{
	Super::BeginPlay();
	UStaticMesh* A = BKAsset::Mesh(TEXT("/Game/Birkun/Places/SM_LF_DoorA"));
	UStaticMesh* B = BKAsset::Mesh(TEXT("/Game/Birkun/Places/SM_LF_DoorB"));
	Cabin->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Places/SM_LF_Cabin")));
	DoorA->SetStaticMesh(A);
	DoorB->SetStaticMesh(B);
	for (int32 i = 0; i < Floors.Num() * 2; ++i)
	{
		UStaticMeshComponent* New = NewObject<UStaticMeshComponent>(this);
		New->SetupAttachment(RootComponent);
		New->SetMobility(EComponentMobility::Movable);
		New->SetCollisionProfileName(FName("BlockAllDynamic"));
		New->SetCanEverAffectNavigation(false);
		New->SetStaticMesh(i % 2 ? B : A);
		New->RegisterComponent();
		New->SetRelativeLocation(FVector(0, 12.0f, Floors[i / 2]));
		Gates.Add(New);
	}
}

void ABKLift::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKLift, Goal);
}

FVector ABKLift::GetUsePoint() const
{
	// the button is where the player is: inside the cabin or at the door of his floor
	const APawn* Me = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (Me && Has(Me->GetActorLocation()))
	{
		return Cabin->GetComponentTransform().TransformPosition(FVector(75.0f, 95.0f, 125.0f));
	}
	const int32 Near = Me ? FloorNear(Me->GetActorLocation()) : 0;
	return GetActorTransform().TransformPosition(FVector(150.0f, 175.0f, (Floors.IsValidIndex(Near) ? Floors[Near] : 0.0f) + 125.0f));
}

bool ABKLift::Has(const FVector& At) const
{
	const FVector In = Cabin->GetComponentTransform().InverseTransformPosition(At);
	return FMath::Abs(In.X) < 130.0f && FMath::Abs(In.Y) < 130.0f && In.Z > -30.0f && In.Z < 260.0f;
}

int32 ABKLift::FloorNear(const FVector& At) const
{
	const float Z = static_cast<float>(At.Z - GetActorLocation().Z) - 96.0f;
	int32 Best = 0;
	for (int32 i = 1; i < Floors.Num(); ++i)
	{
		if (FMath::Abs(Floors[i] - Z) < FMath::Abs(Floors[Best] - Z))
		{
			Best = i;
		}
	}
	return Best;
}

bool ABKLift::CanUse(const ABKHero* Hero) const
{
	return Floors.Num() > 1 && bCame && Hero;
}

FString ABKLift::GetPrompt(const ABKHero* Hero) const
{
	if (Hero && Has(Hero->GetActorLocation()))
	{
		const int32 Next = (Goal + 1) % Floors.Num();
		return FString::Printf(TEXT("[E] Ехать: %s"), Names.IsValidIndex(Next) ? *BKStory::Place(Names[Next]) : TEXT("другой этаж"));
	}
	return Hero && FloorNear(Hero->GetActorLocation()) == Goal ? FString(TEXT("Лифт здесь, заходите")) : FString(TEXT("[E] Вызвать лифт"));
}

void ABKLift::Use(ABKHero* Hero)
{
	if (!Hero || !bCame || Floors.Num() < 2)
	{
		return;
	}
	Goal = Has(Hero->GetActorLocation()) ? (Goal + 1) % Floors.Num() : FloorNear(Hero->GetActorLocation());
	if (Has(Hero->GetActorLocation()))
	{
		// the friends step in too
		int32 i = 0;
		if (const ABKDirector* Director = ABKDirector::Get(this))
		{
			for (ABKFriend* It : Director->GetFriends())
			{
				if (IsValid(It) && !It->IsRiding() && !It->IsDown() && !Has(It->GetActorLocation()) && FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) < 3500.0f)
				{
					It->SetActorLocation(Cabin->GetComponentTransform().TransformPosition(FVector(i % 2 ? 62.0f : -62.0f, i < 2 ? -62.0f : 0.0f, 100.0f)), false, nullptr, ETeleportType::TeleportPhysics);
					++i;
				}
			}
		}
	}
	ForceNetUpdate();
}

void ABKLift::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Floors.IsValidIndex(Goal))
	{
		return;
	}
	const float DT = FMath::Min(DeltaSeconds, 0.05f);
	const float Left = Floors[Goal] - High;
	bCame = FMath::Abs(Left) < 0.5f;
	const float Was = Open;
	if (!bCame)
	{
		Open = FMath::FInterpConstantTo(Open, 0.0f, DT, 0.9f);
		if (Open <= 0.0f)
		{
			// speeds up, slows down before the floor
			TArray<ACharacter*, TInlineAllocator<16>> Riders;
			for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
			{
				if (IsValid(*It) && !It->GetAttachParentActor() && It->GetCharacterMovement() && Has(It->GetActorLocation()) && (It->IsLocallyControlled() || (HasAuthority() && !It->IsPlayerControlled())))
				{
					Riders.Add(*It);
				}
			}
			const float From = High;
			const float Most = FMath::Min(Fast, FMath::Sqrt(2.0f * 260.0f * FMath::Abs(Left)) + 6.0f);
			Speed = FMath::Min(Speed + 260.0f * DT, Most);
			High += FMath::Clamp(Left, -Speed * DT, Speed * DT);
			if (FMath::Abs(Floors[Goal] - High) < 0.5f)
			{
				High = Floors[Goal];
				Speed = 0.0f;
				BKAsset::Play(this, TEXT("Chime"), Cabin->GetComponentLocation() + FVector(0, 0, 200), 0.5f, 1.25f, 1500.0f);
			}
			Cabin->SetRelativeLocation(FVector(0, 0, High));
			for (ACharacter* It : Riders)
			{
				It->SetActorLocation(It->GetActorLocation() + FVector(0, 0, High - From), false, nullptr, ETeleportType::TeleportPhysics);
				It->GetCharacterMovement()->SaveBaseLocation();
			}
		}
	}
	else
	{
		Open = FMath::FInterpConstantTo(Open, 1.0f, DT, 0.8f);
	}
	if (Was != Open)
	{
		DoorA->SetRelativeLocation(FVector(-58.0f * Open, 0, 0));
		DoorB->SetRelativeLocation(FVector(58.0f * Open, 0, 0));
		for (int32 i = 0; i < Gates.Num(); ++i)
		{
			const bool bHere = FMath::Abs(Floors[i / 2] - High) < 1.0f;
			Gates[i]->SetRelativeLocation(FVector((i % 2 ? 58.0f : -58.0f) * (bHere ? Open : 0.0f), 12.0f, Floors[i / 2]));
		}
	}
}

ABKStream::ABKStream()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 i = 0; i < 2; ++i)
	{
		Voice[i] = CreateDefaultSubobject<UAudioComponent>(i ? TEXT("VoiceB") : TEXT("VoiceA"));
		Voice[i]->SetupAttachment(RootComponent);
		Voice[i]->SetUsingAbsoluteLocation(true);
		Voice[i]->bAutoActivate = false;
		Aim[i] = FVector::ZeroVector;
	}
}

void ABKStream::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Spots.Num(); ++i)
	{
		Grid.FindOrAdd(FIntPoint(FMath::FloorToInt32(Spots[i].X / 1500.0), FMath::FloorToInt32(Spots[i].Y / 1500.0))).Add(i);
	}
	if (USoundBase* Sound = BKAsset::Sound(TEXT("Stream")))
	{
		for (int32 i = 0; i < 2; ++i)
		{
			Voice[i]->AttenuationSettings = BKAsset::Attenuation(1500.0f);
			Voice[i]->SetSound(Sound);
			Voice[i]->SetPitchMultiplier(i ? 0.93f : 1.05f);
		}
	}
}

void ABKStream::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Mine = GetWorld()->GetFirstPlayerController();
	if (!Mine || !Mine->PlayerCameraManager)
	{
		return;
	}
	const FVector Ear = Mine->PlayerCameraManager->GetCameraLocation();
	if (GetWorld()->GetTimeSeconds() > Next)
	{
		Next = GetWorld()->GetTimeSeconds() + 0.3;
		// the nearest water, and one more on another side
		int32 Best[2] = { INDEX_NONE, INDEX_NONE };
		double Near[2] = { FMath::Square(1500.0), FMath::Square(1500.0) };
		const FIntPoint Cell(FMath::FloorToInt32(Ear.X / 1500.0), FMath::FloorToInt32(Ear.Y / 1500.0));
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (int32 x = -1; x <= 1; ++x)
			{
				for (int32 y = -1; y <= 1; ++y)
				{
					const TArray<int32>* List = Grid.Find(Cell + FIntPoint(x, y));
					if (!List)
					{
						continue;
					}
					for (int32 It : *List)
					{
						const double Far = FVector::DistSquared(Ear, Spots[It]);
						if (Far < Near[Pass] && (!Pass || Best[0] == INDEX_NONE || FVector::DistSquared(Spots[It], Spots[Best[0]]) > FMath::Square(900.0)))
						{
							Near[Pass] = Far;
							Best[Pass] = It;
						}
					}
				}
			}
		}
		for (int32 i = 0; i < 2; ++i)
		{
			Loud[i] = Best[i] == INDEX_NONE ? 0.0f : 0.55f;
			if (Best[i] != INDEX_NONE)
			{
				if (!Voice[i]->IsPlaying())
				{
					Voice[i]->SetWorldLocation(Spots[Best[i]]);
					Voice[i]->SetVolumeMultiplier(0.01f);
					Voice[i]->Play(FMath::FRandRange(0.0f, 4.0f));
				}
				Aim[i] = Spots[Best[i]];
			}
			else if (Voice[i]->IsPlaying() && Voice[i]->VolumeMultiplier < 0.02f)
			{
				Voice[i]->Stop();
			}
		}
	}
	for (int32 i = 0; i < 2; ++i)
	{
		if (Voice[i]->IsPlaying())
		{
			Voice[i]->SetWorldLocation(FMath::VInterpTo(Voice[i]->GetComponentLocation(), Aim[i], DeltaSeconds, 5.0f));
			Voice[i]->SetVolumeMultiplier(FMath::Max(0.01f, FMath::FInterpTo(Voice[i]->VolumeMultiplier, Loud[i], DeltaSeconds, 3.0f)));
		}
	}
}
