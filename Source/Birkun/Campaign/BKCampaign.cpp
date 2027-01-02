// Bir kun: campaign gameplay

#include "BKCampaign.h"
#include "BKEvening.h"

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
#include "BKRail.h"
#include "BKLife.h"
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

	void Glide(ACharacter* Who, bool bWant)
	{
		UCharacterMovementComponent* Move = Who->GetCharacterMovement();
		if (!Move || !Who->HasAuthority())
		{
			return;
		}
		if (bWant && Move->MovementMode == MOVE_Walking)
		{
			Move->bSweepWhileNavWalking = false;
			Move->SetMovementMode(MOVE_NavWalking);
		}
		else if (!bWant && Move->MovementMode == MOVE_NavWalking)
		{
			Move->SetMovementMode(MOVE_Walking);
		}
	}

	FVector Around(const ACharacter* Who, const FVector& Target, float Stop, float Side)
	{
		FVector Way = Target - Who->GetActorLocation();
		Way.Z = 0.0;
		if (Way.Size() < Stop)
		{
			return FVector::ZeroVector;
		}
		Way.Normalize();
		const FVector From = Who->GetActorLocation() - FVector(0, 0, 18);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSteer), false, Who);
		for (const float Turn : { 0.0f, 32.0f * Side, -32.0f * Side, 68.0f * Side, -68.0f * Side, 105.0f * Side })
		{
			const FVector Try = Way.RotateAngleAxis(Turn, FVector::UpVector);
			if (!Who->GetWorld()->SweepTestByChannel(From, From + Try * 170.0f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(28.0f), Params))
			{
				return Try;
			}
		}
		return -Way;
	}

	void Steer(ACharacter* Who, const FVector& Target, float Stop, float Side)
	{
		const FVector Way = Around(Who, Target, Stop, Side);
		if (!Way.IsZero())
		{
			Who->AddMovementInput(Way);
		}
	}
}

// ---------------------------------------------------------------- Infected

ABKInfected::ABKInfected()
{
	PrimaryActorTick.bCanEverTick = true;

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
	Move->RotationRate = FRotator(0.0f, 330.0f, 0.0f);
	Move->bRequestedMoveUseAcceleration = true;
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 170.0f;
	Move->MaxWalkSpeed = 80.0f;
	Move->MaxAcceleration = 900.0f;
	Move->BrakingDecelerationWalking = 700.0f;
	Move->MaxStepHeight = 48.0f;
	Move->SetWalkableFloorAngle(52.0f);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);		// bullets look at the bones themselves, physics wakes up at death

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
	DOREPLIFETIME(ABKInfected, bRisen);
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
	if (IsLying())
	{
		Lay();
	}
	NextThink = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.0f, 0.4f);
	NextGrowl = GetWorld()->GetTimeSeconds() + FMath::FRandRange(1.0f, 9.0f);
	Way = FMath::RandBool() ? 1.0f : -1.0f;
	Slot = FMath::FRandRange(-80.0f, 80.0f);
	StuckAt = GetWorld()->GetTimeSeconds() + 1.0;
	GetMesh()->bEnableUpdateRateOptimizations = true;
	bFlank = FMath::FRand() < 0.55f;
	NextGoal = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.0f, 3.0f);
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
	SeenAt = GetWorld()->GetTimeSeconds() + 25.0;
	const float Luck = FMath::FRand();
	Birth.Gait = InType == EBKInfectedType::Runner ? 2 : InType == EBKInfectedType::Strong ? 1 : bInHunting ? (Luck < 0.18f ? 0 : Luck < 0.55f ? 1 : 2) : (Luck < 0.42f ? 0 : Luck < 0.78f ? 1 : 2);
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

void ABKInfected::Born(int32 Seed, uint8 Gait)
{
	if (Seed > 0)
	{
		Birth.Seed = Seed;
	}
	Birth.Gait = Gait;
	Birth.Lies = 0;
	OnRep_Birth();
}

