// Bir kun: campaign gameplay

#include "BKCampaign.h"

#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "BKAnim.h"
#include "BKRide.h"
#include "Blueprint/UserWidget.h"
#include "ShooterPickup.h"
#include "UObject/UObjectIterator.h"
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
#include "ShooterGameMode.h"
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
}

void ABKInfected::BeginPlay()
{
	Super::BeginPlay();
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
	Type = InType;
	bHunting = bInHunting;
	UCharacterMovementComponent* Move = GetCharacterMovement();

	switch (Type)
	{
	case EBKInfectedType::Common:
		HP = 60.0f;
		HitDamage = 22.0f;
		Move->MaxWalkSpeed = FMath::FRandRange(400.0f, 540.0f);
		SetActorScale3D(FVector(FMath::FRandRange(0.94f, 1.04f)));
		break;

	case EBKInfectedType::Runner:
		// bitten a short time ago: still fast
		HP = 70.0f;
		HitDamage = 26.0f;
		Move->MaxWalkSpeed = FMath::FRandRange(600.0f, 670.0f);
		SightRange = 6000.0f;
		bHunting = true;
		SetActorScale3D(FVector(FMath::FRandRange(0.95f, 1.02f)));
		break;

	case EBKInfectedType::Strong:
		// a big man who does not feel pain
		HP = 330.0f;
		HitDamage = 40.0f;
		Move->MaxWalkSpeed = 430.0f;
		SightRange = 7000.0f;
		bHunting = true;
		SetActorScale3D(FVector(1.07f, 1.07f, 1.05f));
		break;
	}

	FRandomStream Dice(FMath::Rand());
	FBKLook Look = FBKLook::Random(Dice, true);
	if (Type == EBKInfectedType::Strong)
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

	if (bDead)
	{
		if (!bPool && GetWorld()->GetTimeSeconds() > PoolAt)
		{
			bPool = true;
			SetActorTickEnabled(false);
			ABKFx::Pool(GetWorld(), GetMesh()->GetBoneLocation(bHeadless ? FName("head") : FName("spine_03")), FMath::FRandRange(55.0f, 95.0f), 90.0f);
		}
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();

	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (Body)
	{
		Body->bReach = bHunting && Target.IsValid() && FVector::DistSquared(Target->GetActorLocation(), GetActorLocation()) < FMath::Square(1100.0f);
	}
	if (Now >= NextGrowl)
	{
		NextGrowl = Now + (bHunting ? FMath::FRandRange(2.5f, 7.0f) : FMath::FRandRange(6.0f, 16.0f));
		static const TCHAR* const Voices[4] = { TEXT("GrowlA"), TEXT("GrowlB"), TEXT("GrowlC"), TEXT("GrowlD") };
		const bool bBig = Type == EBKInfectedType::Strong;
		BKAsset::Play(this, Voices[FMath::RandRange(0, 3)], GetActorLocation() + FVector(0, 0, 60), bHunting ? 0.75f : 0.4f, bBig ? 0.74f : FMath::FRandRange(0.82f, 1.22f), bBig ? 5000.0f : 3200.0f);
	}
	if (Now < StunUntil)
	{
		return;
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
			if (Body)
			{
				static const TCHAR* const Blows[3] = { TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Unarmed/Attack/MM_Attack_02"), TEXT("Unarmed/Attack/MM_Attack_03") };
				Body->Play(Blows[FMath::RandRange(0, 2)], Type == EBKInfectedType::Strong ? 1.1f : 1.35f, true, false, 0.0f, 0.1f);
			}
			if (AAIController* AI = Cast<AAIController>(GetController()))
			{
				AI->StopMovement();
			}
		}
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
	if (Type == EBKInfectedType::Strong)
	{
		if (ACharacter* Character = Cast<ACharacter>(Victim))
		{
			Character->LaunchCharacter(Delta.GetSafeNormal2D() * 420.0f + FVector(0, 0, 120.0f), true, true);
		}
	}
}

void ABKInfected::Stun(float Seconds)
{
	if (bDead)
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
	if (bDead)
	{
		return;
	}
	const bool bHeavy = Type == EBKInfectedType::Strong;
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
	if (bDead || Damage <= 0.0f)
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
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(Direction, FMath::Clamp(Damage * 0.45f, 5.0f, 26.0f));
	}
	if (HP <= 0.0f)
	{
		Die(Direction * 9000.0f + FVector(0, 0, 2500.0f));
	}
	else if (Type != EBKInfectedType::Strong)
	{
		Stun(FMath::Clamp(Damage * 0.005f, 0.06f, 0.35f));
	}
	return Damage;
}

void ABKInfected::Wound(float Damage, const FVector& InWay, bool bHead, AActor* Causer)
{
	if (bDead)
	{
		return;
	}
	LastPush = InWay;
	bHeadless = bHead;
	if (FMath::FRand() < 0.55f)
	{
		ABKFx::Splash(GetWorld(), GetActorLocation() + FVector(0, 0, bHead ? 62.0f : 28.0f), InWay, this);
	}
	const APawn* Shooter = Cast<APawn>(Causer);
	UGameplayStatics::ApplyDamage(this, Damage, Shooter ? Shooter->GetController() : nullptr, Causer, nullptr);
	LastPush = FVector::ZeroVector;
}

void ABKInfected::Die(const FVector& Impulse)
{
	bDead = true;
	PoolAt = GetWorld()->GetTimeSeconds() + 1.6;
	BKAsset::Play(this, TEXT("Die"), GetActorLocation(), 0.8f, Type == EBKInfectedType::Strong ? 0.75f : FMath::FRandRange(0.85f, 1.2f), 3500.0f);
	Tags.Add(FName("Dead"));
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	BKPeople::Rest(GetMesh());
	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsLinearVelocity(GetVelocity() * 0.7f);
	GetMesh()->AddImpulse(Impulse, bHeadless ? FName("head") : FName("spine_03"));
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->OnInfectedDied(this);
	}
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
}

