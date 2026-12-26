// Bir kun: campaign gameplay

#include "BKCampaign.h"

#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "BKAnim.h"
#include "BKRide.h"
#include "BKNet.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/CapsuleComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/Font.h"
#include "BKPeople.h"
#include "BKTest.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Components/DecalComponent.h"
#include "Camera/CameraActor.h"
#include "NavigationSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace BK
{
	const TCHAR* MannyPath = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");

	void Paint(USkeletalMeshComponent* Mesh, const TCHAR* Path)
	{
		if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Path))
		{
			for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i)
			{
				Mesh->SetMaterial(i, Material);
			}
		}
	}

	/** Puts a real person on the skeleton, or paints the mannequin when the model is missing */
	void Dress(USkeletalMeshComponent* Mesh, const TCHAR* ModelPath, const TCHAR* PaintPath)
	{
		if (USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, ModelPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Mesh->EmptyOverrideMaterials();
			Mesh->SetSkeletalMeshAsset(Model);
		}
		else if (PaintPath)
		{
			Paint(Mesh, PaintPath);
		}
	}

	/** Puts on a face made in MetaHuman Creator: /Game/MetaHumans/<Name>/BP_<Name>. Our suit and hands stay, only the head is swapped */
	bool WearFace(AActor* Owner, USkeletalMeshComponent* Body, const TCHAR* ModelPath, const TCHAR* Name)
	{
		const FString ClassPath = FString::Printf(TEXT("/Game/MetaHumans/%s/BP_%s.BP_%s_C"), Name, Name, Name);
		UClass* Person = LoadClass<AActor>(nullptr, *ClassPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		USkeletalMesh* Headless = Person ? LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s_Body"), ModelPath), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
		if (!Owner || !Body || !Headless)
		{
			return false;
		}
		UChildActorComponent* Holder = NewObject<UChildActorComponent>(Owner);
		Holder->SetupAttachment(Body);
		Holder->SetChildActorClass(Person);
		Holder->RegisterComponent();
		AActor* Human = Holder->GetChildActor();
		if (!Human)
		{
			Holder->DestroyComponent();
			return false;
		}
		Human->SetOwner(Owner);
		Human->SetActorEnableCollision(false);

		USkeletalMeshComponent* Face = nullptr;
		TInlineComponentArray<USkeletalMeshComponent*> Skinned(Human);
		for (USkeletalMeshComponent* It : Skinned)
		{
			if (It->GetName().StartsWith(TEXT("Face")) && It->GetSkeletalMeshAsset())
			{
				Face = It;
			}
		}
		if (!Face)
		{
			Holder->DestroyComponent();
			return false;
		}
		for (USkeletalMeshComponent* It : Skinned)
		{
			if (It != Face)
			{
				It->SetVisibility(false, false);
				It->SetComponentTickEnabled(false);
			}
		}
		Body->EmptyOverrideMaterials();
		Body->SetSkeletalMeshAsset(Headless);
		Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Face->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Face->SetLeaderPoseComponent(Body, true);
		TInlineComponentArray<UPrimitiveComponent*> Parts(Human);
		for (UPrimitiveComponent* It : Parts)
		{
			It->SetOwnerNoSee(Body->bOwnerNoSee);
		}
		UE_LOG(LogTemp, Display, TEXT("BirKun: MetaHuman face %s is on"), Name);
		return true;
	}

	FString Citizen()
	{
		static int32 Num = 0;
		while (Num < 24 && (Num == 0 || FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Birkun/People/SK_Zombie_%d"), Num))))
		{
			++Num;
		}
		static int32 Last = -1;
		int32 Who = FMath::RandRange(0, Num - 1);
		Who = Who == Last ? (Who + 1) % Num : Who;	// two twins never come together
		Last = Who;
		return FString::Printf(TEXT("/Game/Birkun/People/SK_Zombie_%d"), Who);
	}

	bool Usable(const AActor* Actor)
	{
		return IsValid(Actor) && !Actor->ActorHasTag(FName("Dead"));
	}

	ABKHero* Closest(const UObject* World, const FVector& To, bool bOnlyUp)
	{
		const ABKDirector* Director = ABKDirector::Get(World);
		ABKHero* Best = nullptr;
		double Least = TNumericLimits<double>::Max();
		for (ABKHero* It : Director ? Director->GetHeroes() : TArray<ABKHero*>())
		{
			if (!IsValid(It) || It->IsDead() || It->IsFlying() || (bOnlyUp && !It->IsUp()))
			{
				continue;
			}
			const double Far = FVector::DistSquared(It->GetActorLocation(), To);
			if (Far < Least)
			{
				Least = Far;
				Best = It;
			}
		}
		return Best;
	}

	bool OnNav(const UWorld* World, const FVector& At)
	{
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		FNavLocation Point;
		return Nav && Nav->ProjectPointToNavigation(At, Point, FVector(90.0f, 90.0f, 220.0f));
	}

	void Steer(ACharacter* Who, const FVector& Target, float Stop, float Side)
	{
		FVector Way = Target - Who->GetActorLocation();
		Way.Z = 0.0;
		if (Way.Size() < Stop)
		{
			return;
		}
		Way.Normalize();
		const FVector From = Who->GetActorLocation();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSteer), false, Who);
		for (const float Turn : { 0.0f, 35.0f * Side, -35.0f * Side, 75.0f * Side, 115.0f * Side })
		{
			const FVector Try = Way.RotateAngleAxis(Turn, FVector::UpVector);
			if (!Who->GetWorld()->SweepTestByChannel(From, From + Try * 150.0f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(26.0f), Params))
			{
				Who->AddMovementInput(Try);
				return;
			}
		}
		Who->AddMovementInput(-Way);
	}
}