/** Somebody bitten stands up: the same face and clothes */
void ABKInfected::Turned(int32 Seed)
{
	Setup(EBKInfectedType::Common, true);
	Birth.Seed = Seed;
	Birth.Gait = 2;
	Birth.Lies = static_cast<uint8>(FMath::RandRange(1, 3));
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
	switch (Birth.Type)
	{
	case EBKInfectedType::Common:
		HuntSpeed = Birth.Gait == 0 ? Dice.FRandRange(135.0f, 190.0f) : Birth.Gait == 1 ? Dice.FRandRange(300.0f, 400.0f) : Dice.FRandRange(430.0f, 560.0f);
		SetActorScale3D(FVector(Dice.FRandRange(0.94f, 1.04f)));
		break;
	case EBKInfectedType::Runner:
		HuntSpeed = Dice.FRandRange(610.0f, 680.0f);
		SetActorScale3D(FVector(Dice.FRandRange(0.95f, 1.02f)));
		break;
	case EBKInfectedType::Strong:
		HuntSpeed = 430.0f;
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
		Body->Seed = 0.1f + 9.7f * FMath::Frac(Birth.Seed * 0.00017);
		StrollSpeed = UBKAnim::Shamble(Body->Seed);
		if (IsLying())
		{
			Lay();
		}
	}
	GetCharacterMovement()->MaxWalkSpeed = bHunting ? HuntSpeed : StrollSpeed;
}

void ABKInfected::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (End.bDead)
	{
		if (!bPool && bCarried && GetWorld()->GetTimeSeconds() > PoolAt + 1.4)
		{
			bPool = true;
		}
		if (!bPool && bFallen && !bCarried && GetWorld()->GetTimeSeconds() > PoolAt)
		{
			bPool = true;
			ABKFx::Pool(GetWorld(), GetMesh()->GetBoneLocation(End.bHead ? FName("head") : FName("spine_03")), FMath::FRandRange(55.0f, 95.0f), 90.0f);
		}
		if (bPool && GetWorld()->GetTimeSeconds() > PoolAt + 2.6)
		{
			// lies still: costs nothing any more
			SetActorTickEnabled(false);
			GetMesh()->PutAllRigidBodiesToSleep();
			GetMesh()->bNoSkeletonUpdate = true;
			GetMesh()->SetComponentTickEnabled(false);
			GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			TArray<USceneComponent*> Kids;
			GetMesh()->GetChildrenComponents(true, Kids);
			for (USceneComponent* It : Kids)
			{
				It->SetComponentTickEnabled(false);
			}
		}
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextCare)
	{
		NextCare = Now + FMath::FRandRange(0.35f, 0.6f);
		Care();
	}

	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (HasAuthority())
	{
		bReach = bHunting && Target.IsValid() && FVector::DistSquared(Target->GetActorLocation(), GetActorLocation()) < FMath::Square(900.0f);
	}
	if (Body)
	{
		Body->bReach = bReach;
		Body->AimYaw = Face.IsZero() ? 0.0f : -static_cast<float>(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, (Face - GetActorLocation()).Rotation().Yaw));
	}
	if (IsLying())
	{
		if (HasAuthority() && Now >= NextThink)
		{
			NextThink = Now + 0.25;
			const ABKHero* Near = BK::Closest(this, GetActorLocation(), false);
			if (bHunting || (Near && FVector::DistSquared(Near->GetActorLocation(), GetActorLocation()) < FMath::Square(420.0f + 60.0f * FMath::Abs(Slot) / 10.0f)))
			{
				MulticastRise(0);
				bHunting = true;
				SeenAt = Now + 10.0;
			}
		}
		return;
	}
	if (Now >= NextGrowl)
	{
		const bool bAngry = bHunting || bReach;
		NextGrowl = Now + (bAngry ? FMath::FRandRange(2.5f, 7.0f) : FMath::FRandRange(6.0f, 16.0f));
		const bool bBig = Birth.Type == EBKInfectedType::Strong;
		BKAsset::Play(this, bAngry && FMath::FRand() < 0.6f ? TEXT("Snarl") : TEXT("Growl"), GetActorLocation() + FVector(0, 0, 60), bAngry ? 0.75f : 0.5f, bBig ? 0.72f : FMath::FRandRange(0.84f, 1.14f), bBig ? 5000.0f : 3200.0f);
	}
	if (Now < StunUntil || !HasAuthority())
	{
		StuckAt = Now;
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
	Roam(Now);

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
			StrikeAt = Now + 0.32;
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
	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (Body && !End.bDead)
	{
		Body->Claw(Which % 3, Birth.Type == EBKInfectedType::Strong ? 0.95f : 1.1f);
		BKAsset::Play(this, TEXT("Snarl"), GetActorLocation() + FVector(0, 0, 60), 0.8f, Birth.Type == EBKInfectedType::Strong ? 0.75f : FMath::FRandRange(0.9f, 1.15f), 3000.0f);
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

void ABKInfected::Lay()
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Zombie;
		Body->Play(*FString::Printf(TEXT("Zombie/Up0%d"), Birth.Lies), 0.0f, true, true, 0.0f, 0.02f);
	}
}