void ABKFriend::BeginPlay()
{
	Super::BeginPlay();
	NextSkill = GetWorld()->GetTimeSeconds() + FMath::FRandRange(8.0f, 14.0f);
}

void ABKFriend::Setup(EBKFriend InWho)
{
	Who = InWho;
	switch (Who)
	{
	case EBKFriend::Skripach:
		SetActorScale3D(FVector(0.96f));
		MaxHP = 340.0f;
		break;
	case EBKFriend::Aiti:
		SetActorScale3D(FVector(1.05f));
		break;
	case EBKFriend::Amirbek:
		SetActorScale3D(FVector(1.0f));
		MaxHP = 460.0f;
		break;
	case EBKFriend::Kamronbek:
		SetActorScale3D(FVector(1.04f));
		ShotDamage = 20.0f;
		ShotInterval = 0.75f;
		ShotRange = 4200.0f;
		Accuracy = 0.8f;
		break;
	}
	HP = MaxHP;
	const FString Model = FString::Printf(TEXT("/Game/Birkun/People/SK_Friend_%d"), static_cast<int32>(Who));
	BK::Dress(GetMesh(), *Model, *FString::Printf(TEXT("/Game/Birkun/Characters/MI_Friend_%d"), static_cast<int32>(Who)));
	static const TCHAR* const FaceNames[] = { TEXT("Asadbek"), TEXT("Aiti"), TEXT("Amirbek"), TEXT("Kamron") };
	if (!bFaceOn && static_cast<int32>(Who) < UE_ARRAY_COUNT(FaceNames))
	{
		bFaceOn = BK::WearFace(this, GetMesh(), *FString::Printf(TEXT("/Game/Birkun/People/SK_Friend_%d"), static_cast<int32>(Who)), FaceNames[static_cast<int32>(Who)]);
	}
	if (!bFaceOn)
	{
		FBKLook Look;
		Look.Seed = 0.1f + 0.2f * static_cast<int32>(Who);
		Look.Dark = 0.95f;
		Look.Skin = FVector2f(0.55f, 0.42f);
		switch (Who)
		{
		case EBKFriend::Skripach:
			Look.Face = 3;
			Look.Top = TEXT("buttonOpen_blazer");
			Look.Legs = TEXT("slacks_belt");
			Look.Jacket = FLinearColor(0.012f, 0.012f, 0.014f);
			Look.Trousers = FLinearColor(0.012f, 0.012f, 0.014f);
			Look.Shirt = FLinearColor(0.60f, 0.60f, 0.58f);
			Look.Hair = 2;
			break;
		case EBKFriend::Aiti:
			Look.Face = 3;
			Look.Top = TEXT("crewneck");
			Look.Legs = TEXT("jeansLong");
			Look.Shoes = TEXT("loafers");
			Look.Shirt = FLinearColor(0.10f, 0.12f, 0.15f);
			Look.Hair = 0;
			Look.Beard = 1;
			Look.Build = 2;
			break;
		case EBKFriend::Amirbek:
			Look.Face = 4;
			Look.Build = 1;
			Look.Top = TEXT("buttonOpen");
			Look.Legs = TEXT("jeans_belt");
			Look.Shirt = FLinearColor(0.16f, 0.025f, 0.02f);
			Look.Hair = 0;
			Look.Beard = 2;
			break;
		case EBKFriend::Kamronbek:
			Look.Face = 2;
			Look.Top = TEXT("turtleneck_blazer");
			Look.Legs = TEXT("jeansLong_belt");
			Look.Jacket = FLinearColor(0.03f, 0.075f, 0.035f);
			Look.Shirt = FLinearColor(0.02f, 0.045f, 0.022f);
			Look.Hair = 0;
			Look.Beard = 0;
			break;
		}
		if (BKPeople::Dress(GetMesh(), Look))
		{
			BKPeople::Give(Gun, GetMesh());
		}
	}
	static const EBKItem Arms[4] = { EBKItem::Smg, EBKItem::Carbine, EBKItem::Shotgun, EBKItem::Rifle };
	GunId = static_cast<int32>(Arms[static_cast<int32>(Who) % 4]);
	const FBKGun& Spec = FBKGun::Get(GunId);
	Mag = Spec.Mag;
	Gun->SetStaticMesh(BKAsset::Mesh(Spec.Path()));
	Flash->SetRelativeLocation(Spec.Muzzle + FVector(0, 12, 0));
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		Body->Stance = 1;
		Body->Guard = Spec.Guard;
	}
}