// ---------------------------------------------------------------- Infected

ABKInfected::ABKInfected()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.06f;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(BK::MannyPath);

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 92.0f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -92.0f), FRotator(0.0f, -90.0f, 0.0f));
	if (MeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(MeshAsset.Object);
	}
	GetMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	Move->bRequestedMoveUseAcceleration = true;
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 160.0f;
	Move->MaxWalkSpeed = 460.0f;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	SetNetUpdateFrequency(20.0f);
	SetMinNetUpdateFrequency(5.0f);
	SetNetCullDistanceSquared(FMath::Square(13000.0f));
}

void ABKInfected::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKInfected, Birth);
	DOREPLIFETIME(ABKInfected, End);
	DOREPLIFETIME(ABKInfected, bReach);
}

void ABKInfected::EndPlay(const EEndPlayReason::Type Why)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Forget(this);
	}
	Super::EndPlay(Why);
}

void ABKInfected::BeginPlay()
{
	Super::BeginPlay();
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Enlist(this);
	}
	NextThink = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.0f, 0.4f);
	NextGrowl = GetWorld()->GetTimeSeconds() + FMath::FRandRange(1.0f, 9.0f);
	Way = FMath::RandBool() ? 1.0f : -1.0f;
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Zombie;
	}
}

void ABKInfected::Setup(EBKInfectedType InType, bool bInHunting)
{
	Birth.Type = InType;
	Birth.Seed = FMath::RandRange(1, MAX_int32 - 1);
	bHunting = bInHunting || InType != EBKInfectedType::Common;
	switch (InType)
	{
	case EBKInfectedType::Common:
		HP = 60.0f;
		HitDamage = 22.0f;
		break;
	case EBKInfectedType::Runner:
		// bitten a short time ago: still fast
		HP = 70.0f;
		HitDamage = 26.0f;
		SightRange = 6000.0f;
		break;
	case EBKInfectedType::Strong:
		// a big man who does not feel pain
		HP = 330.0f;
		HitDamage = 40.0f;
		SightRange = 7000.0f;
		break;
	}
	OnRep_Birth();
}

/** The same person grows from the same number on every machine */
void ABKInfected::OnRep_Birth()
{
	if (Birth.Seed == 0)
	{
		return;
	}
	FRandomStream Dice(Birth.Seed);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	switch (Birth.Type)
	{
	case EBKInfectedType::Common:
		Move->MaxWalkSpeed = Dice.FRandRange(400.0f, 540.0f);
		SetActorScale3D(FVector(Dice.FRandRange(0.94f, 1.04f)));
		break;
	case EBKInfectedType::Runner:
		Move->MaxWalkSpeed = Dice.FRandRange(600.0f, 670.0f);
		SetActorScale3D(FVector(Dice.FRandRange(0.95f, 1.02f)));
		break;
	case EBKInfectedType::Strong:
		Move->MaxWalkSpeed = 430.0f;
		SetActorScale3D(FVector(1.07f, 1.07f, 1.05f));
		break;
	}
	FBKLook Look = FBKLook::Random(Dice, true);
	if (Birth.Type == EBKInfectedType::Strong)
	{
		Look.bWoman = false;
		Look.Build = 1;
		Look.Top = Dice.FRand() < 0.5f ? TEXT("buttonOpen") : TEXT("crewneck");
		Look.Legs = TEXT("jeans_belt");
		Look.Shoes = TEXT("oxfords");
		Look.Hair = Dice.FRand() < 0.5f ? 0 : 4;
	}
	if (!BKPeople::Dress(GetMesh(), Look))
	{
		BK::Dress(GetMesh(), *BK::Citizen(), nullptr);
	}
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Zombie;
	}
}