void ABKInfected::MulticastRise_Implementation(uint8 Which)
{
	bRisen = true;
	const bool bFell = Which > 0;
	const FString Name = FString::Printf(TEXT("Zombie/Up0%d"), bFell ? Which : FMath::Max<int32>(1, Birth.Lies));
	const float Rate = bFell ? 1.9f : 1.45f;
	float Length = 3.0f;
	if (const UAnimSequence* Clip = UBKAnim::Clip(*Name))
	{
		Length = Clip->GetPlayLength();
	}
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Play(*Name, Rate, true, false, bFell ? 0.35f : 0.0f, 0.28f);
	}
	if (HasAuthority())
	{
		StunUntil = FMath::Max(StunUntil, GetWorld()->GetTimeSeconds() + (Length - (bFell ? 0.35f : 0.0f)) / Rate - 0.25);
	}
	if (!bFell)
	{
		BKAsset::Play(this, TEXT("Growl"), GetActorLocation(), 0.8f, FMath::FRandRange(0.8f, 1.0f), 2600.0f);
	}
}

void ABKInfected::Alert()
{
	if (!bHunting)
	{
		bHunting = true;
		bGoal = bCurious = false;
		SeenAt = GetWorld()->GetTimeSeconds() + 8.0;
	}
}

void ABKInfected::Hear(const FVector& At)
{
	if (bHunting || IsLying())
	{
		return;
	}
	// not everybody goes to the very place
	Goal = At + FMath::VRand().GetSafeNormal2D() * FMath::FRandRange(100.0f, 700.0f);
	Goal.Z = At.Z;
	bGoal = bCurious = true;
	Face = At;
	NextGoal = GetWorld()->GetTimeSeconds() + 14.0;
	NextThink = FMath::Min(NextThink, GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.15f, 0.7f));
}

/** Far ones are cheaper: no hair, a still face, no own shadow */
void ABKInfected::Care()
{
	const APlayerController* Me = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* Eye = Me ? Me->PlayerCameraManager.Get() : nullptr;
	if (!Eye)
	{
		return;
	}
	const float Far = static_cast<float>(FVector::Dist(Eye->GetCameraLocation(), GetActorLocation()));
	const bool bWant = Far > (bCheap ? 2300.0f : 2700.0f);
	if (bWant != bCheap)
	{
		bCheap = bWant;
		BKPeople::Cheap(GetMesh(), bCheap);
	}
	const bool bNear = Far < (bFine ? 700.0f : 560.0f);
	if (bNear != bFine)
	{
		bFine = bNear;
		BKPeople::Fine(GetMesh(), bFine);
	}
	GetMesh()->SetDisablePostProcessBlueprint(Far > 650.0f);	// small muscles are seen only from near
	GetCharacterMovement()->SetComponentTickInterval(Far > 5000.0f ? 0.05f : 0.0f);
	BK::Glide(this, Far > 1900.0f && !bOffRoad);
	GetMesh()->VisibilityBasedAnimTickOption = Far > 1500.0f ? EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered : EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

/** One step every frame: the way is smooth, whatever the brain thinks */
void ABKInfected::Roam(double Now)
{
	const float DT = GetWorld()->GetDeltaSeconds();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const AActor* Prey = bHunting ? Target.Get() : nullptr;
	const float Away = Prey ? static_cast<float>(FVector::Dist2D(Prey->GetActorLocation(), GetActorLocation())) : 1.0e6f;

	float Want = bHunting ? HuntSpeed : bCurious ? FMath::Max(StrollSpeed * 1.35f, 105.0f) : StrollSpeed;
	if (bHunting && Birth.Gait == 0 && Away < 480.0f)
	{
		Want *= 1.55f;	// the last steps are a throw
	}
	Move->MaxWalkSpeed = FMath::FInterpTo(Move->MaxWalkSpeed, Want, DT, Want > Move->MaxWalkSpeed ? 2.2f : 3.5f);

	const bool bSelf = bOffRoad && (bHunting ? Prey != nullptr : bGoal);
	if (!bSelf)
	{
		Step = FVector::ZeroVector;
		if (GetVelocity().Size2D() > 25.0f || !bHunting || Away < AttackRange)
		{
			StuckAt = Now;
		}
	}
	else
	{
		if (Now >= NextStep)
		{
			NextStep = Now + FMath::FRandRange(0.10f, 0.16f);
			const FVector To = Prey ? Sideways(Prey, Away) : Goal;
			Step = BK::Around(this, To, Prey ? AttackRange * 0.7f : 90.0f, Way);
			if (!Prey && Step.IsZero())
			{
				bGoal = bCurious = false;
				NextGoal = Now + FMath::FRandRange(1.5f, 6.0f);
			}
		}
		if (!Step.IsZero())
		{
			AddMovementInput(Step);
		}
		if (Step.IsZero() || GetVelocity().Size2D() > FMath::Min(25.0f, Move->MaxWalkSpeed * 0.4f))
		{
			StuckAt = Now;
		}
	}

	// something low is in the way: climbs over it. Something high: tries the other side
	if (Now - StuckAt > 0.45 && Now >= NextJump)
	{
		NextJump = Now + 1.1;
		StuckAt = Now;
		const FVector Ahead = (Prey ? Prey->GetActorLocation() - GetActorLocation() : GetActorForwardVector()).GetSafeNormal2D();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKClimb), false, this);
		const FVector Knee = GetActorLocation() - FVector(0, 0, 45), Top = GetActorLocation() + FVector(0, 0, 62);
		const bool bLow = GetWorld()->LineTraceTestByChannel(Knee, Knee + Ahead * 130.0f, ECC_Visibility, Params);
		const bool bOpen = !GetWorld()->SweepTestByChannel(Top, Top + Ahead * 190.0f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(24.0f), Params);
		if (bLow && bOpen && bHunting && Move->IsMovingOnGround())
		{
			LaunchCharacter(Ahead * 330.0f + FVector(0, 0, 520.0f), true, true);
		}
		else
		{
			Way = -Way;
			Slot = -Slot;
			bGoal = false;
		}
	}
}