FString ABKFriend::GetFriendName() const
{
	switch (Who)
	{
	case EBKFriend::Skripach: return TEXT("Асадбек «Скрипач»");
	case EBKFriend::Aiti: return TEXT("Асадбек «Айти»");
	case EBKFriend::Amirbek: return TEXT("Амирбек");
	default: return TEXT("Камронбек");
	}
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
	ABKHero* Hero = Director ? Director->GetHero() : nullptr;
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		const bool bBusy = Enemy.IsValid() && !Enemy->IsDead();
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
	if (Now >= NextShot && Enemy.IsValid() && !Enemy->IsDead())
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

	// help a wounded friend, otherwise stay near the hero
	for (ABKFriend* Other : Director->GetFriends())
	{
		if (IsValid(Other) && Other != this && Other->IsDown() && FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < 1500.0f && (!Best || BestDistance > 500.0f))
		{
			AI->MoveToActor(Other, 90.0f, true, true, true);
			return;
		}
	}

	ABKHero* Hero = Director->GetHero();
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
	ABKInfected* Victim = Enemy.Get();
	if (!Victim)
	{
		return;
	}

	const FBKGun& Spec = FBKGun::Get(GunId);
	const FVector Muzzle = Gun->GetComponentTransform().TransformPosition(Spec.Muzzle);
	const FVector Aim = Victim->GetActorLocation() + FVector(0, 0, 35);
	const float Distance = FVector::Dist(Muzzle, Aim);

	// friends do not shoot through the hero
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		if (ABKHero* Hero = Director->GetHero())
		{
			if (FMath::PointDistToSegment(Hero->GetActorLocation(), Muzzle, Aim) < 60.0f)
			{
				return;
			}
		}
	}

	const bool bHit = FMath::FRand() < Accuracy * FMath::GetMappedRangeValueClamped(FVector2D(500.0f, ShotRange), FVector2D(1.0f, 0.6f), Distance);
	const FVector End = bHit ? Aim : Aim + FMath::VRand() * 90.0f;
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		Fx->Tracer(Muzzle, End);
		Fx->Puff(Muzzle + GetActorForwardVector() * 6.0f, FLinearColor(1.0f, 0.62f, 0.25f, 1.0f), 12.0f, 60.0f, 0.05f, FVector::ZeroVector, 18.0f);
		if (bHit)
		{
			Fx->Impact(End, (Muzzle - End).GetSafeNormal(), true);
		}
	}
	LastShot = GetWorld()->GetTimeSeconds();
	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (Body)
	{
		Body->Flinch(-GetActorForwardVector(), 3.0f);
	}
	if (--Mag <= 0)
	{
		Mag = Spec.Mag;
		ReloadUntil = LastShot + 2.2;
		if (Body)
		{
			Body->Play(TEXT("Rifle/MM_Rifle_Reload"), 1.0f);
		}
		BKAsset::Play(this, TEXT("Reload"), GetActorLocation(), 0.35f, 1.0f, 1500.0f);
	}
	Flash->SetVisibility(true);
	FlashOff = GetWorld()->GetTimeSeconds() + 0.05;
	BKAsset::Play(this, *(FString(TEXT("Shot")) + Spec.Sound), Muzzle, 0.4f, FMath::FRandRange(0.94f, 1.06f), 9000.0f);
	if (bHit)
	{
		Victim->Wound(ShotDamage, (End - Muzzle).GetSafeNormal(), false, this);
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
	ABKHero* Hero = Director->GetHero();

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
		bool bNeeded = BK::Usable(Hero) && Hero->GetHPPercent() < 0.75f;
		for (ABKFriend* It : Director->GetFriends())
		{
			bNeeded |= IsValid(It) && !It->IsDown() && It->GetHPPercent() < 0.6f;
		}
		if (bNeeded)
		{
			if (BK::Usable(Hero))
			{
				Hero->Heal(110.0f);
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
	if (bDown || bRiding || !DamageCauser || !DamageCauser->IsA<ABKInfected>())
	{
		return 0.0f;
	}
	HP -= Damage;
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(GetActorLocation() - DamageCauser->GetActorLocation(), 14.0f);
	}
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
	Enemy.Reset();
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
	Gun->SetVisibility(!bDown);
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void ABKFriend::Ride(AActor* InCar, USceneComponent* Seat, const FVector& At)
{
	bRiding = true;
	Enemy.Reset();
	Flash->SetVisibility(false);
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	AttachToComponent(Seat, FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(At + FVector(0, 0, 92.0f * GetActorScale3D().Z));
	SetActorRelativeRotation(FRotator::ZeroRotator);
	Gun->SetVisibility(false);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Seat;
	}
}

void ABKFriend::GetOff(const FVector& Where, float InYaw)
{
	bRiding = false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(Where + FVector(0, 0, 45), FRotator(0.0f, InYaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorEnableCollision(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Gun->SetVisibility(true);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
	}
}

// ---------------------------------------------------------------- Echo

ABKEcho::ABKEcho()
{
	PrimaryActorTick.bCanEverTick = true;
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

void ABKEcho::Throw(const FVector& Velocity)
{
	Speed = Velocity;
	if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_Phone.M_Phone"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Body->SetMaterial(0, Skin);
	}
	SetLifeSpan(11.0f);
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
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			Director->AlertAround(GetActorLocation(), 3200.0f);
		}
	}
	Glow->SetIntensity(FMath::Fmod(Now, 0.5) < 0.25 ? 90.0f : 25.0f);
}

// ---------------------------------------------------------------- Director

static TWeakObjectPtr<ABKDirector> GBKDirector;

ABKDirector::ABKDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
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
	MaxAlive = FMath::Min(MaxAlive, 20);	// every one of them is a heavy scanned person
	GBKDirector = this;
	const double Now = GetWorld()->GetTimeSeconds();
	NextHorde = Now + 50.0;
	NextSpecial = Now + 35.0;
	NextAmbient = Now + 1.0;

	Boot();
	ABKTest::Start(GetWorld());
}

void ABKDirector::Say(const FString& InText, float Seconds)
{
	Message = InText;
	MessageUntil = GetWorld()->GetRealTimeSeconds() + Seconds;
}

void ABKDirector::SpawnFriends()
{
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Side = Hero->GetActorRightVector() * (i % 2 ? 90.0f : -90.0f) - Hero->GetActorForwardVector() * (30.0f + 90.0f * (i / 2));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ABKFriend* Friend = GetWorld()->SpawnActor<ABKFriend>(ABKFriend::StaticClass(), Hero->GetActorLocation() + Side, Hero->GetActorRotation(), Params))
		{
			Friend->Setup(static_cast<EBKFriend>(i));
			Friends.Add(Friend);
		}
	}
}