void ABKInfected::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (End.bDead)
	{
		if (!bPool && bFallen && GetWorld()->GetTimeSeconds() > PoolAt)
		{
			bPool = true;
			SetActorTickEnabled(false);
			ABKFx::Pool(GetWorld(), GetMesh()->GetBoneLocation(End.bHead ? FName("head") : FName("spine_03")), FMath::FRandRange(55.0f, 95.0f), 90.0f);
		}
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();

	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (HasAuthority())
	{
		bReach = bHunting && Target.IsValid() && FVector::DistSquared(Target->GetActorLocation(), GetActorLocation()) < FMath::Square(1100.0f);
	}
	if (Body)
	{
		Body->bReach = bReach;
	}
	if (Now >= NextGrowl)
	{
		const bool bAngry = bHunting || bReach;
		NextGrowl = Now + (bAngry ? FMath::FRandRange(2.5f, 7.0f) : FMath::FRandRange(6.0f, 16.0f));
		static const TCHAR* const Voices[4] = { TEXT("GrowlA"), TEXT("GrowlB"), TEXT("GrowlC"), TEXT("GrowlD") };
		const bool bBig = Birth.Type == EBKInfectedType::Strong;
		BKAsset::Play(this, Voices[FMath::RandRange(0, 3)], GetActorLocation() + FVector(0, 0, 60), bAngry ? 0.75f : 0.4f, bBig ? 0.74f : FMath::FRandRange(0.82f, 1.22f), bBig ? 5000.0f : 3200.0f);
	}
	if (Now < StunUntil || !HasAuthority())
	{
		return;
	}

	// shop windows do not stop the angry ones
	if (bHunting && Now > NextGlass)
	{
		NextGlass = Now + FMath::FRandRange(0.4f, 0.8f);
		if (ABKBreak* City = ABKBreak::Get(this))
		{
			FBKFind Pane;
			const FVector Chest = GetActorLocation() + FVector(0, 0, 25);
			if (City->Find(Chest, Chest + GetActorForwardVector() * 95.0f, Pane) && Pane.bPane && !Pane.bClosed)
			{
				Pane.Strike.Force = 120;
				City->Take(Pane.Strike);
			}
		}
	}

	if (StrikeAt > 0.0)
	{
		if (Now >= StrikeAt)
		{
			Strike();
		}
		return;
	}
	if (bOffRoad && bHunting && Target.IsValid())
	{
		BK::Steer(this, Target->GetActorLocation(), AttackRange * 0.8f, Way);
	}

	if (Now >= NextThink)
	{
		NextThink = Now + FMath::FRandRange(0.3f, 0.55f);
		Think();
	}

	if (BK::Usable(Target.Get()) && Now >= NextAttack)
	{
		const FVector Delta = Target->GetActorLocation() - GetActorLocation();
		if (Delta.Size2D() < AttackRange && FMath::Abs(Delta.Z) < 220.0f)
		{
			// telegraph the hit so it can be dodged
			StrikeAt = Now + 0.3;
			SetActorRotation(FRotator(0.0f, Delta.Rotation().Yaw, 0.0f));
			MulticastBlow(static_cast<uint8>(FMath::RandRange(0, 2)));
			if (AAIController* AI = Cast<AAIController>(GetController()))
			{
				AI->StopMovement();
			}
		}
	}
}

void ABKInfected::MulticastBlow_Implementation(uint8 Which)
{
	static const TCHAR* const Blows[3] = { TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Unarmed/Attack/MM_Attack_02"), TEXT("Unarmed/Attack/MM_Attack_03") };
	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (Body && !End.bDead)
	{
		Body->Play(Blows[Which % 3], Birth.Type == EBKInfectedType::Strong ? 1.1f : 1.35f, true, false, 0.0f, 0.1f);
	}
}

void ABKInfected::MulticastFlinch_Implementation(FVector_NetQuantizeNormal InWay, uint8 Force, bool bHead, bool bWet)
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(InWay, Force);
	}
	if (bWet)
	{
		ABKFx::Splash(GetWorld(), GetActorLocation() + FVector(0, 0, bHead ? 62.0f : 28.0f), InWay, this);
	}
}

void ABKInfected::Think()
{
	ABKDirector* Director = ABKDirector::Get(this);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Director || !AI)
	{
		return;
	}

	// pick the closest target
	AActor* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Candidate : Director->GetTargets())
	{
		if (!BK::Usable(Candidate.Get()))
		{
			continue;
		}
		float Distance = FVector::Dist(Candidate->GetActorLocation(), GetActorLocation());
		if (Candidate->IsA<ABKEcho>())
		{
			Distance *= 0.4f;	// noise is stronger than smell
		}
		if (Distance < BestDistance)
		{
			Best = Candidate.Get();
			BestDistance = Distance;
		}
	}

	if (!bHunting && Best && BestDistance < SightRange)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSight), false, this);
		Params.AddIgnoredActor(Best);
		if (!GetWorld()->LineTraceTestByChannel(GetActorLocation() + FVector(0, 0, 60), Best->GetActorLocation() + FVector(0, 0, 50), ECC_Visibility, Params))
		{
			bHunting = true;
			Director->AlertAround(GetActorLocation(), 900.0f);
		}
	}

	if (bHunting && Best)
	{
		Target = Best;
		bOffRoad = !BK::OnNav(GetWorld(), GetActorLocation()) || !BK::OnNav(GetWorld(), Best->GetActorLocation());
		if (!bOffRoad)
		{
			AI->MoveToActor(Best, AttackRange * 0.55f, true, true, false);
		}
		else if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			AI->StopMovement();
		}
		if (GetVelocity().Size2D() < 25.0f && FMath::FRand() < 0.3f)
		{
			Way = -Way;
		}
	}
	else if (GetVelocity().IsNearlyZero() && FMath::FRand() < 0.12f)
	{
		// wander slowly
		FNavLocation Point;
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			if (Nav->GetRandomReachablePointInRadius(GetActorLocation(), 700.0f, Point))
			{
				AI->MoveToLocation(Point.Location, 50.0f);
			}
		}
	}
}

void ABKInfected::Strike()
{
	const double Now = GetWorld()->GetTimeSeconds();
	StrikeAt = -1.0;
	NextAttack = Now + FMath::FRandRange(0.8f, 1.2f);

	AActor* Victim = Target.Get();
	if (!BK::Usable(Victim))
	{
		return;
	}
	const FVector Delta = Victim->GetActorLocation() - GetActorLocation();
	if (Delta.Size2D() > AttackRange * 1.35f)
	{
		return;	// dodged
	}
	UGameplayStatics::ApplyDamage(Victim, HitDamage, GetController(), this, nullptr);
	if (Birth.Type == EBKInfectedType::Strong)
	{
		const FVector Throw = Delta.GetSafeNormal2D() * 420.0f + FVector(0, 0, 120.0f);
		if (ABKHero* Player = Cast<ABKHero>(Victim))
		{
			Player->Push(Throw);
		}
		else if (ACharacter* Character = Cast<ACharacter>(Victim))
		{
			Character->LaunchCharacter(Throw, true, true);
		}
	}
}