/** Not all in one line: some come from the sides */
FVector ABKInfected::Sideways(const AActor* Prey, float Distance) const
{
	const FVector At = Prey->GetActorLocation();
	if (!bFlank || Distance < 650.0f)
	{
		if (Birth.Type == EBKInfectedType::Runner && Distance > 420.0f)
		{
			// a runner does not let to aim
			const FVector Side = (At - GetActorLocation()).GetSafeNormal2D().RotateAngleAxis(90.0f, FVector::UpVector);
			return At + Side * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.6 + Slot) * Distance * 0.45f;
		}
		return At;
	}
	const FVector Back = (GetActorLocation() - At).GetSafeNormal2D().RotateAngleAxis(Slot, FVector::UpVector);
	return At + Back * FMath::Min(Distance * 0.55f, 1300.0f);
}

void ABKInfected::Think()
{
	ABKDirector* Director = ABKDirector::Get(this);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Director || !AI)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const ABKEvening* Evening = ABKEvening::Get(this);
	const bool bIndoors = Evening && Evening->IsActive() && Evening->IsInside(GetActorLocation());

	// the closest one, but it is better when nobody else eats him
	AActor* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max(), BestScore = BestDistance;
	for (const TWeakObjectPtr<AActor>& Candidate : Director->GetTargets())
	{
		if (!BK::Usable(Candidate.Get()))
		{
			continue;
		}
		float Distance = FVector::Dist(Candidate->GetActorLocation(), GetActorLocation());
		if (!bHunting)
		{
			const ACharacter* Sneak = Cast<ACharacter>(Candidate.Get());
			Distance *= Sneak && Sneak->bIsCrouched ? 2.3f : bIndoors ? 1.25f : 1.0f;
		}
		else if (bIndoors && FMath::Abs(Candidate->GetActorLocation().Z - GetActorLocation().Z) > 350.0)
		{
			Distance += 5000.0f;	// another floor
		}
		float Score = Distance * (Candidate == Target ? 0.8f : 1.0f);
		if (Candidate->IsA<ABKEcho>())
		{
			Score *= 0.4f;	// noise is stronger than smell
		}
		else if (Candidate->IsA<ABKCivil>())
		{
			Score *= 1.25f;
		}
		if (Score < BestScore)
		{
			Best = Candidate.Get();
			BestDistance = Distance;
			BestScore = Score;
		}
	}

	bool bSees = false;
	if (Best && BestDistance < SightRange)
	{
		// the back sees nothing, but hears steps
		const FVector To = Best->GetActorLocation() - GetActorLocation();
		const bool bFront = FVector::DotProduct(To.GetSafeNormal2D(), GetActorForwardVector()) > -0.1f;
		if (bHunting || bFront || BestDistance < (Best->GetVelocity().Size2D() > 330.0f ? 1100.0f : 380.0f))
		{
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSight), false, this);
			Params.AddIgnoredActor(Best);
			bSees = !GetWorld()->LineTraceTestByChannel(GetActorLocation() + FVector(0, 0, 60), Best->GetActorLocation() + FVector(0, 0, 50), ECC_Visibility, Params);
		}
	}
	if (bSees)
	{
		SeenAt = FMath::Max(SeenAt, Now);
		if (!bHunting)
		{
			Alert();
			Director->AlertAround(GetActorLocation(), 900.0f);
		}
	}
	else if (bHunting && Now - SeenAt > (bIndoors ? 9.0 : 16.0) && BestDistance > (bIndoors ? 1400.0f : 3500.0f) && Birth.Type == EBKInfectedType::Common)
	{
		// lost him: looks around the last place
		bHunting = false;
		if (Best)
		{
			Hear(Best->GetActorLocation());
		}
	}

	if (bHunting && Best)
	{
		Target = Best;
		Face = BestDistance < 2500.0f ? Best->GetActorLocation() : FVector::ZeroVector;
		bOffRoad = !BK::OnNav(GetWorld(), GetActorLocation()) || !BK::OnNav(GetWorld(), Best->GetActorLocation());
		if (!bOffRoad)
		{
			// a long way is heavy to find: the far ones look for it from time to time
			if (BestDistance > 1200.0f && Now < NextPath)
			{
				return;
			}
			NextPath = Now + FMath::FRandRange(0.7f, 1.2f) * (0.8f + BestDistance / 2600.0f);
			bool bSent = false;
			if (bFlank && BestDistance > 650.0f)
			{
				bSent = AI->MoveToLocation(Sideways(Best, BestDistance), 60.0f, false, true, true, false) != EPathFollowingRequestResult::Failed;
			}
			if (!bSent)
			{
				AI->MoveToActor(Best, AttackRange * 0.55f, true, true, false);
			}
		}
		else if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			AI->StopMovement();
		}
		return;
	}

	// nobody around: walks through the streets, often after somebody else
	if (!bCurious)
	{
		Face = FVector::ZeroVector;
	}
	if (bGoal && Now < NextGoal)
	{
		if (bOffRoad)
		{
			return;
		}
		if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			return;
		}
		if (bCurious && FVector::Dist2D(Goal, GetActorLocation()) > 250.0f)
		{
			AI->MoveToLocation(Goal, 80.0f, false, true, true, false);
			return;
		}
		bGoal = bCurious = false;
		NextGoal = Now + FMath::FRandRange(1.0f, 6.0f);
		return;
	}
	if (Now < NextGoal)
	{
		return;
	}
	bCurious = false;
	bOffRoad = !BK::OnNav(GetWorld(), GetActorLocation());
	FVector To = GetActorLocation() + FRotator(0.0f, GetActorRotation().Yaw + FMath::FRandRange(-75.0f, 75.0f), 0.0f).Vector() * FMath::FRandRange(600.0f, 1900.0f);
	if (FMath::FRand() < 0.6f)
	{
		for (const ABKInfected* It : Director->GetInfected())
		{
			FVector Same;
			if (It != this && IsValid(It) && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(1300.0f) && It->Going(Same))
			{
				To = Same + FMath::VRand().GetSafeNormal2D() * 260.0f;
				break;
			}
		}
	}
	NextGoal = Now + FMath::FRandRange(9.0f, 22.0f);
	if (bIndoors)
	{
		bGoal = Evening->Stroll(GetActorLocation(), 300.0f, 1900.0f, Goal);
		if (bGoal && !bOffRoad && AI->MoveToLocation(Goal, 60.0f, false, true, true, false) == EPathFollowingRequestResult::Failed)
		{
			bOffRoad = true;
		}
		return;
	}
	if (!bOffRoad)
	{
		FNavLocation Point;
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Nav && Nav->ProjectPointToNavigation(To, Point, FVector(400.0f, 400.0f, 300.0f)))
		{
			Goal = Point.Location;
			bGoal = AI->MoveToLocation(Goal, 60.0f, false, true, true, false) != EPathFollowingRequestResult::Failed;
		}
		if (!bGoal)
		{
			NextGoal = Now + 1.0;
		}
	}
	else
	{
		Goal = To;
		bGoal = true;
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
	const bool bWasDown = IsLying();
	LaunchCharacter(bHeavy ? Velocity * 0.6f : Velocity, true, true);
	Alert();
	if (!bHeavy && (Seconds > 1.4f || bWasDown) && HP > Damage)
	{
		// down on the ground and up again
		MulticastRise(bWasDown ? 0 : static_cast<uint8>(FMath::RandRange(1, 2)));
	}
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
	Alert();
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		// a quiet death under the roof is not heard far away
		const ABKEvening* Evening = ABKEvening::Get(this);
		Director->AlertAround(GetActorLocation(), Evening && Evening->IsActive() ? (HP <= 0.0f ? 330.0f : 950.0f) : 1500.0f);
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
	if (USceneComponent* Floor = ABKTrain::FloorOf(this, GetActorLocation()))
	{
		// in a train the body falls as an actor and rides with the floor: a free body would be left behind
		bCarried = true;
		AttachToComponent(Floor, FAttachmentTransformRules::KeepWorldTransform);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
		{
			const bool bBack = FVector::DotProduct(FVector(End.Impulse), GetActorForwardVector()) < 0.0;
			static const TCHAR* const Fronts[3] = { TEXT("Death/MM_Death_Front_01"), TEXT("Death/MM_Death_Front_02"), TEXT("Death/MM_Death_Front_03") };
			Body->Play(bBack ? TEXT("Death/MM_Death_Back_01") : Fronts[FMath::RandHelper(3)], 1.15f, true, true);
		}
		return;
	}
	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsLinearVelocity(Moved * 0.45f);
	GetMesh()->AddImpulse(FVector(End.Impulse) * 0.45f, End.bHead ? FName("head") : FName("spine_03"));		// falls where it stood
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

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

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
	Move->bUseRVOAvoidance = false;	// in a narrow passage friends held each other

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
	DOREPLIFETIME(ABKFriend, Blade);
}