bool ABKDirector::FindSpawnPoint(float MinDistance, float MaxDistance, FVector& Out) const
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !Hero.IsValid())
	{
		return false;
	}
	const FVector Origin = Hero->GetActorLocation();
	const FVector EyeAt = Origin + FVector(0, 0, 60);
	const FVector View = Hero->GetControlRotation().Vector();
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
		if (bWild)
		{
			// the rest of the city has no navigation mesh: any open ground is good
			FHitResult Floor;
			FCollisionQueryParams Down(SCENE_QUERY_STAT(BKFloor), false, Hero.Get());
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
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSpawn), false, Hero.Get());
		// a roof above means the point is inside a building
		if (GetWorld()->LineTraceTestByChannel(Point.Location + FVector(0, 0, 30000), Point.Location + FVector(0, 0, 260), ECC_Visibility, Params))
		{
			continue;
		}
		const FVector Head = Point.Location + FVector(0, 0, 150);
		const bool bBehind = FVector::DotProduct((Head - EyeAt).GetSafeNormal(), View) < 0.25f;
		const bool bUnseen = bBehind || GetWorld()->LineTraceTestByChannel(EyeAt, Head, ECC_Visibility, Params);
		// never appear in front of the player, unless far away
		if (bUnseen || (i > 12 && Distance > 3500.0f))
		{
			Out = Point.Location;
			return true;
		}
	}
	return false;
}

ABKInfected* ABKDirector::SpawnInfected(EBKInfectedType InType, bool bHunting, float MinDistance, float MaxDistance)
{
	FVector Point;
	if (Infected.Num() >= MaxAlive || !FindSpawnPoint(MinDistance, MaxDistance, Point))
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ABKInfected* New = GetWorld()->SpawnActor<ABKInfected>(ABKInfected::StaticClass(), Point + FVector(0, 0, 100.0f), FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Params);
	if (New)
	{
		New->Setup(InType, bHunting);
		Infected.Add(New);
	}
	return New;
}

void ABKDirector::OnInfectedDied(ABKInfected* Who)
{
	++Kills;
	Infected.Remove(Who);
	Bodies.RemoveAll([](const TWeakObjectPtr<ABKInfected>& It) { return !It.IsValid(); });
	Bodies.Add(Who);
	if (Bodies.Num() > 22)
	{
		Bodies[0]->Destroy();
		Bodies.RemoveAt(0);
	}
}

void ABKDirector::AlertAround(const FVector& Location, float Radius)
{
	for (ABKInfected* It : Infected)
	{
		if (IsValid(It) && FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(Radius))
		{
			It->Alert();
		}
	}
}

void ABKDirector::ClearFar(float Distance)
{
	if (!Hero.IsValid())
	{
		return;
	}
	const TArray<ABKInfected*> Copy = Infected;
	for (ABKInfected* It : Copy)
	{
		if (IsValid(It) && FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) > Distance)
		{
			Infected.Remove(It);
			It->Destroy();
		}
	}
}

void ABKDirector::UpdateProgress()
{
	const double Now = GetWorld()->GetTimeSeconds();

	if (bFinale)
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt32(FinaleEnd - Now));
		Objective = FString::Printf(TEXT("Камронбек открывает ворота метро: %d сек"), Left);
		if (Wave == 0 && Left < FinaleSeconds * 0.55f)
		{
			Wave = 1;
			HordeLeft += 8;
			for (int32 i = 0; i < 4; ++i)
			{
				SpawnInfected(i == 0 ? EBKInfectedType::Strong : EBKInfectedType::Runner, true, 2000.0f, 6000.0f);
			}
			Talk(TEXT("Амирбек"), TEXT("Они бегут со всех сторон! Не стойте на месте!"));
		}
		if (Wave == 1 && Left < 25)
		{
			Wave = 2;
			Talk(TEXT("Камронбек"), TEXT("Привод пошёл! Ещё немного, держитесь!"));
		}
		if (Left <= 0)
		{
			bFinale = false;
			bVictory = true;
			EndingAt = GetWorld()->GetRealTimeSeconds() + 5.0;
			HordeLeft = 0;
			Objective = TEXT("Все в метро!");
			Say(TEXT("Ворота открыты! Все вниз!"), 6.0f);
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
	const float Distance = FVector::Dist2D(Hero->GetActorLocation(), ObjectiveLocation);
	const bool bLast = NextCheckpoint == Checkpoints.Num() - 1;
	Objective = FString::Printf(TEXT("%s: %d м"), bLast ? TEXT("Дойдите до метро") : TEXT("Дойдите до убежища"), FMath::RoundToInt(Distance / 100.0f));

	if (Distance < 700.0f)
	{
		++NextCheckpoint;
		Hero->Heal(1000.0f);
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
			Say(TEXT("Держите площадь!"), 5.0f);
			TalkAt(NextCheckpoint - 1);
		}
		else
		{
			NextHorde = Now + 45.0;
			NextSpecial = Now + 30.0;
			Say(TEXT("Убежище. Игра сохранена"));
			TalkAt(NextCheckpoint - 1);
			Save->Place = NextCheckpoint;
			Save->Write();
		}
	}
}