void ABKInfected::Stun(float Seconds)
{
	if (End.bDead || !HasAuthority())
	{
		return;
	}
	StunUntil = FMath::Max(StunUntil, GetWorld()->GetTimeSeconds() + Seconds);
	StrikeAt = -1.0;
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
}

void ABKInfected::Knock(const FVector& Velocity, float Seconds, float Damage, AActor* Causer)
{
	if (End.bDead || !HasAuthority())
	{
		return;
	}
	const bool bHeavy = Birth.Type == EBKInfectedType::Strong;
	Stun(bHeavy ? Seconds * 0.6f : Seconds);
	LaunchCharacter(bHeavy ? Velocity * 0.6f : Velocity, true, true);
	bHunting = true;
	if (Damage > 0.0f)
	{
		UGameplayStatics::ApplyDamage(this, Damage, nullptr, Causer, nullptr);
	}
}

float ABKInfected::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (End.bDead || Damage <= 0.0f || !HasAuthority())
	{
		return 0.0f;
	}
	// infected do not hurt each other
	if (DamageCauser && DamageCauser->IsA<ABKInfected>())
	{
		return 0.0f;
	}

	HP -= Damage;
	bHunting = true;
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->AlertAround(GetActorLocation(), 1500.0f);
	}

	const FVector From = DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation() - GetActorForwardVector();
	const FVector Direction = LastPush.IsNearlyZero() ? (GetActorLocation() - From).GetSafeNormal2D() : LastPush.GetSafeNormal2D();
	LastPush = FVector::ZeroVector;
	MulticastFlinch(Direction, static_cast<uint8>(FMath::Clamp(Damage * 0.45f, 5.0f, 26.0f)), bLastHead, bSplash);
	bSplash = false;
	if (HP <= 0.0f)
	{
		Die(Direction * 9000.0f + FVector(0, 0, 2500.0f));
	}
	else if (Birth.Type != EBKInfectedType::Strong)
	{
		Stun(FMath::Clamp(Damage * 0.005f, 0.06f, 0.35f));
	}
	return Damage;
}

void ABKInfected::Wound(float Damage, const FVector& InWay, bool bHead, AActor* Causer)
{
	if (End.bDead || !HasAuthority())
	{
		return;
	}
	LastPush = InWay;
	bLastHead = bHead;
	bSplash = FMath::FRand() < 0.55f;
	const APawn* Shooter = Cast<APawn>(Causer);
	UGameplayStatics::ApplyDamage(this, Damage, Shooter ? Shooter->GetController() : nullptr, Causer, nullptr);
	LastPush = FVector::ZeroVector;
}

void ABKInfected::Die(const FVector& Impulse)
{
	End.bDead = true;
	End.bHead = bLastHead;
	End.Impulse = Impulse;
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	Fall();
	ForceNetUpdate();
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->OnInfectedDied(this);
	}
}

void ABKInfected::OnRep_End()
{
	if (End.bDead)
	{
		Fall();
	}
}

/** The body falls on every machine by itself */
void ABKInfected::Fall()
{
	if (bFallen)
	{
		return;
	}
	bFallen = true;
	PoolAt = GetWorld()->GetTimeSeconds() + 1.6;
	BKAsset::Play(this, TEXT("Die"), GetActorLocation(), 0.8f, Birth.Type == EBKInfectedType::Strong ? 0.75f : FMath::FRandRange(0.85f, 1.2f), 3500.0f);
	Tags.Add(FName("Dead"));
	const FVector Moved = GetVelocity();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	SetReplicateMovement(false);
	BKPeople::Rest(GetMesh());
	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsLinearVelocity(Moved * 0.7f);
	GetMesh()->AddImpulse(End.Impulse, End.bHead ? FName("head") : FName("spine_03"));
}

// ---------------------------------------------------------------- Friend

ABKFriend::ABKFriend()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(BK::MannyPath);

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 92.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -92.0f), FRotator(0.0f, -90.0f, 0.0f));
	if (MeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(MeshAsset.Object);
	}
	GetMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());

	Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gun"));
	Gun->SetupAttachment(GetMesh(), FName("HandGrip_R"));
	Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Gun);
	Flash->SetRelativeLocation(FVector(0.0f, 45.0f, 8.0f));
	Flash->SetIntensity(6000.0f);
	Flash->SetAttenuationRadius(500.0f);
	Flash->SetLightColor(FLinearColor(1.0f, 0.75f, 0.4f));
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bUseControllerDesiredRotation = true;
	Move->bOrientRotationToMovement = false;
	Move->RotationRate = FRotator(0.0f, 480.0f, 0.0f);
	Move->bRequestedMoveUseAcceleration = true;
	Move->MaxWalkSpeed = 620.0f;
	Move->bUseRVOAvoidance = true;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	SetNetUpdateFrequency(25.0f);
	bAlwaysRelevant = true;		// the others are always on the screen of the team
}

void ABKFriend::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKFriend, Enemy);
	DOREPLIFETIME(ABKFriend, Who);
	DOREPLIFETIME(ABKFriend, MaxHP);
	DOREPLIFETIME(ABKFriend, HP);
	DOREPLIFETIME(ABKFriend, ReviveProgress);
	DOREPLIFETIME(ABKFriend, bDown);
	DOREPLIFETIME(ABKFriend, bRiding);
}