void ABKFriend::BeginPlay()
{
	Super::BeginPlay();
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
		FBKGun::Fit(Body, &Spec);
	}
	OnRep_Blade();
}

void ABKFriend::Arm(uint8 What)
{
	Blade = What;
	OnRep_Blade();
}

void ABKFriend::OnRep_Blade()
{
	if (!bSuited)
	{
		return;
	}
	const FBKGun& Spec = FBKGun::Get(GunId);
	const bool bGun = Blade == 254;
	Gun->SetStaticMesh(bGun ? BKAsset::Mesh(Spec.Path()) : Blade < FBKBlade::Num ? BKAsset::Mesh(FBKBlade::Get(Blade).Path()) : nullptr);
	FBKGun::Seat(Gun, bGun ? &Spec : nullptr);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		FBKGun::Fit(Body, bGun ? &Spec : nullptr);
	}
}

/** With a pan, a knife or bare hands */
void ABKFriend::Strike()
{
	ABKInfected* Victim = Enemy;
	if (!Victim || FVector::Dist(Victim->GetActorLocation(), GetActorLocation()) > 215.0f)
	{
		return;
	}
	const bool bBare = Blade >= FBKBlade::Num;
	const FVector Way = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(FRotator(0.0f, Way.Rotation().Yaw, 0.0f));
	NextShot = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.95f, 1.5f);
	MulticastSwing(true);
	if (bBare)
	{
		Victim->Knock(Way * 460.0f + FVector(0, 0, 120), 0.9f, 8.0f, this);
		return;
	}
	const FBKBlade& Spec = FBKBlade::Get(Blade);
	Victim->Wound(Spec.Damage * 0.7f, Way, FMath::FRand() < 0.25f, this);
	if (!Victim->IsDead())
	{
		Victim->Knock(Way * Spec.Force * 0.7f + FVector(0, 0, 60), 0.5f, 0.0f, this);
	}
}