void ABKDirector::OnHeroReturned()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bFinale)
	{
		// the last stand starts over
		bFinale = false;
		NextCheckpoint = Checkpoints.Num() - 1;
	}
	const int32 Home = FMath::Clamp(NextCheckpoint - 1, 0, Checkpoints.Num() - 1);
	if (Home > 0)
	{
		Hero->TeleportTo(Checkpoints[Home] + FVector(0, 0, 110), Hero->GetActorRotation(), false, true);
	}

	// give the team a moment to breathe
	const TArray<ABKInfected*> Left = Infected;
	for (ABKInfected* It : Left)
	{
		if (IsValid(It) && FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation()) < 4500.0f)
		{
			It->Destroy();
		}
	}
	HordeLeft = 0;
	NextHorde = Now + 40.0;
	NextSpecial = Now + 35.0;
	for (ABKFriend* It : Friends)
	{
		if (IsValid(It))
		{
			It->Heal(1000.0f);
		}
	}
	Say(TEXT("Вы вернулись к последнему убежищу"), 4.0f);
}

void ABKDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Real = FPlatformTime::Seconds();
	if (Real >= NextReport)
	{
		if (ReportFrame > 0)
		{
			UE_LOG(LogTemp, Display, TEXT("BirKun: fps %.1f, infected %d, kills %d, checkpoint %d, hero hp %.0f%%, horde left %d"), (GFrameCounter - ReportFrame) / (10.0 + Real - NextReport), Infected.Num(), Kills, NextCheckpoint, Hero.IsValid() ? Hero->GetHPPercent() * 100.0f : 0.0f, HordeLeft);
		}
		NextReport = Real + 10.0;
		ReportFrame = GFrameCounter;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	Hero = Cast<ABKHero>(UGameplayStatics::GetPlayerPawn(this, 0));

	Infected.RemoveAll([](const ABKInfected* It) { return !IsValid(It) || It->IsDead(); });
	Echoes.RemoveAll([](const TWeakObjectPtr<AActor>& It) { return !It.IsValid(); });

	Targets.Reset();
	const bool bMenu = Screen == EBKScreen::Main || Screen == EBKScreen::Intro || (Back == EBKScreen::Main && Screen != EBKScreen::None);
	if (BK::Usable(Hero.Get()) && !Hero->IsFlying() && !bMenu)
	{
		Targets.Add(Hero.Get());
	}
	for (ABKFriend* It : Friends)
	{
		if (IsValid(It) && !It->IsDown())
		{
			Targets.Add(It);
		}
	}
	Targets.Append(Echoes);

	if (!Hero.IsValid())
	{
		return;
	}
	if (!bRearmedMap)
	{
		bRearmedMap = true;
		// pickups of the template give way to ours
		TArray<AActor*> Old;
		UGameplayStatics::GetAllActorsOfClass(this, AShooterPickup::StaticClass(), Old);
		for (AActor* It : Old)
		{
			It->Destroy();
		}
		for (TObjectIterator<UUserWidget> It; It; ++It)
		{
			if (It->GetWorld() == GetWorld() && It->IsInViewport())
			{
				It->SetVisibility(ESlateVisibility::Collapsed);		// only hidden: the template still writes to it
			}
		}
	}
	if (bMenu || Screen == EBKScreen::Ending)
	{
		if (Now >= NextAmbient && Infected.Num() < 14)
		{
			NextAmbient = Now + 0.5;
			SpawnInfected(EBKInfectedType::Common, false, 1200.0f, 6000.0f);
		}
		NextHorde = Now + 50.0;
		NextSpecial = Now + 35.0;
		return;
	}
	if (bTour)
	{
		bTour = false;
		Hero->SetFly(true);
	}
	if (Hero->IsFlying())
	{
		NextHorde = FMath::Max(NextHorde, Now + 15.0);
		Objective = FString();
		HordeLeft = 0;
		return;
	}
	if (bMoveHero)
	{
		bMoveHero = false;
		if (Checkpoints.IsValidIndex(NextCheckpoint - 1))
		{
			Hero->TeleportTo(Checkpoints[NextCheckpoint - 1] + FVector(0, 0, 110), Hero->GetActorRotation(), false, true);
		}
	}
	if (!bGreeted)
	{
		bGreeted = true;
		Say(TEXT("Глава 1. Стакан кофе"), 6.0f);
		if (NextCheckpoint <= 1)
		{
			TalkAt(0);
		}
	}
	if (LastHero != Hero)
	{
		const bool bReturned = !Friends.IsEmpty();
		LastHero = Hero;
		if (bReturned)
		{
			OnHeroReturned();
		}
	}
	if (Friends.IsEmpty())
	{
		SpawnFriends();
	}
	if (bVictory)
	{
		if (GetWorld()->GetRealTimeSeconds() >= EndingAt)
		{
			Open(EBKScreen::Ending);
		}
		return;
	}
	if (Hero->IsDead())
	{
		return;
	}

	UpdateProgress();
	if (bVictory)
	{
		return;
	}

	// remove the ones left far behind
	const TArray<ABKInfected*> Left = Infected;
	for (ABKInfected* It : Left)
	{
		if (IsValid(It) && FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation()) > 11000.0f)
		{
			It->Destroy();
		}
	}

	// wandering infected around the route
	if (Now >= NextAmbient)
	{
		NextAmbient = Now + 0.8;
		if (Infected.Num() < 12)
		{
			SpawnInfected(EBKInfectedType::Common, false, 2500.0f, 7000.0f);
		}
	}

	// hordes
	if (Now >= NextHorde)
	{
		HordeLeft = bFinale ? HordeSize + 4 : HordeSize;
		NextHorde = Now + (bFinale ? 24.0 : FMath::FRandRange(60.0f, 85.0f));
		if (!bFinale)
		{
			Say(TEXT("Слышите? Они идут!"), 3.5f);
		}
	}
	for (int32 i = 0; i < 2 && HordeLeft > 0; ++i)
	{
		if (SpawnInfected(EBKInfectedType::Common, true, 2200.0f, 5000.0f))
		{
			--HordeLeft;
		}
	}

	// special infected
	if (Now >= NextSpecial)
	{
		NextSpecial = Now + FMath::FRandRange(38.0f, 55.0f);
		SpawnInfected(FMath::RandBool() ? EBKInfectedType::Runner : EBKInfectedType::Strong, true, 2500.0f, 5500.0f);
	}
}