void ABKFriend::BeginPlay()
{
	Super::BeginPlay();
	NextSkill = GetWorld()->GetTimeSeconds() + FMath::FRandRange(8.0f, 14.0f);
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Enlist(this);
	}
	if (!HasAuthority())
	{
		Suit();
		OnRep_Down();
		OnRep_Riding();
	}
}

void ABKFriend::EndPlay(const EEndPlayReason::Type Why)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Forget(this);
	}
	Super::EndPlay(Why);
}

void ABKFriend::Setup(EBKFriend InWho)
{
	Who = InWho;
	switch (Who)
	{
	case EBKFriend::Skripach:
		MaxHP = 340.0f;
		break;
	case EBKFriend::Aiti:
		break;
	case EBKFriend::Amirbek:
		MaxHP = 460.0f;
		break;
	case EBKFriend::Kamronbek:
		ShotDamage = 20.0f;
		ShotInterval = 0.75f;
		ShotRange = 4200.0f;
		Accuracy = 0.8f;
		break;
	}
	HP = MaxHP;
	Suit();
	Mag = FBKGun::Get(GunId).Mag;
}

void ABKFriend::OnRep_Who()
{
	bSuited = false;
	Suit();
}

/** Clothes, the face and the gun: the same on every machine */
void ABKFriend::Suit()
{
	if (bSuited)
	{
		return;
	}
	bSuited = true;
	const int32 Id = static_cast<int32>(Who) + 1;
	GetMesh()->SetRelativeScale3D(FVector(FBKLook::Tall(Id)));
	const FString Model = FString::Printf(TEXT("/Game/Birkun/People/SK_Friend_%d"), Id - 1);
	BK::Dress(GetMesh(), *Model, *FString::Printf(TEXT("/Game/Birkun/Characters/MI_Friend_%d"), Id - 1));
	static const TCHAR* const FaceNames[] = { TEXT("Asadbek"), TEXT("Aiti"), TEXT("Amirbek"), TEXT("Kamron") };
	if (!bFaceOn)
	{
		bFaceOn = BK::WearFace(this, GetMesh(), *Model, FaceNames[(Id - 1) % 4]);
	}
	if (!bFaceOn && BKPeople::Dress(GetMesh(), FBKLook::Friend(Id)))
	{
		BKPeople::Give(Gun, GetMesh());
	}
	static const EBKItem Arms[4] = { EBKItem::Smg, EBKItem::Assault, EBKItem::Shotgun, EBKItem::Rifle };
	GunId = static_cast<int32>(Arms[static_cast<int32>(Who) % 4]);
	const FBKGun& Spec = FBKGun::Get(GunId);
	Gun->SetStaticMesh(BKAsset::Mesh(Spec.Path()));
	FBKGun::Seat(Gun, &Spec);
	Flash->SetRelativeLocation(Spec.Muzzle - Spec.Base() + FVector(0, 12, 0));
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		Body->Stance = 1;
		Body->Guard = Spec.Guard;
	}
}

FString ABKFriend::GetFriendName() const
{
	return BKStory::Word(FString::Printf(TEXT("Герой %d"), static_cast<int32>(Who) + 1), TEXT("Друг"));
}

FLinearColor ABKFriend::GetFriendColor() const
{
	switch (Who)
	{
	case EBKFriend::Skripach: return FLinearColor(1.0f, 0.72f, 0.25f);
	case EBKFriend::Aiti: return FLinearColor(0.35f, 0.75f, 1.0f);
	case EBKFriend::Amirbek: return FLinearColor(1.0f, 0.42f, 0.35f);
	default: return FLinearColor(0.55f, 0.95f, 0.6f);
	}
}

void ABKFriend::Heal(float Amount)
{
	if (!bDown)
	{
		HP = FMath::Min(MaxHP, HP + Amount);
	}
}