void ABKFriend::MulticastSwing_Implementation(bool bHit)
{
	static const TCHAR* const Blows[3] = { TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Unarmed/Attack/MM_Attack_02"), TEXT("Unarmed/Attack/MM_Attack_03") };
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Play(Blows[FMath::RandRange(0, 2)], 1.4f, true, false, 0.0f, 0.08f);
	}
	BKAsset::Play(this, TEXT("Swing"), GetActorLocation(), 0.5f, FMath::FRandRange(0.9f, 1.1f), 1500.0f);
	if (bHit)
	{
		const uint8 Kind = Blade < FBKBlade::Num ? FBKBlade::Get(Blade).Kind : 1;
		BKAsset::Play(this, Kind == 0 ? TEXT("Cut") : Kind == 2 ? TEXT("Clang") : TEXT("Bonk"), GetActorLocation(), 0.7f, FMath::FRandRange(0.92f, 1.1f), 2400.0f);
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Impact(GetActorLocation() + GetActorForwardVector() * 80.0f + FVector(0, 0, 35), -GetActorForwardVector(), true);
		}
	}
}

FString ABKFriend::GetFriendName() const
{
	return BKStory::Word(FString::Printf(TEXT("Герой %d"), static_cast<int32>(Who) + 1), FString::Printf(TEXT("Player %d"), static_cast<int32>(Who) + 2));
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
		const bool bNear = bBusy && FVector::DistSquared(Enemy->GetActorLocation(), GetActorLocation()) < FMath::Square(ShotRange * 0.85f);
		Body->bAim = HasGun() && (bNear || Now < LastShot + 0.9);		// otherwise the gun is lowered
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
		const bool bFight = !HasGun() && IsValid(Enemy) && !Enemy->IsDead() && FVector::Dist(Enemy->GetActorLocation(), GetActorLocation()) < 520.0f && FVector::Dist(Enemy->GetActorLocation(), Hero->GetActorLocation()) < 800.0f;
		if (bFight)
		{
			BK::Steer(this, Enemy->GetActorLocation(), 130.0f, 1.0f);
		}
		else
		{
			FVector To;
			float Stop, Aside;
			if (Lead(To, Stop, Aside))
			{
				BK::Steer(this, To, Stop, Aside);
			}
		}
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
		if (!HasGun())
		{
			Strike();
		}
		else if (Now >= ReloadUntil)
		{
			Shoot();
		}
	}
	// catches his breath when nobody bites
	if (HP < MaxHP && !IsValid(Enemy) && Now > HurtAt + 9.0)
	{
		HP = FMath::Min(MaxHP, HP + 16.0f * DeltaSeconds);
	}
}