// ---------------------------------------------------------------- HUD

void ABKHUD::Text(const FString& InText, float X, float Y, int32 Size, const FLinearColor& Color, bool bCenter, bool bBold)
{
	if (!Font)
	{
		Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
		if (!Font && GEngine)
		{
			Font = GEngine->GetLargeFont();
		}
	}
	if (!Font)
	{
		return;
	}
	const FSlateFontInfo Info = FontOf(Size, bBold);
	const float TextW = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, Info).X;
	FCanvasTextItem Item(FVector2D(bCenter ? X - TextW * 0.5f : X, Y), FText::FromString(InText), Font, Color);
	Item.SlateFontInfo = Info;
	Item.BlendMode = SE_BLEND_Translucent;
	if (!bInk)
	{
		Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f * Color.A), FVector2D(1.5f, 1.5f));
	}
	Canvas->DrawItem(Item);
}

/** The real size of the letters, so that they stay sharp */
FSlateFontInfo ABKHUD::FontOf(int32 Size, bool bBold) const
{
	return FSlateFontInfo(Font, FMath::Max(6.0f, Canvas->SizeY / 1080.0f * Size * (bBold ? 0.98f : 0.94f)), bBold ? FName("Bold") : FName("Regular"));
}

void ABKHUD::Bar(float X, float Y, float W, float H, float Percent, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X - 2, Y - 2, W + 4, H + 4);
	DrawRect(Color, X, Y, W * FMath::Clamp(Percent, 0.0f, 1.0f), H);
}

void ABKHUD::DrawHUD()
{
	Super::DrawHUD();
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Canvas || !Director)
	{
		return;
	}
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float S = H / 1080.0f;
	const FLinearColor White(0.95f, 0.95f, 0.92f);
	const double Now = GetWorld()->GetRealTimeSeconds();
	const ABKHero* Flyer = Director->GetHero();

	if (DrawScreen(Director))
	{
		return;
	}

	// the city plan is made from open data, its licence asks for this line
	if (Director->bVictory || GetWorld()->GetTimeSeconds() < 14.0f)
	{
		Text(TEXT("План города: © OpenStreetMap contributors (ODbL)"), W * 0.5f, H - 34.0f * S, 10, FLinearColor(0.75f, 0.77f, 0.8f, 0.9f), true);
	}

	if (Flyer && Flyer->IsFlying())
	{
		const FVector At = Flyer->GetActorLocation();
		Text(FString::Printf(TEXT("НОКЛИП    скорость %.0f м/с    высота %.0f м    место %.0f, %.0f"), Flyer->GetFlySpeed() / 100.0f, At.Z / 100.0f, At.X / 100.0f, -At.Y / 100.0f), W * 0.5f, 40 * S, 14, FLinearColor(1.0f, 0.8f, 0.45f), true);
		Text(TEXT("W A S D лететь   Пробел / Ctrl вверх, вниз   Shift быстрее   колесо скорость   Tab следующее место   T фонарь   N выйти"), W * 0.5f, H - 70 * S, 12, White, true, false);
		if (Now < Flyer->NoteUntil)
		{
			Text(Flyer->Note, W * 0.5f, H * 0.2f, 24, White, true);
		}
		return;
	}
	DrawTalk(Director);

	// objective and message
	Text(Director->Objective, W * 0.5f, 78 * S, 17, White, true);
	if (Now < Director->MessageUntil)
	{
		Text(Director->Message, W * 0.5f, H * 0.24f, 30, FLinearColor(1.0f, 0.8f, 0.45f), true);
	}

	// objective marker
	if (!Director->bVictory && !Director->bFinale && !Director->ObjectiveLocation.IsZero())
	{
		const FVector P = Project(Director->ObjectiveLocation + FVector(0, 0, 350));
		if (P.Z > 0.0f)
		{
			const float X = FMath::Clamp(P.X, 40.0f, W - 40.0f);
			const float Y = FMath::Clamp(P.Y, 130.0f * S, H * 0.8f);
			DrawRect(FLinearColor(0.35f, 0.85f, 1.0f, 0.9f), X - 5, Y - 5, 10, 10);
		}
	}

	// pages of the diary that are still not read
	if (const ABKHero* Me = Director->GetHero())
	{
		for (TActorIterator<ABKNote> It(GetWorld()); It; ++It)
		{
			if (Director->Save && (Director->Save->Pages & (1 << It->Page)) == 0 && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 2600.0f)
			{
				const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 45));
				if (P.Z > 0.0f)
				{
					Text(TEXT("Лист дневника"), P.X, P.Y, 10, FLinearColor(1.0f, 0.86f, 0.55f), true);
				}
			}
		}
	}

	// friends
	float Y = H - 345.0f * S;
	for (const ABKFriend* It : Director->GetFriends())
	{
		if (!IsValid(It))
		{
			continue;
		}
		const FLinearColor Color = It->GetFriendColor();
		Text(It->GetFriendName() + (It->IsDown() ? TEXT(" ранен!") : TEXT("")), 40 * S, Y, 12, It->IsDown() ? FLinearColor(1, 0.3f, 0.25f) : White, false);
		Bar(40 * S, Y + 22 * S, 190 * S, 7 * S, It->IsDown() ? It->GetRevivePercent() : It->GetHPPercent(), It->IsDown() ? White : Color);
		Y += 48 * S;

		const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 118));
		if (P.Z > 0.0f)
		{
			Text(It->GetFriendName(), P.X, P.Y, 10, Color, true);
			if (It->IsDown())
			{
				Text(TEXT("Подойдите, чтобы поднять"), P.X, P.Y + 20 * S, 10, FLinearColor(1, 0.35f, 0.3f), true);
			}
		}
	}

	if (const ABKHero* Hero = Director->GetHero())
	{
		DrawGuns(Hero, W, H, S);
		if (Hero->IsDead())
		{
			Text(TEXT("Вы погибли"), W * 0.5f, H * 0.42f, 26, FLinearColor(1, 0.3f, 0.25f), true);
		}
		if (Hero->IsInMetro())
		{
			DrawMetro(Hero, W, H, S);
		}
	}

	Text(FString::Printf(TEXT("Заражённых убито: %d"), Director->Kills), W - 260 * S, 40 * S, 12, White, false);
}