void ABKFriend::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();
	if (Flash->IsVisible() && Now >= FlashOff)
	{
		Flash->SetVisibility(false);
	}

	if (bRiding)
	{
		return;
	}
	ABKDirector* Director = ABKDirector::Get(this);
	ABKHero* Hero = BK::Closest(this, GetActorLocation());
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		const bool bBusy = IsValid(Enemy) && !Enemy->IsDead();
		Body->bAim = bBusy || Now < LastShot + 1.2;
		if (bBusy)
		{
			const FVector Look = Enemy->GetActorLocation() - GetActorLocation();
			Body->AimPitch = Look.Rotation().Pitch;
			Body->AimYaw = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Look.Rotation().Yaw);
		}
		else
		{
			Body->AimPitch = -4.0f;
			Body->AimYaw = 0.0f;
		}
		Body->bCrouch = !bDown && BK::Usable(Hero) && Hero->bIsCrouched && GetVelocity().Size2D() < 230.0f;
	}
	const float Pace = static_cast<float>(GetVelocity().Size2D());
	if (Pace > 60.0f && Now >= NextStep)
	{
		NextStep = Now + FMath::GetMappedRangeValueClamped(FVector2f(120.0f, 640.0f), FVector2f(0.62f, 0.33f), Pace);
		BKAsset::Play(this, FMath::RandBool() ? TEXT("StepA") : TEXT("StepB"), GetActorLocation() - FVector(0, 0, 85), 0.3f, FMath::FRandRange(0.88f, 1.1f), 1400.0f);
	}
	if (!HasAuthority())
	{
		return;
	}
	if (bOffRoad && !bDown && BK::Usable(Hero))
	{
		BK::Steer(this, Hero->GetActorLocation(), 260.0f + 70.0f * static_cast<int32>(Who), static_cast<int32>(Who) % 2 ? 1.0f : -1.0f);
	}

	if (bDown)
	{
		// a standing teammate next to the wounded one gets him back on his feet
		bool bHelped = BK::Usable(Hero) && FVector::Dist(Hero->GetActorLocation(), GetActorLocation()) < 230.0f;
		if (!bHelped && Director)
		{
			for (ABKFriend* Other : Director->GetFriends())
			{
				if (IsValid(Other) && Other != this && !Other->IsDown() && FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < 200.0f)
				{
					bHelped = true;
					break;
				}
			}
		}
		ReviveProgress = bHelped ? ReviveProgress + DeltaSeconds : FMath::Max(0.0f, ReviveProgress - DeltaSeconds);
		if (ReviveProgress >= 3.0f)
		{
			SetDown(false);
		}
		return;
	}

	if (Now >= NextThink)
	{
		NextThink = Now + FMath::FRandRange(0.25f, 0.4f);
		Think();
	}
	if (Now >= NextShot && IsValid(Enemy) && !Enemy->IsDead())
	{
		NextShot = Now + ShotInterval * FMath::FRandRange(0.85f, 1.35f);
		if (Now >= ReloadUntil)
		{
			Shoot();
		}
	}
	if (Now >= NextSkill)
	{
		UseSkill();
	}
}

void ABKFriend::Think()
{
	ABKDirector* Director = ABKDirector::Get(this);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Director || !AI)
	{
		return;
	}

	// closest visible enemy
	const FVector Eye = GetActorLocation() + FVector(0, 0, 60);
	ABKInfected* Best = nullptr;
	float BestDistance = ShotRange;
	for (ABKInfected* Candidate : Director->GetInfected())
	{
		if (!IsValid(Candidate) || Candidate->IsDead())
		{
			continue;
		}
		const float Distance = FVector::Dist(Candidate->GetActorLocation(), GetActorLocation());
		if (Distance >= BestDistance)
		{
			continue;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKFriendSight), false, this);
		Params.AddIgnoredActor(Candidate);
		if (!GetWorld()->LineTraceTestByChannel(Eye, Candidate->GetActorLocation() + FVector(0, 0, 40), ECC_Visibility, Params))
		{
			Best = Candidate;
			BestDistance = Distance;
		}
	}
	Enemy = Best;
	if (Best)
	{
		AI->SetFocus(Best);
	}
	else
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}

	// a wounded player first, then a wounded friend, otherwise stay near the players
	for (ABKHero* Other : Director->GetHeroes())
	{
		if (IsValid(Other) && Other->IsDown() && FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < 6000.0f && (!Best || BestDistance > 320.0f))
		{
			GetCharacterMovement()->MaxWalkSpeed = 690.0f;
			bOffRoad = false;
			AI->MoveToActor(Other, 90.0f, true, true, true);
			return;
		}
	}
	for (ABKFriend* Other : Director->GetFriends())
	{
		if (IsValid(Other) && Other != this && Other->IsDown() && FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < 1500.0f && (!Best || BestDistance > 500.0f))
		{
			AI->MoveToActor(Other, 90.0f, true, true, true);
			return;
		}
	}

	ABKHero* Hero = BK::Closest(this, GetActorLocation());
	if (!BK::Usable(Hero))
	{
		return;
	}
	const float Away = FVector::Dist(Hero->GetActorLocation(), GetActorLocation());
	GetCharacterMovement()->MaxWalkSpeed = FMath::GetMappedRangeValueClamped(FVector2D(420.0, 1100.0), FVector2D(330.0, 690.0), Away);
	bOffRoad = !BK::OnNav(GetWorld(), GetActorLocation()) || !BK::OnNav(GetWorld(), Hero->GetActorLocation());
	if (bOffRoad)
	{
		if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			AI->StopMovement();
		}
		if (Away > 4500.0f)
		{
			TeleportTo(Hero->GetActorLocation() - Hero->GetActorForwardVector() * 350.0f + FVector(0, 0, 60), GetActorRotation());
		}
		return;
	}
	if (Away > 6000.0f)
	{
		// left too far behind: catch up out of sight
		FNavLocation Point;
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			const FVector Behind = Hero->GetActorLocation() - Hero->GetActorForwardVector() * 500.0f;
			if (Nav->ProjectPointToNavigation(Behind, Point, FVector(300, 300, 300)))
			{
				TeleportTo(Point.Location + FVector(0, 0, 100), GetActorRotation());
			}
		}
		return;
	}
	const float Keep = 260.0f + 70.0f * static_cast<int32>(Who);
	if (Away > Keep + 200.0f)
	{
		AI->MoveToActor(Hero, Keep, true, true, true);
	}
}