bool ABKFriend::Lead(FVector& Out, float& Stop, float& Aside) const
{
	const ABKHero* Hero = BK::Closest(this, GetActorLocation());
	if (!BK::Usable(Hero))
	{
		return false;
	}
	Out = Hero->GetActorLocation();
	Stop = 260.0f + 70.0f * static_cast<int32>(Who);
	Aside = static_cast<int32>(Who) % 2 ? 1.0f : -1.0f;
	return true;
}

/** A new way only when it is needed: every new request stops the legs for a moment */
void ABKFriend::Chase(AActor* Whom, float Near)
{
	AAIController* AI = Cast<AAIController>(GetController());
	if (!AI)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Chased.Get() == Whom && ChasedNear == Near && AI->GetMoveStatus() == EPathFollowingStatus::Moving && Now < ChasedAt + 3.0)
	{
		return;
	}
	Chased = Whom;
	ChasedNear = Near;
	ChasedAt = Now;
	AI->MoveToActor(Whom, Near, true, true, true);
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
	float BestDistance = HasGun() ? ShotRange : 900.0f;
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
			Chase(Other, 90.0f);
			return;
		}
	}
	for (ABKFriend* Other : Director->GetFriends())
	{
		if (IsValid(Other) && Other != this && Other->IsDown() && FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < 1500.0f && (!Best || BestDistance > 500.0f))
		{
			Chase(Other, 90.0f);
			return;
		}
	}

	ABKHero* Hero = BK::Closest(this, GetActorLocation());
	if (!BK::Usable(Hero))
	{
		return;
	}
	const float Away = FVector::Dist(Hero->GetActorLocation(), GetActorLocation());

	// the player took a lift or climbed to another floor: they come after him
	const UCharacterMovementComponent* Legs = Hero->GetCharacterMovement();
	const double Moment = GetWorld()->GetTimeSeconds();
	const bool bStands = Legs && Legs->IsMovingOnGround() && FMath::Abs(Hero->GetVelocity().Z) < 30.0;
	if (FMath::Abs(Hero->GetActorLocation().Z - GetActorLocation().Z) < 280.0 || !bStands)
	{
		ApartAt = Moment;
	}
	else if (Moment - ApartAt > (AI->GetMoveStatus() == EPathFollowingStatus::Moving ? 11.0 : 4.5))
	{
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Side = FRotator(0.0f, Hero->GetActorRotation().Yaw + 180.0f + (i % 2 ? 1.0f : -1.0f) * 32.0f * ((i + 1) / 2) + 14.0f * static_cast<int32>(Who), 0.0f).Vector();
			const FVector Spot = Hero->GetActorLocation() + Side * (170.0f + 35.0f * static_cast<int32>(Who));
			FHitResult Floor;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BKFriendFloor), false, this);
			Params.AddIgnoredActor(Hero);
			if (!GetWorld()->LineTraceTestByChannel(Hero->GetActorLocation(), Spot, ECC_Visibility, Params)
				&& GetWorld()->LineTraceSingleByChannel(Floor, Spot, Spot - FVector(0, 0, 190), ECC_Pawn, Params) && Floor.ImpactNormal.Z > 0.7f
				&& TeleportTo(Floor.ImpactPoint + FVector(0, 0, 96), Hero->GetActorRotation()))
			{
				ApartAt = Moment;
				AI->StopMovement();
				break;
			}
		}
	}
	// a rope, a bench or a shelf holds him: first jumps over it, then goes round it
	if (FVector::Dist2D(GetActorLocation(), HeldSpot) > 70.0 || Away < 800.0f || (Best && BestDistance < 300.0f))
	{
		HeldSpot = GetActorLocation();
		HeldAt = Moment;
		Held = 0;
	}
	else if (Moment - HeldAt > (Held == 0 ? 0.7 : 2.2) && GetCharacterMovement()->IsMovingOnGround())
	{
		FVector Next = Hero->GetActorLocation();
		const UPathFollowingComponent* Feet = AI->GetPathFollowingComponent();
		if (!bOffRoad && Feet && Feet->GetPath().IsValid() && Feet->GetStatus() == EPathFollowingStatus::Moving)
		{
			const TArray<FNavPathPoint>& Points = Feet->GetPath()->GetPathPoints();
			FVector From = GetActorLocation();
			double Left = 420.0;
			for (int32 i = static_cast<int32>(Feet->GetNextPathIndex()); i < Points.Num(); ++i)
			{
				const FVector To = Points[i].Location + FVector(0, 0, 96);
				const double Long = FVector::Dist(From, To);
				Next = Long > Left ? From + (To - From) * (Left / Long) : To;
				if (Long > Left)
				{
					break;
				}
				Left -= Long;
				From = To;
			}
		}
		else
		{
			Next = GetActorLocation() + (Next - GetActorLocation()).GetSafeNormal2D() * 420.0;
		}
		bool bGlass = false;
		if (ABKBreak* City = ABKBreak::Get(this))
		{
			FBKFind Pane;
			const FVector Chest = GetActorLocation() + FVector(0, 0, 25);
			if (City->Find(Chest, Chest + (Next - GetActorLocation()).GetSafeNormal2D() * 130.0f, Pane) && Pane.bPane && !Pane.bClosed)
			{
				Pane.Strike.Force = 120;
				City->Take(Pane.Strike);
				bGlass = true;
			}
		}
		if (bGlass)
		{
			HeldAt = Moment - 0.35;
		}
		else if (Held % 2 == 0)
		{
			LaunchCharacter((Next - GetActorLocation()).GetSafeNormal2D() * 360.0f + FVector(0, 0, 510.0f), true, true);
		}
		else if (!bOffRoad)
		{
			TeleportTo(Next + FVector(0, 0, 8), GetActorRotation());
			ChasedAt = 0.0;
		}
		if (!bGlass)
		{
			++Held;
			HeldAt = Held > 1 ? Moment : HeldAt;
		}
	}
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
	if (!HasGun() && Best && BestDistance < 520.0f && FVector::Dist(Best->GetActorLocation(), Hero->GetActorLocation()) < 800.0f)
	{
		Chase(Best, 110.0f);
		return;
	}
	const float Keep = 260.0f + 70.0f * static_cast<int32>(Who);
	if (Away > Keep + 200.0f)
	{
		Chase(Hero, Keep);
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
			Body->Load(2.1f);
		}
	}
	if (bReload)
	{
		BKAsset::Play(this, TEXT("Reload"), GetActorLocation(), 0.35f, 1.0f, 1500.0f);
	}
	Flash->SetVisibility(true);
	FlashOff = LastShot + 0.05;
	BKAsset::Play(this, *(FString(TEXT("Far")) + Spec.Sound), Muzzle, 0.6f, FMath::FRandRange(0.94f, 1.06f), 14000.0f);
}

void ABKFriend::MulticastFlinch_Implementation(FVector_NetQuantizeNormal InWay, uint8 Force)
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(InWay, Force);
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
	HurtAt = GetWorld()->GetTimeSeconds();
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
	if (Seat)
	{
		AttachToComponent(Seat, FAttachmentTransformRules::KeepWorldTransform);
		SetActorRelativeLocation(At + FVector(0, 0, 92.0f * GetActorScale3D().Z));
		SetActorRelativeRotation(FRotator::ZeroRotator);
	}
	OnRep_Riding();
}

/** On a chair that only this machine knows: nothing to hold on to, so the place itself goes to the others */
void ABKFriend::Sit(const FTransform& Chair)
{
	Ride(nullptr, nullptr, FVector::ZeroVector);
	SetActorLocationAndRotation(Chair.GetLocation() + FVector(0, 0, 92.0f * GetActorScale3D().Z), FRotator(0.0f, Chair.Rotator().Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	ForceNetUpdate();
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