void ABKHUD::DrawGuns(const ABKHero* Hero, float W, float H, float S)
{
	const FLinearColor White(0.95f, 0.95f, 0.92f), Grey(0.62f, 0.63f, 0.62f), Blue(0.35f, 0.85f, 1.0f);
	const double Now = GetWorld()->GetRealTimeSeconds();
	const FBKGun* Gun = Hero->GetGun();
	ABKCar* Car = Hero->GetCar();

	// pain at the edges of the screen, stronger on the side of the hit
	if (Hero->Hurt > 0.01f || Hero->GetHPPercent() < 0.25f)
	{
		const float Force = FMath::Max(Hero->Hurt, Hero->GetHPPercent() < 0.25f ? 0.28f + 0.1f * FMath::Sin(static_cast<float>(FMath::Fmod(Now, 100.0)) * 5.0f) : 0.0f);
		for (int32 i = 0; i < 10; ++i)
		{
			const float Wide = W * 0.012f * (i + 1);
			const FLinearColor Red(0.45f, 0.0f, 0.0f, 0.055f * Force);
			DrawRect(Red, 0, 0, Wide, H);
			DrawRect(Red, W - Wide, 0, Wide, H);
			DrawRect(Red, 0, 0, W, Wide * 0.6f);
			DrawRect(Red, 0, H - Wide * 0.6f, W, Wide * 0.6f);
		}
	}

	// the glass of the scope
	if (Hero->bScoped)
	{
		const float R = H * 0.46f, CX = W * 0.5f, CY = H * 0.5f, Row = FMath::Max(2.0f, H / 260.0f);
		for (float Y = 0.0f; Y < H; Y += Row)
		{
			const float D = FMath::Abs(Y + Row * 0.5f - CY);
			const float Half = D < R ? FMath::Sqrt(R * R - D * D) : 0.0f;
			DrawRect(FLinearColor(0, 0, 0, 1), 0, Y, CX - Half, Row + 1.0f);
			DrawRect(FLinearColor(0, 0, 0, 1), CX + Half, Y, W - CX - Half, Row + 1.0f);
		}
		DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - R, CY - 0.75f, R * 2.0f, 1.5f);
		DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - 0.75f, CY - R, 1.5f, R * 2.0f);
		for (int32 i = 1; i < 5; ++i)
		{
			DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - 9.0f * S, CY + i * R * 0.12f, 18.0f * S, 1.5f);
		}
	}
	else if (!Car && !Hero->IsDead() && !Hero->IsInMetro() && Hero->AimAlpha < 0.55f)
	{
		const float Gap = (7.0f + (Gun ? Gun->Spread * 5.5f : 3.0f) + Hero->Bloom * 11.0f + static_cast<float>(Hero->GetVelocity().Size2D()) * 0.018f) * S;
		const float Long = 11.0f * S, Thin = FMath::Max(1.5f, 2.0f * S);
		const FLinearColor Line(0.95f, 0.95f, 0.92f, 0.85f * (1.0f - Hero->AimAlpha * 1.8f));
		DrawRect(Line, W * 0.5f - Gap - Long, H * 0.5f - Thin * 0.5f, Long, Thin);
		DrawRect(Line, W * 0.5f + Gap, H * 0.5f - Thin * 0.5f, Long, Thin);
		DrawRect(Line, W * 0.5f - Thin * 0.5f, H * 0.5f + Gap, Thin, Long);
		DrawRect(Line, W * 0.5f - Thin * 0.5f, H * 0.5f - Gap - Long, Thin, Long);
	}
	if (Hero->HitMark > 0.0f)
	{
		const FLinearColor Mark = Hero->bHitKill ? FLinearColor(1.0f, 0.2f, 0.12f, 1.0f) : Hero->bHitHead ? FLinearColor(1.0f, 0.75f, 0.2f, 1.0f) : White;
		for (const FVector2D Way : { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
		{
			DrawLine(W * 0.5f + Way.X * 8 * S, H * 0.5f + Way.Y * 8 * S, W * 0.5f + Way.X * 17 * S, H * 0.5f + Way.Y * 17 * S, Mark, 2.0f * S);
		}
	}

	// health and breath
	const float HP = Hero->GetHPPercent();
	Text(TEXT("Мирфайз"), 40 * S, H - 118 * S, 13, White, false);
	Bar(40 * S, H - 90 * S, 300 * S, 14 * S, HP, HP > 0.5f ? FLinearColor(0.35f, 0.8f, 0.3f) : HP > 0.25f ? FLinearColor(1.0f, 0.65f, 0.12f) : FLinearColor(0.95f, 0.16f, 0.1f));
	if (Hero->Stamina < 0.995f)
	{
		Bar(40 * S, H - 70 * S, 300 * S, 5 * S, Hero->Stamina, FLinearColor(0.75f, 0.78f, 0.8f));
	}

	if (Car)
	{
		Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(FMath::Abs(Car->GetKmh()))), W - 190 * S, H - 150 * S, 44, White, true);
		Text(TEXT("км/ч"), W - 190 * S, H - 82 * S, 13, Grey, true);
		Bar(W - 280 * S, H - 52 * S, 180 * S, 6 * S, Car->GetHealth(), Car->GetHealth() > 0.35f ? Blue : FLinearColor(1.0f, 0.3f, 0.15f));
	}
	else
	{
		// what is in the hands
		const float X = W - 330 * S;
		Text(Hero->GetHeldName(), X, H - 150 * S, 14, White, false);
		if (Gun)
		{
			Text(FString::Printf(TEXT("%d"), Hero->GetMag()), X, H - 128 * S, 30, Hero->GetMag() * 4 <= Gun->Mag ? FLinearColor(1.0f, 0.35f, 0.2f) : White, false);
			Text(Hero->GetReserve() < 0 ? FString(TEXT("/  без счёта")) : FString::Printf(TEXT("/  %d"), Hero->GetReserve()), X + 78 * S, H - 112 * S, 15, Grey, false);
		}
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bHas = i < 2 ? Hero->GetGunIn(i) >= 0 : i == 2 ? Hero->GetGrenades() > 0 : Hero->GetMedkits() > 0;
			const FString Name = i < 2 ? (bHas ? FString(FBKGun::Get(Hero->GetGunIn(i)).Name) : FString(TEXT("пусто"))) : i == 2 ? FString::Printf(TEXT("Граната x%d"), Hero->GetGrenades()) : FString::Printf(TEXT("Аптечка x%d"), Hero->GetMedkits());
			const FLinearColor Color = !bHas ? FLinearColor(0.35f, 0.36f, 0.37f) : Hero->GetHeld() == i ? FLinearColor(1.0f, 0.8f, 0.45f) : White;
			Text(FString::Printf(TEXT("%d  %s"), i + 1, *Name), X + (i % 2) * 165 * S, H - (68 - (i / 2) * 24) * S, 10, Color, false);
		}

		static const TCHAR* Names[3] = { TEXT("Z  Рывок"), TEXT("X  Телефон"), TEXT("C  Адреналин") };
		for (int32 i = 0; i < 3; ++i)
		{
			const float AX = W * 0.5f + (i - 1.5f) * 190.0f * S + 10 * S;
			const float Ready = Hero->GetAbilityReady(i);
			Text(Names[i], AX, H - 82 * S, 11, Ready >= 1.0f ? White : Grey, false);
			Bar(AX, H - 58 * S, 165 * S, 6 * S, Ready, Ready >= 1.0f ? Blue : FLinearColor(0.35f, 0.4f, 0.45f));
		}
		if (Hero->Near.IsValid() && !Hero->IsInMetro())
		{
			Text(Hero->Near->GetPrompt(Hero), W * 0.5f, H * 0.62f, 16, FLinearColor(1.0f, 0.86f, 0.55f), true);
		}
	}
	if (Now < Hero->NoteUntil)
	{
		Text(Hero->Note, W * 0.5f, H * 0.7f, 14, White, true);
	}
	if (GetWorld()->GetTimeSeconds() < 26.0f && !Car)
	{
		Text(TEXT("Shift бег   Ctrl присесть   ПКМ прицел   R перезарядка   V толкнуть   G выбросить   E взять / сесть / метро   1-4, Q, колесо: оружие   T фонарь   N ноклип   Esc меню"), W * 0.5f, H - 160.0f * S, 11, FLinearColor(0.85f, 0.87f, 0.88f), true);
	}
	if (Hero->Dark > 0.0f)
	{
		DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Hero->Dark / 0.8f, 0.0f, 1.0f)), 0, 0, W, H);
	}
}