void ABKFriend::Shoot()
{
	ABKInfected* Victim = Enemy;
	if (!Victim)
	{
		return;
	}
	const FBKGun& Spec = FBKGun::Get(GunId);
	const FVector Muzzle = Gun->GetComponentTransform().TransformPosition(Spec.Muzzle - Spec.Base());
	const FVector Aim = Victim->GetActorLocation() + FVector(0, 0, 35);
	const float Distance = FVector::Dist(Muzzle, Aim);

	// friends do not shoot through the players
	if (const ABKDirector* Director = ABKDirector::Get(this))
	{
		for (const ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It) && FMath::PointDistToSegment(It->GetActorLocation(), Muzzle, Aim) < 60.0f)
			{
				return;
			}
		}
	}
	const bool bHit = FMath::FRand() < Accuracy * FMath::GetMappedRangeValueClamped(FVector2D(500.0f, ShotRange), FVector2D(1.0f, 0.6f), Distance);
	const FVector End = bHit ? Aim : Aim + FMath::VRand() * 90.0f;
	const bool bReload = --Mag <= 0;
	if (bReload)
	{
		Mag = Spec.Mag;
		ReloadUntil = GetWorld()->GetTimeSeconds() + 2.2;
	}
	MulticastShot(End, bHit, bReload);
	if (bHit)
	{
		Victim->Wound(ShotDamage, (End - Muzzle).GetSafeNormal(), false, this);
	}
}

void ABKFriend::MulticastShot_Implementation(FVector_NetQuantize At, bool bHit, bool bReload)
{
	const FBKGun& Spec = FBKGun::Get(GunId);
	const FVector Muzzle = Gun->GetComponentTransform().TransformPosition(Spec.Muzzle - Spec.Base());
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		Fx->Tracer(Muzzle, At);
		if (!bHit)
		{
			// a miss goes on until a wall
			FHitResult Wall;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BKMiss), true, this);
			Params.bReturnFaceIndex = true;
			const FVector Far = Muzzle + (FVector(At) - Muzzle).GetSafeNormal() * 9000.0f;
			const bool bWall = GetWorld()->LineTraceSingleByChannel(Wall, Muzzle, Far, ECC_Visibility, Params);
			if (ABKBreak* City = ABKBreak::Get(this))
			{
				FBKFind Thing;
				if (City->Find(Muzzle, bWall ? FVector(Wall.ImpactPoint) + (Far - Muzzle).GetSafeNormal() * (ABKBreak::Ghost(Wall) ? 150.0f : 3.0f) : Far, Thing))
				{
					if (HasAuthority())
					{
						Thing.Strike.Force = static_cast<uint8>(FMath::Clamp(Spec.Damage, 8.0f, 240.0f));
						City->Take(Thing.Strike);
					}
				}
				else if (bWall && !Cast<APawn>(Wall.GetActor()))
				{
					City->Mark(Wall, ABKBreak::Stuff(Wall), (FVector(At) - Muzzle).GetSafeNormal());
				}
			}
		}
		Fx->Puff(Muzzle + GetActorForwardVector() * 6.0f, FLinearColor(1.0f, 0.62f, 0.25f, 1.0f), 12.0f, 60.0f, 0.05f, FVector::ZeroVector, 18.0f);
		if (bHit)
		{
			Fx->Impact(At, (Muzzle - FVector(At)).GetSafeNormal(), true);
		}
	}
	LastShot = GetWorld()->GetTimeSeconds();
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(-GetActorForwardVector(), 3.0f);
		if (bReload)
		{
			Body->Play(TEXT("Rifle/MM_Rifle_Reload"), 1.0f);
		}
	}
	if (bReload)
	{
		BKAsset::Play(this, TEXT("Reload"), GetActorLocation(), 0.35f, 1.0f, 1500.0f);
	}
	Flash->SetVisibility(true);
	FlashOff = LastShot + 0.05;
	BKAsset::Play(this, *(FString(TEXT("Shot")) + Spec.Sound), Muzzle, 0.4f, FMath::FRandRange(0.94f, 1.06f), 9000.0f);
}

void ABKFriend::MulticastFlinch_Implementation(FVector_NetQuantizeNormal InWay, uint8 Force)
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(InWay, Force);
	}
}