void ABKHUD::DrawMetro(const ABKHero* Hero, float W, float H, float S)
{
	const int32 Count = Hero->Stations.Num();
	const float Wide = 620.0f * S, X = W * 0.5f - Wide * 0.5f, Y = H * 0.18f;
	DrawRect(FLinearColor(0.01f, 0.015f, 0.025f, 0.9f), X, Y, Wide, 520.0f * S);
	Text(TEXT("Ташкентский метрополитен"), W * 0.5f, Y + 18 * S, 20, FLinearColor(1.0f, 0.8f, 0.45f), true);
	Text(TEXT("Вверх / вниз: выбрать    Enter: ехать    E: закрыть"), W * 0.5f, Y + 62 * S, 11, FLinearColor(0.7f, 0.72f, 0.75f), true);
	const int32 First = FMath::Clamp(Hero->Choice - 5, 0, FMath::Max(0, Count - 11));
	for (int32 i = First; i < FMath::Min(Count, First + 11); ++i)
	{
		const ABKMetro* It = Hero->Stations[i];
		if (!IsValid(It))
		{
			continue;
		}
		const float Row = Y + (104 + (i - First) * 35) * S;
		if (i == Hero->Choice)
		{
			DrawRect(FLinearColor(0.12f, 0.22f, 0.34f, 0.95f), X + 20 * S, Row - 4 * S, Wide - 40 * S, 33 * S);
		}
		DrawRect(It->Line, X + 34 * S, Row + 5 * S, 14 * S, 14 * S);
		Text(It->Station, X + 64 * S, Row, 14, FLinearColor(0.95f, 0.95f, 0.92f), false);
		const float Far = static_cast<float>(FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation())) / 100000.0f;
		Text(Far < 0.15f ? FString(TEXT("вы здесь")) : FString::Printf(TEXT("%.1f км"), Far), X + Wide - 150 * S, Row, 13, FLinearColor(0.7f, 0.72f, 0.75f), false);
	}
}