void ABKFriend::UseSkill()
{
	ABKDirector* Director = ABKDirector::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	NextSkill = Now + 1.0;	// check again soon if the skill is not needed now
	if (!Director)
	{
		return;
	}
	const TArray<ABKInfected*> Crowd = Director->GetInfected();	// a copy: a knock can kill
	int32 Near = 0;
	const float Radius = Who == EBKFriend::Amirbek ? 480.0f : 1300.0f;
	for (ABKInfected* It : Crowd)
	{
		if (IsValid(It) && !It->IsDead() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < Radius)
		{
			++Near;
		}
	}

	switch (Who)
	{
	case EBKFriend::Skripach:
	{
		// "String": the melody heals everyone around
		bool bNeeded = false;
		for (const ABKHero* It : Director->GetHeroes())
		{
			bNeeded |= IsValid(It) && It->IsUp() && It->GetHPPercent() < 0.75f;
		}
		for (ABKFriend* It : Director->GetFriends())
		{
			bNeeded |= IsValid(It) && !It->IsDown() && It->GetHPPercent() < 0.6f;
		}
		if (bNeeded)
		{
			for (ABKHero* It : Director->GetHeroes())
			{
				if (IsValid(It))
				{
					It->Heal(110.0f);
				}
			}
			for (ABKFriend* It : Director->GetFriends())
			{
				if (IsValid(It))
				{
					It->Heal(80.0f);
				}
			}
			NextSkill = Now + 22.0;
		}
		break;
	}
	case EBKFriend::Aiti:
		// "Hack": car alarms confuse the crowd
		if (Near >= 5)
		{
			for (ABKInfected* It : Crowd)
			{
				if (IsValid(It) && !It->IsDead() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < Radius)
				{
					It->Stun(It->GetInfectedType() == EBKInfectedType::Strong ? 1.6f : 3.0f);
				}
			}
			NextSkill = Now + 26.0;
		}
		break;
	case EBKFriend::Amirbek:
		// "Bass": the saxophone throws the crowd back
		if (Near >= 2)
		{
			for (ABKInfected* It : Crowd)
			{
				if (IsValid(It) && !It->IsDead() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < Radius)
				{
					It->Knock((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 1100.0f + FVector(0, 0, 300), 1.6f, 25.0f, this);
				}
			}
			NextSkill = Now + 14.0;
		}
		break;
	case EBKFriend::Kamronbek:
		// "Foresight" is always on: the HUD marks special infected
		NextSkill = Now + 60.0;
		break;
	}
}

float ABKFriend::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// only the infected can hurt a friend
	if (!HasAuthority() || bDown || bRiding || !DamageCauser || !DamageCauser->IsA<ABKInfected>())
	{
		return 0.0f;
	}
	HP -= Damage;
	MulticastFlinch((GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal(), 14);
	if (HP <= 0.0f)
	{
		SetDown(true);
	}
	return Damage;
}

void ABKFriend::SetDown(bool bNewDown)
{
	bDown = bNewDown;
	ReviveProgress = 0.0f;
	HP = bDown ? 0.0f : MaxHP * 0.45f;
	Enemy = nullptr;
	OnRep_Down();
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void ABKFriend::OnRep_Down()
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		if (bDown)
		{
			Body->Play(TEXT("Death/MM_Death_Back_01"), 1.15f, true, true);
		}
		else
		{
			Body->StopAction(0.7f);
		}
	}
	Gun->SetVisibility(!bDown && !bRiding);
}

void ABKFriend::OnRep_Riding()
{
	Gun->SetVisibility(!bDown && !bRiding);
	SetActorEnableCollision(!bRiding);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = bRiding ? EBKRig::Seat : EBKRig::Person;
	}
}

void ABKFriend::Ride(AActor* InCar, USceneComponent* Seat, const FVector& At)
{
	bRiding = true;
	Enemy = nullptr;
	Flash->SetVisibility(false);
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	AttachToComponent(Seat, FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(At + FVector(0, 0, 92.0f * GetActorScale3D().Z));
	SetActorRelativeRotation(FRotator::ZeroRotator);
	OnRep_Riding();
}

void ABKFriend::GetOff(const FVector& Where, float InYaw)
{
	bRiding = false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(Where + FVector(0, 0, 45), FRotator(0.0f, InYaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	OnRep_Riding();
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

// ---------------------------------------------------------------- Echo

ABKEcho::ABKEcho()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Slab(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	Body->SetStaticMesh(Slab.Object);
	Body->SetRelativeScale3D(FVector(0.076f, 0.155f, 0.009f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetUsingAbsoluteScale(true);
	Glow->SetRelativeLocation(FVector(0, 0, 900.0f));
	Glow->SetIntensity(60.0f);
	Glow->SetAttenuationRadius(320.0f);
	Glow->SetLightColor(FLinearColor(0.75f, 0.86f, 1.0f));
	Glow->SetCastShadows(false);
}

void ABKEcho::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABKEcho, First, COND_InitialOnly);
}

void ABKEcho::Throw(const FVector& Velocity)
{
	First = Velocity;
}

/** Every machine lets the phone fly by itself, the way is the same */
void ABKEcho::BeginPlay()
{
	Super::BeginPlay();
	Speed = First;
	if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_Phone.M_Phone"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Body->SetMaterial(0, Skin);
	}
	if (HasAuthority())
	{
		SetLifeSpan(11.0f);
	}
}

void ABKEcho::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bLies)
	{
		Speed.Z -= 980.0f * DeltaSeconds;
		const FVector From = GetActorLocation();
		FVector To = From + Speed * DeltaSeconds;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKPhone), false, this);
		Params.AddIgnoredActor(GetOwner());
		if (GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
		{
			To = Hit.Location + Hit.Normal * 1.0f;
			Speed = FMath::GetReflectionVector(Speed, Hit.Normal) * 0.3f;
			BKAsset::Play(this, TEXT("Clink"), To, 0.7f, 0.8f, 1800.0f);
			if (Hit.Normal.Z > 0.6f && Speed.Size() < 160.0f)
			{
				bLies = true;
				SetActorRotation(FRotationMatrix::MakeFromZX(Hit.Normal, GetActorForwardVector()).Rotator());
			}
		}
		SetActorLocation(To);
		if (!bLies)
		{
			AddActorLocalRotation(FRotator(500.0f * DeltaSeconds, 90.0f * DeltaSeconds, 0.0f));
		}
	}
	if (Now >= NextRing)
	{
		NextRing = Now + 1.6;
		BKAsset::Play(this, TEXT("Phone"), GetActorLocation(), 1.0f, 1.0f, 5200.0f);
		ABKDirector* Director = ABKDirector::Get(this);
		if (Director && HasAuthority())
		{
			Director->AlertAround(GetActorLocation(), 3200.0f);
		}
	}
	Glow->SetIntensity(FMath::Fmod(Now, 0.5) < 0.25 ? 90.0f : 25.0f);
}

