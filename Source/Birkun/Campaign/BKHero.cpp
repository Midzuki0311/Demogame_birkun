// Bir kun: Mirfayz. Movement, guns in the hands, abilities, cars and metro

#include "BKCampaign.h"

#include "BKAnim.h"
#include "BKPeople.h"
#include "BKGuns.h"
#include "BKRide.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NavigationSystem.h"

namespace BKHand
{
	/** Camera space (forward, right, up) and angles to the space of the arms model: it looks along +Y, left is +X */
	FTransform Place(const FVector& At, float Pitch, float Yaw, float Roll)
	{
		const FQuat Turn = FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(Yaw)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(Pitch)) * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-Roll));
		return FTransform(Turn, FVector(-At.Y, At.X, 160.0 + At.Z));
	}

	/** 0..1 inside a part of a movement, smooth at both ends */
	float Part(float T, float From, float To)
	{
		return FMath::SmoothStep(From, To, T);
	}

	float Bump(float T, float From, float Top, float To)
	{
		return T < Top ? FMath::SmoothStep(From, Top, T) : 1.0f - FMath::SmoothStep(Top, To, T);
	}
}

static TAutoConsoleVariable<float> CVarGunX(TEXT("bk.GunX"), 41.0f, TEXT("long gun from the hip: forward"));
static TAutoConsoleVariable<float> CVarGunY(TEXT("bk.GunY"), 12.5f, TEXT("long gun from the hip: right"));
static TAutoConsoleVariable<float> CVarGunZ(TEXT("bk.GunZ"), -18.0f, TEXT("long gun from the hip: up"));
static TAutoConsoleVariable<int32> CVarAim(TEXT("bk.TestAim"), 0, TEXT("1 keeps the sights up, for checks"));

/** A damped spring that stays calm at any frame rate */
template <typename T>
static void BKSpring(T& Value, T& Speed, float Stiff, float Damp, float DT)
{
	Speed = (Speed - Value * (Stiff * DT)) * (1.0f / (1.0f + Damp * DT + Stiff * DT * DT));
	Value += Speed * DT;
}

ABKHero::ABKHero()
{
	PrimaryActorTick.bCanEverTick = true;

	HandModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandModel"));
	HandModel->SetupAttachment(GetFirstPersonMesh(), FName("HandGrip_R"));
	HandModel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HandModel->SetOnlyOwnerSee(true);
	HandModel->SetCastShadow(false);
	HandModel->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;

	BodyModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyModel"));
	BodyModel->SetupAttachment(GetMesh(), FName("HandGrip_R"));
	BodyModel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyModel->SetOwnerNoSee(true);
	BodyModel->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	Spark = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spark"));
	Spark->SetupAttachment(HandModel);
	Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Spark->SetOnlyOwnerSee(true);
	Spark->SetCastShadow(false);
	Spark->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	Spark->SetVisibility(false);

	SparkLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SparkLight"));
	SparkLight->SetupAttachment(GetFirstPersonCameraComponent());
	SparkLight->SetRelativeLocation(FVector(90.0f, 10.0f, -5.0f));
	SparkLight->SetIntensity(9000.0f);
	SparkLight->SetAttenuationRadius(900.0f);
	SparkLight->SetLightColor(FLinearColor(1.0f, 0.66f, 0.32f));
	SparkLight->SetCastShadows(false);
	SparkLight->SetVisibility(false);

	Torch = CreateDefaultSubobject<USpotLightComponent>(TEXT("Torch"));
	Torch->SetupAttachment(GetFirstPersonCameraComponent());
	Torch->SetRelativeLocation(FVector(10.0f, 14.0f, -12.0f));
	Torch->SetIntensityUnits(ELightUnits::Candelas);
	Torch->SetIntensity(260.0f);
	Torch->SetAttenuationRadius(3200.0f);
	Torch->SetOuterConeAngle(27.0f);
	Torch->SetInnerConeAngle(8.0f);
	Torch->SetVisibility(false);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->NavAgentProps.bCanCrouch = true;
	Move->SetCrouchedHalfHeight(62.0f);
	Move->MaxAcceleration = 1700.0f;
	Move->BrakingDecelerationWalking = 1500.0f;
	Move->GroundFriction = 6.5f;
	Move->JumpZVelocity = 440.0f;
	Move->AirControl = 0.28f;
	Move->MaxStepHeight = 45.0f;
}

double ABKHero::RealTime() const
{
	return GetWorld()->GetRealTimeSeconds();
}

void ABKHero::BeginPlay()
{
	Super::BeginPlay();

	// numbers of the character blueprint are older than these
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxAcceleration = 1700.0f;
	Move->BrakingDecelerationWalking = 1500.0f;
	Move->GroundFriction = 6.5f;
	Move->JumpZVelocity = 440.0f;
	Move->AirControl = 0.28f;
	Move->MaxStepHeight = 45.0f;
	Move->NavAgentProps.bCanCrouch = true;
	Move->SetCrouchedHalfHeight(62.0f);

	// the eyes no longer depend on the animation, the arms hang on the eyes
	UCameraComponent* Camera = GetFirstPersonCameraComponent();
	Camera->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	Camera->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, 64.0f), FRotator::ZeroRotator);
	Camera->bUsePawnControlRotation = true;
	GetFirstPersonMesh()->AttachToComponent(Camera, FAttachmentTransformRules::KeepRelativeTransform);
	GetFirstPersonMesh()->SetRelativeTransform(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(0.0f, 0.0f, -160.0f)));
	EyeHeight = 160.0f;

	GetFirstPersonMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());
	GetMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());
	if (UBKAnim* Arms = Cast<UBKAnim>(GetFirstPersonMesh()->GetAnimInstance()))
	{
		Arms->Rig = EBKRig::Arms;
	}
	Spark->SetStaticMesh(BKAsset::Mesh(TEXT("/Engine/BasicShapes/Plane.Plane")));
	if (UMaterialInterface* Fire = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_FX_Muzzle.M_FX_Muzzle"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Spark->SetMaterial(0, Fire);
	}

	Guns[0] = FSlot{ static_cast<int32>(EBKItem::Smg), 40, 240 };
	Guns[1] = FSlot{ static_cast<int32>(EBKItem::Pistol), 15, -1 };
	Grenades = 1;
	Medkits = 1;
	Hold(0);
	if (IsLocallyControlled() || HasAuthority())
	{
		if (USoundBase* Wind = BKAsset::Sound(TEXT("Wind")))
		{
			// lives as long as this body, so a new life does not add a second wind
			if (UAudioComponent* Air = UGameplayStatics::SpawnSoundAttached(Wind, GetCapsuleComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 0.35f))
			{
				Air->bAllowSpatialization = false;
			}
		}
	}
}

// ---------------------------------------------------------------- Inventory

const FBKGun* ABKHero::GetGun() const
{
	return Held < 2 && Guns[Held].Id >= 0 ? &FBKGun::Get(Guns[Held].Id) : nullptr;
}

FString ABKHero::GetHeldName() const
{
	if (const FBKGun* Gun = GetGun())
	{
		return Gun->Name;
	}
	return Held == 2 && Grenades > 0 ? TEXT("Граната") : Held == 3 && Medkits > 0 ? TEXT("Аптечка") : TEXT("Пустые руки");
}

int32 ABKHero::GetMag() const
{
	return GetGun() ? Guns[Held].Mag : Held == 2 ? Grenades : Held == 3 ? Medkits : 0;
}

int32 ABKHero::GetReserve() const
{
	return GetGun() ? Guns[Held].Reserve : 0;
}

void ABKHero::Hold(int32 Slot)
{
	if (Slot < 2 && Guns[Slot].Id < 0)
	{
		return;
	}
	if ((Slot == 2 && Grenades <= 0) || (Slot == 3 && Medkits <= 0))
	{
		return;
	}
	if (Slot != Held)
	{
		LastHeld = Held;
	}
	Held = Slot;
	ShowHeld();
	Begin(EDo::Equip, 0.42f);
	BKAsset::Play2D(this, TEXT("Equip"), 0.45f, FMath::FRandRange(0.95f, 1.05f));
}

void ABKHero::ShowHeld()
{
	FString Path;
	if (const FBKGun* Gun = GetGun())
	{
		Path = Gun->Path();
		Spark->SetRelativeLocation(Gun->Muzzle + FVector(0, 6, 0));
	}
	else if (Held == 2 && Grenades > 0)
	{
		Path = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67");
	}
	else if (Held == 3 && Medkits > 0)
	{
		Path = TEXT("/Game/Birkun/Weapons/SM_WPN_Medkit");
	}
	UStaticMesh* Model = Path.IsEmpty() ? nullptr : BKAsset::Mesh(Path);
	HandModel->SetStaticMesh(Model);
	BodyModel->SetStaticMesh(Model);
	GetFirstPersonMesh()->SetVisibility(Model != nullptr && !Car.IsValid(), true);
	Spark->SetVisibility(false);
	HandModel->SetVisibility(!Car.IsValid());
	Bloom = 0.0f;
}

void ABKHero::Cycle(int32 Way)
{
	for (int32 i = 1; i <= 3; ++i)
	{
		const int32 Slot = ((Held + Way * i) % 4 + 4) % 4;
		if ((Slot < 2 && Guns[Slot].Id >= 0) || (Slot == 2 && Grenades > 0) || (Slot == 3 && Medkits > 0))
		{
			Hold(Slot);
			return;
		}
	}
}

ABKPickup* ABKHero::PutDown(EBKItem Item, int32 Mag, int32 Reserve, bool bFar)
{
	const FVector Look = GetControlRotation().Vector();
	const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
	FVector At = Eye + Look * 55.0f - FVector(0, 0, 18);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKDrop), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, At, ECC_Visibility, Params))
	{
		At = Hit.ImpactPoint - Look * 18.0f;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABKPickup* New = GetWorld()->SpawnActor<ABKPickup>(ABKPickup::StaticClass(), At, FRotator(0.0f, GetControlRotation().Yaw + 60.0f, 0.0f), Spawn);
	if (New)
	{
		New->Item = Item;
		New->Mag = Mag;
		New->Reserve = Reserve;
		New->Throw(GetVelocity() * 0.7f + Look * (bFar ? 330.0f : 90.0f) + FVector(0, 0, 130));
	}
	return New;
}

void ABKHero::Drop()
{
	if (Held < 2 && Guns[Held].Id >= 0)
	{
		PutDown(static_cast<EBKItem>(Guns[Held].Id), Guns[Held].Mag, Guns[Held].Reserve, true);
		Guns[Held] = FSlot();
	}
	else if (Held == 2 && Grenades > 0)
	{
		PutDown(EBKItem::Grenade, 1, 0, true);
		--Grenades;
	}
	else if (Held == 3 && Medkits > 0)
	{
		PutDown(EBKItem::Medkit, 1, 0, true);
		--Medkits;
	}
	else
	{
		return;
	}
	BKAsset::Play2D(this, TEXT("Equip"), 0.5f, 0.8f);
	if ((Held == 2 && Grenades > 0) || (Held == 3 && Medkits > 0))
	{
		return;
	}
	for (const int32 Slot : { 0, 1, 2, 3 })
	{
		if (Slot != Held && ((Slot < 2 && Guns[Slot].Id >= 0) || (Slot == 2 && Grenades > 0) || (Slot == 3 && Medkits > 0)))
		{
			Hold(Slot);
			return;
		}
	}
	Doing = EDo::Nothing;
	ShowHeld();
}

bool ABKHero::TakeItem(ABKPickup* From)
{
	if (!From || IsDead())
	{
		return false;
	}
	switch (From->Item)
	{
	case EBKItem::Ammo:
	{
		if (Guns[0].Id >= 0)
		{
			const FBKGun& Gun = FBKGun::Get(Guns[0].Id);
			Guns[0].Reserve = Gun.Reserve;
			BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
			Tell(TEXT("Патроны пополнены"));
		}
		else
		{
			Tell(TEXT("Сначала найдите большое оружие"));
		}
		return false;	// the box never ends
	}
	case EBKItem::Grenade:
		if (Grenades >= 3)
		{
			Tell(TEXT("Больше трёх гранат не унести"));
			return false;
		}
		++Grenades;
		BKAsset::Play2D(this, TEXT("Equip"), 0.6f, 1.15f);
		return true;
	case EBKItem::Medkit:
		if (Medkits >= 2)
		{
			Tell(TEXT("Больше двух аптечек не унести"));
			return false;
		}
		++Medkits;
		BKAsset::Play2D(this, TEXT("Equip"), 0.6f, 1.1f);
		return true;
	default:
		break;
	}

	const int32 Id = static_cast<int32>(From->Item);
	const FBKGun& Gun = FBKGun::Get(Id);
	FSlot& Place = Guns[Gun.Slot];
	const int32 Mag = From->Mag >= 0 ? From->Mag : Gun.Mag;
	const int32 Reserve = Gun.Reserve < 0 ? -1 : From->Reserve >= 0 ? From->Reserve : Gun.Reserve / 2;
	if (Place.Id == Id && Gun.Reserve >= 0)
	{
		if (Place.Reserve >= Gun.Reserve)
		{
			Tell(TEXT("Патронов уже полный запас"));
			return false;
		}
		Place.Reserve = FMath::Min(Gun.Reserve, Place.Reserve + Mag + Reserve);
		BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
		return true;
	}
	if (Place.Id >= 0)
	{
		// one big gun and one pistol: the old one stays on the ground
		PutDown(static_cast<EBKItem>(Place.Id), Place.Mag, Place.Reserve, false);
	}
	Place = FSlot{ Id, Mag, Reserve };
	Hold(Gun.Slot);
	return true;
}

// ---------------------------------------------------------------- What the hands are doing

void ABKHero::Begin(EDo What, float Seconds)
{
	Doing = What;
	DoTime = 0.0f;
	DoLength = Seconds;
	bDoHalf = false;
}

void ABKHero::Reload()
{
	const FBKGun* Gun = GetGun();
	if (!Gun || Doing == EDo::Reload || Doing == EDo::Shove || Guns[Held].Mag >= Gun->Mag || Guns[Held].Reserve == 0)
	{
		return;
	}
	Begin(EDo::Reload, Gun->Reload);
	BKAsset::Play2D(this, Gun->IsPistol() ? TEXT("ReloadPistol") : TEXT("Reload"), 0.75f, 2.2f / Gun->Reload);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Play(Gun->IsPistol() ? TEXT("Pistol/MM_Pistol_Reload") : TEXT("Rifle/MM_Rifle_Reload"), 2.1f / Gun->Reload);
	}
}

void ABKHero::Shove()
{
	if (Doing == EDo::Shove || Stamina < 0.08f)
	{
		return;
	}
	Begin(EDo::Shove, 0.5f);
	Stamina = FMath::Max(0.0f, Stamina - 0.12f);
	BKAsset::Play2D(this, TEXT("Swing"), 0.7f, FMath::FRandRange(0.92f, 1.08f));
}

void ABKHero::ShoveHit()
{
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Director)
	{
		return;
	}
	const FVector Look = GetControlRotation().Vector().GetSafeNormal2D();
	bool bAny = false;
	const TArray<ABKInfected*> Copy = Director->GetInfected();
	for (ABKInfected* It : Copy)
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		const FVector Way = It->GetActorLocation() - GetActorLocation();
		if (Way.Size2D() < 185.0f && FMath::Abs(Way.Z) < 160.0f && FVector::DotProduct(Way.GetSafeNormal2D(), Look) > 0.35f)
		{
			It->Knock(Way.GetSafeNormal2D() * 460.0f + FVector(0, 0, 120), 0.95f, 12.0f, this);
			bAny = true;
		}
	}
	if (bAny)
	{
		BKAsset::Play2D(this, TEXT("Thud"), 0.8f, FMath::FRandRange(0.95f, 1.15f));
		Shake(1.4f);
	}
}

void ABKHero::Trigger(bool bPressed)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Held == 2 && Grenades > 0)
	{
		if (bPressed && Doing == EDo::Nothing)
		{
			Begin(EDo::Throw, 0.6f);
		}
		return;
	}
	if (Held == 3 && Medkits > 0)
	{
		if (Doing == EDo::Nothing && GetHPPercent() < 0.98f)
		{
			Begin(EDo::Heal, 2.6f);
			BKAsset::Play2D(this, TEXT("Bandage"), 0.8f);
		}
		return;
	}
	const FBKGun* Gun = GetGun();
	if (!Gun || Doing != EDo::Nothing || Now < NextShot || (!Gun->bAuto && !bPressed) || SprintAlpha > 0.55f)
	{
		return;
	}
	if (Guns[Held].Mag <= 0)
	{
		if (bPressed)
		{
			BKAsset::Play2D(this, TEXT("Dry"), 0.7f);
		}
		Reload();
		return;
	}
	NextShot = Now + Gun->Rate;
	Fire(*Gun);
}

void ABKHero::Fire(const FBKGun& Gun)
{
	--Guns[Held].Mag;
	const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FRotator View = GetControlRotation();
	const FVector Look = View.Vector();
	const float Speed = GetVelocity().Size2D();
	const float Wide = FMath::Lerp(Gun.Spread + Speed * 0.0035f, Gun.AimSpread + Speed * 0.0012f, AimAlpha) * (bIsCrouched ? 0.72f : 1.0f) + Bloom * (1.0f - AimAlpha * 0.6f);
	const FVector Muzzle = Eye + View.RotateVector(FMath::Lerp(FVector(62, 9, -9), FVector(60, 0, -3), AimAlpha));

	if (Gun.Damage <= 0.0f)
	{
		// the launcher
		FActorSpawnParameters Spawn;
		Spawn.Owner = this;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ABKGrenade* Bomb = GetWorld()->SpawnActor<ABKGrenade>(ABKGrenade::StaticClass(), Muzzle, View, Spawn))
		{
			Bomb->Launch(Look * 3000.0f + FVector(0, 0, 190), true);
		}
	}
	else
	{
		for (int32 i = 0; i < Gun.Pellets; ++i)
		{
			FireRay(Eye, Muzzle, FMath::VRandCone(Look, FMath::DegreesToRadians(Wide)), Gun, i < 3);
		}
	}

	Bloom = FMath::Min(Bloom + Gun.Kick * 0.55f, 3.2f);
	const float Soft = FMath::Lerp(1.0f, 0.72f, AimAlpha) * (bIsCrouched ? 0.8f : 1.0f);
	AddControllerPitchInput(-Gun.Kick * Soft * 0.42f);
	AddControllerYawInput(FMath::FRandRange(-0.35f, 0.35f) * Gun.Kick * Soft * 0.42f);
	RecoilSpeed += FVector(-165.0f - Gun.Kick * 55.0f, FMath::FRandRange(-14.0f, 14.0f), 18.0f + Gun.Kick * 10.0f);
	RecoilTurn += FVector(75.0f + Gun.Kick * 55.0f, FMath::FRandRange(-40.0f, 40.0f), FMath::FRandRange(-55.0f, 55.0f));

	const FString Sound = FString(TEXT("Shot")) + Gun.Sound;
	BKAsset::Play2D(this, *Sound, 0.85f, FMath::FRandRange(0.96f, 1.05f));
	SparkLeft = 0.045f;
	Spark->SetRelativeRotation(FQuat(FVector(1, 0, 0), HALF_PI) * FQuat(FVector(0, 0, 1), FMath::FRandRange(0.0f, 6.28f)));
	Spark->SetRelativeScale3D(FVector(FMath::FRandRange(0.24f, 0.36f) * (Gun.Pellets > 1 ? 1.4f : Gun.IsPistol() ? 0.75f : 1.0f)));
	Spark->SetVisibility(AimAlpha < 0.9f || Gun.Zoom > 30.0f);
	SparkLight->SetVisibility(true);
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		if (Gun.Damage > 0.0f)
		{
			Fx->Shell(Eye + View.RotateVector(FVector(34, 13, -9)), View.RotateVector(FVector(FMath::FRandRange(-20.0f, 30.0f), FMath::FRandRange(130.0f, 210.0f), FMath::FRandRange(110.0f, 190.0f))) + GetVelocity());
		}
		Fx->Puff(Muzzle, FLinearColor(0.45f, 0.45f, 0.45f, 0.13f), 7.0f, 60.0f, 0.6f, Look * 90.0f + FVector(0, 0, 25));
	}
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(-Look, 2.5f);
	}
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->AlertAround(GetActorLocation(), 2600.0f);
	}
}

void ABKHero::FireRay(const FVector& Eye, const FVector& Muzzle, const FVector& Way, const FBKGun& Gun, bool bTracer)
{
	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKShot), true, this);
	FVector End = Eye + Way * 30000.0f;
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Wall, Eye, End, ECC_Visibility, Params);
	if (bWall)
	{
		End = Wall.ImpactPoint;
	}
	const float Reach = FVector::Dist(Eye, End);

	// bodies are checked by their bones, so a shot between an arm and the belt misses
	struct FBody { ABKInfected* Who; float At; bool bHead; FVector Point; };
	TArray<FBody, TInlineAllocator<8>> Bodies;
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		for (ABKInfected* It : Director->GetInfected())
		{
			if (!IsValid(It) || It->IsDead())
			{
				continue;
			}
			const FVector Middle = It->GetActorLocation();
			const float Along = static_cast<float>(FVector::DotProduct(Middle - Eye, Way));
			const float Scale = It->GetActorScale3D().X;
			if (Along < -60.0f || Along > Reach + 60.0f || FMath::PointDistToLine(Middle, Way, Eye) > 130.0f * Scale)
			{
				continue;
			}
			const USkeletalMeshComponent* Skin = It->GetMesh();
			const FVector Head = Skin->GetBoneLocation(FName("head"));
			const FVector Neck = Skin->GetBoneLocation(FName("neck_01"));
			const FVector Hips = Skin->GetBoneLocation(FName("pelvis"));
			auto Cuts = [&](const FVector& A, const FVector& B, float Radius, FVector& Point) -> bool
			{
				FVector P, Q;
				FMath::SegmentDistToSegmentSafe(Eye, End, A, B, P, Q);
				Point = P;
				return FVector::DistSquared(P, Q) < FMath::Square(Radius * Scale);
			};
			const FVector Crown = Head + (Head - Neck).GetSafeNormal() * 9.0f * Scale;
			FVector Point;
			if (Cuts(Head, Crown, 12.5f, Point))
			{
				Bodies.Add({ It, static_cast<float>(FVector::Dist(Eye, Point)), true, Point });
			}
			else if (Cuts(Neck, Hips, 21.0f, Point) || Cuts(Hips, Skin->GetBoneLocation(FName("foot_l")), 12.0f, Point) || Cuts(Hips, Skin->GetBoneLocation(FName("foot_r")), 12.0f, Point) || Cuts(Skin->GetBoneLocation(FName("upperarm_l")), Skin->GetBoneLocation(FName("hand_l")), 8.0f, Point) || Cuts(Skin->GetBoneLocation(FName("upperarm_r")), Skin->GetBoneLocation(FName("hand_r")), 8.0f, Point))
			{
				Bodies.Add({ It, static_cast<float>(FVector::Dist(Eye, Point)), false, Point });
			}
		}
	}
	Bodies.Sort([](const FBody& A, const FBody& B) { return A.At < B.At; });

	ABKFx* Fx = ABKFx::Get(this);
	float Power = Gun.Damage;
	int32 Left = Gun.Pierce;
	for (const FBody& Body : Bodies)
	{
		if (Left-- <= 0)
		{
			break;
		}
		const float Far = FMath::GetMappedRangeValueClamped(FVector2f(1500.0f, 7000.0f), FVector2f(1.0f, Gun.Pellets > 1 ? 0.15f : 0.55f), Body.At);
		Body.Who->Wound(Power * Far * (Body.bHead ? 3.4f : 1.0f), Way, Body.bHead, this);
		HitMark = 0.22f;
		bHitHead = Body.bHead;
		bHitKill = Body.Who->IsDead();
		if (Fx)
		{
			Fx->Impact(Body.Point, -Way, true);
		}
		Power *= 0.62f;
		if (Left <= 0)
		{
			End = Body.Point;
		}
	}
	if (Fx)
	{
		if (Left > 0 && bWall)
		{
			Fx->Impact(Wall.ImpactPoint, Wall.ImpactNormal, false);
		}
		if (bTracer)
		{
			Fx->Tracer(Muzzle, End);
		}
	}
}

void ABKHero::Shake(float Force)
{
	Trauma = FMath::Min(Trauma + Force, 12.0f);
}

void ABKHero::Tell(const FString& InText)
{
	Note = InText;
	NoteUntil = RealTime() + 2.4;
}

// ---------------------------------------------------------------- Car and metro

void ABKHero::Board(ABKCar* InCar)
{
	Car = InCar;
	Doing = EDo::Nothing;
	UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorHiddenInGame(true);
	ShowHeld();
	Tell(TEXT("W S A D ехать, Пробел ручник, V вид, H сигнал, T фары, E выйти"));
	NoteUntil = RealTime() + 7.0;
}

void ABKHero::Alight(const FVector& Where, float Yaw)
{
	Car.Reset();
	SetActorHiddenInGame(false);
	SetActorLocation(Where + FVector(0, 0, 45), false, nullptr, ETeleportType::TeleportPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	if (GetController())
	{
		GetController()->SetControlRotation(FRotator(0.0f, Yaw, 0.0f));
	}
	ShowHeld();
}

void ABKHero::OpenMetro(ABKMetro* From)
{
	Metro = From;
	Stations = ABKMetro::All(this);
	Choice = FMath::Max(0, Stations.IndexOfByKey(From));
	GetCharacterMovement()->StopMovementImmediately();
	BKAsset::Play2D(this, TEXT("Metro"), 0.6f);
}

void ABKHero::Ride(ABKMetro* To)
{
	Metro.Reset();
	if (!To)
	{
		return;
	}
	const FRotator Face(0.0f, To->GetActorRotation().Yaw, 0.0f);
	const FVector Out = To->GetActorTransform().TransformPosition(FVector(430.0f, 0.0f, 0.0f));
	auto Ground = [&](const FVector& At) -> FVector
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKArrive), false, this);
		return GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 160), At - FVector(0, 0, 500), ECC_Visibility, Params) ? Hit.ImpactPoint + FVector(0, 0, 104) : At + FVector(0, 0, 110);
	};
	SetActorLocation(Ground(Out), false, nullptr, ETeleportType::TeleportPhysics);
	GetController()->SetControlRotation(Face);
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		int32 i = 0;
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->SetActorLocation(Ground(Out + Face.RotateVector(FVector(-60.0f + 110.0f * (i / 2), i % 2 ? 120.0f : -120.0f, 0.0f))), false, nullptr, ETeleportType::TeleportPhysics);
				It->SetActorRotation(Face);
				++i;
			}
		}
		Director->ClearFar(5000.0f);
	}
	Dark = 1.6f;
	BKAsset::Play2D(this, TEXT("Train"), 0.8f);
	Tell(FString::Printf(TEXT("Станция «%s»"), *To->Station));
	NoteUntil = RealTime() + 5.0;
}

void ABKHero::MetroKeys(const APlayerController* PC)
{
	const int32 Count = Stations.Num();
	if (Count == 0 || PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::BackSpace) || FVector::Dist2D(GetActorLocation(), Metro->GetActorLocation()) > 1100.0f)
	{
		Metro.Reset();
		return;
	}
	const int32 Was = Choice;
	if (PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::S) || PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		++Choice;
	}
	if (PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::W) || PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		--Choice;
	}
	if (PC->WasInputKeyJustPressed(EKeys::PageDown) || PC->WasInputKeyJustPressed(EKeys::D))
	{
		Choice += 9;
	}
	if (PC->WasInputKeyJustPressed(EKeys::PageUp) || PC->WasInputKeyJustPressed(EKeys::A))
	{
		Choice -= 9;
	}
	Choice = (Choice % Count + Count) % Count;
	if (Choice != Was)
	{
		BKAsset::Play2D(this, TEXT("Dry"), 0.25f, 1.6f);
	}
	if (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		Ride(Stations[Choice] == Metro.Get() ? nullptr : Stations[Choice]);
	}
}

// ---------------------------------------------------------------- Every frame

bool ABKHero::IsBusy() const
{
	const ABKDirector* Director = ABKDirector::Get(this);
	return Director && Director->Screen != EBKScreen::None;
}

void ABKHero::DoAim(float Yaw, float Pitch)
{
	const ABKDirector* Director = ABKDirector::Get(this);
	if (IsBusy())
	{
		return;
	}
	const FBKGun* Gun = GetGun();
	const float Speed = (Director && Director->Save ? Director->Save->Mouse * 0.1f : 1.0f) * FMath::Lerp(1.0f, Gun && Gun->Zoom < 40.0f ? 0.35f : 0.68f, bFly ? 0.0f : AimAlpha);
	Super::DoAim(Yaw * Speed, Pitch * Speed);
}

void ABKHero::SetFly(bool bOn)
{
	if (bOn == bFly || IsDead() || Metro.IsValid())
	{
		return;
	}
	if (Car.IsValid())
	{
		Car->Leave();
	}
	bFly = bOn;
	if (bFly)
	{
		FlyFrom = GetActorLocation();
		SetActorEnableCollision(false);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		SetActorLocation(GetActorLocation() + FVector(0, 0, 60), false, nullptr, ETeleportType::TeleportPhysics);
		GetFirstPersonMesh()->SetVisibility(false, true);
		Tell(TEXT("Ноклип включён. N: выйти, Tab: следующее место, колесо: скорость"));
	}
	else
	{
		FVector Spot = FlyFrom;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKFly), false, this);
		const FVector From = GetActorLocation() + FVector(0, 0, 40);
		if (GetWorld()->LineTraceSingleByObjectType(Hit, From, From - FVector(0, 0, 60000), FCollisionObjectQueryParams(ECC_WorldStatic), Params) && Hit.Normal.Z > 0.5f)
		{
			Spot = Hit.Location + FVector(0, 0, 100);
		}
		SetActorEnableCollision(true);
		SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		FallSpeed = 0.0f;
		GetFirstPersonMesh()->SetVisibility(true, true);
		Spark->SetVisibility(false);
		SparkLight->SetVisibility(false);
		Torch->SetVisibility(false);
		ShowHeld();
		Tell(TEXT("Ноклип выключен"));
	}
}

void ABKHero::Fly(const APlayerController* PC, float DT)
{
	const FRotationMatrix Turn(GetControlRotation());
	const FVector Ahead = Turn.GetUnitAxis(EAxis::X), Right = Turn.GetUnitAxis(EAxis::Y);
	auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key) ? 1.0f : 0.0f; };
	const FVector Way = Ahead * (Down(EKeys::W) - Down(EKeys::S)) + Right * (Down(EKeys::D) - Down(EKeys::A)) + FVector(0, 0, 1) * (Down(EKeys::SpaceBar) - Down(EKeys::LeftControl));
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { FlySpeed = FMath::Min(FlySpeed * 1.35f, 20000.0f); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { FlySpeed = FMath::Max(FlySpeed / 1.35f, 150.0f); }
	FVector Spot = GetActorLocation() + Way.GetClampedToMaxSize(1.0f) * FlySpeed * (1.0f + 3.0f * Down(EKeys::LeftShift)) * DT;
	Spot.Z = FMath::Clamp(Spot.Z, -9000.0, 150000.0);
	if (PC->WasInputKeyJustPressed(EKeys::T)) { Torch->ToggleVisibility(); }
	const ABKDirector* Director = ABKDirector::Get(this);
	if (Director && PC->WasInputKeyJustPressed(EKeys::Tab) && Director->Places.Num() > 0)
	{
		FlyPlace = (FlyPlace + 1) % Director->Places.Num();
		Spot = Director->Places[FlyPlace] + FVector(0, 0, 170);
		if (Director->PlaceNames.IsValidIndex(FlyPlace))
		{
			Tell(Director->PlaceNames[FlyPlace]);
		}
	}
	SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
}

void ABKHero::DoMove(float Right, float Forward)
{
	if (!Car.IsValid() && !Metro.IsValid() && !bFly && !IsBusy())
	{
		WishForward = Forward;
		Super::DoMove(Right, Forward);
	}
}

void ABKHero::DoJumpStart()
{
	if (Car.IsValid() || Metro.IsValid() || bFly || IsBusy())
	{
		return;
	}
	if (bIsCrouched)
	{
		bWantCrouch = false;
		UnCrouch();
		return;
	}
	if (Stamina > 0.05f)
	{
		if (GetCharacterMovement()->IsMovingOnGround())
		{
			Stamina = FMath::Max(0.0f, Stamina - 0.07f);
		}
		Super::DoJumpStart();
	}
}

float ABKHero::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bFly || IsBusy())
	{
		return 0.0f;
	}
	const float Taken = Super::TakeDamage(Car.IsValid() ? Damage * 0.25f : Damage, DamageEvent, EventInstigator, DamageCauser);
	if (Taken > 0.0f)
	{
		Hurt = FMath::Min(1.0f, Hurt + 0.35f + Taken / 160.0f);
		HurtFrom = DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation();
		Shake(2.6f);
		BKAsset::Play2D(this, TEXT("Hurt"), 0.6f, FMath::FRandRange(0.92f, 1.06f));
		if (Doing == EDo::Heal)
		{
			Doing = EDo::Nothing;
		}
		if (IsDead())
		{
			if (Car.IsValid())
			{
				Car->Leave();
			}
			GetFirstPersonMesh()->SetVisibility(false, true);
			if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
			{
				Body->Play(TEXT("Death/MM_Death_Front_01"), 1.0f, true, true);
			}
		}
	}
	return Taken;
}

void ABKHero::Heal(float Amount)
{
	if (!IsDead())
	{
		CurrentHP = FMath::Min(MaxHP, CurrentHP + Amount);
		OnDamaged.Broadcast(GetHPPercent());
	}
}

float ABKHero::GetAbilityReady(int32 Index) const
{
	const double Left = ReadyAt[Index] - RealTime();
	return Left <= 0.0 ? 1.0f : 1.0f - static_cast<float>(Left / Cooldowns[Index]);
}

void ABKHero::Keys(const APlayerController* PC, float DeltaSeconds)
{
	if (Metro.IsValid())
	{
		MetroKeys(PC);
		return;
	}
	if (Car.IsValid())
	{
		if (PC->WasInputKeyJustPressed(EKeys::E))
		{
			Car->Leave();
		}
		return;
	}

	bWantSprint = PC->IsInputKeyDown(EKeys::LeftShift);
	if (PC->WasInputKeyJustPressed(EKeys::LeftControl))
	{
		bWantCrouch = true;
	}
	if (PC->WasInputKeyJustReleased(EKeys::LeftControl))
	{
		bWantCrouch = false;
	}
	if (bWantCrouch && !bIsCrouched)
	{
		Crouch();
	}
	else if (!bWantCrouch && bIsCrouched)
	{
		UnCrouch();
	}
	bWantAim = PC->IsInputKeyDown(EKeys::RightMouseButton) || CVarAim.GetValueOnGameThread() > 0;

	if (PC->WasInputKeyJustPressed(EKeys::One)) { Hold(0); }
	if (PC->WasInputKeyJustPressed(EKeys::Two)) { Hold(1); }
	if (PC->WasInputKeyJustPressed(EKeys::Three)) { Hold(2); }
	if (PC->WasInputKeyJustPressed(EKeys::Four)) { Hold(3); }
	if (PC->WasInputKeyJustPressed(EKeys::Q)) { Hold(LastHeld); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { Cycle(1); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { Cycle(-1); }
	if (PC->WasInputKeyJustPressed(EKeys::R)) { Reload(); }
	if (PC->WasInputKeyJustPressed(EKeys::G)) { Drop(); }
	if (PC->WasInputKeyJustPressed(EKeys::V) || PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton)) { Shove(); }
	if (PC->WasInputKeyJustPressed(EKeys::T))
	{
		Torch->ToggleVisibility();
		BKAsset::Play2D(this, TEXT("Dry"), 0.4f, 1.3f);
	}
	if (PC->IsInputKeyDown(EKeys::LeftMouseButton))
	{
		Trigger(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
	}

	if (PC->WasInputKeyJustPressed(EKeys::Z) && GetAbilityReady(0) >= 1.0f) { UseSlide(); }
	if (PC->WasInputKeyJustPressed(EKeys::X) && GetAbilityReady(1) >= 1.0f) { UseEcho(); }
	if (PC->WasInputKeyJustPressed(EKeys::C) && GetAbilityReady(2) >= 1.0f) { UseSlow(); }

	// what is in front of the hands
	const double Now = RealTime();
	if (Now >= NextLook)
	{
		NextLook = Now + 0.12;
		const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
		const FVector Look = GetControlRotation().Vector();
		ABKUse* Best = nullptr;
		float BestScore = 0.62f;
		for (TActorIterator<ABKUse> It(GetWorld()); It; ++It)
		{
			const FVector Way = It->GetUsePoint() - Eye;
			const float Far = static_cast<float>(Way.Size());
			if (Far > It->GetUseRange() + 60.0f || !It->CanUse(this))
			{
				continue;
			}
			const float Score = static_cast<float>(FVector::DotProduct(Way / FMath::Max(1.0f, Far), Look)) + (Far < 110.0f ? 0.15f : 0.0f);
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = *It;
			}
		}
		Near = Best;
	}
	if (PC->WasInputKeyJustPressed(EKeys::E) && Near.IsValid())
	{
		Near->Use(this);
		Near.Reset();
		NextLook = 0.0;
	}
}

void ABKHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = RealTime();
	const float DT = FMath::Min(DeltaSeconds, 0.1f);
	if (!bDressed)
	{
		bDressed = true;
		BK::Dress(GetFirstPersonMesh(), TEXT("/Game/Birkun/People/SK_HeroArms"), nullptr);
		BK::Dress(GetMesh(), TEXT("/Game/Birkun/People/SK_Hero"), nullptr);
		FBKLook Look;
		Look.Face = 4;
		Look.Top = TEXT("buttonDown_tie_blazer");
		Look.Legs = TEXT("slacks_belt");
		Look.Jacket = Look.Trousers = FLinearColor(0.012f, 0.022f, 0.065f);
		Look.Shirt = FLinearColor(0.60f, 0.61f, 0.62f);
		Look.Hair = 0;
		Look.Dark = 0.95f;
		Look.Seed = 0.33f;
		if (BKPeople::Dress(GetFirstPersonMesh(), Look, true))
		{
			BKPeople::Give(HandModel, GetFirstPersonMesh());
		}
		if (!BK::WearFace(this, GetMesh(), TEXT("/Game/Birkun/People/SK_Hero"), TEXT("Mirfayz")) && BKPeople::Dress(GetMesh(), Look))
		{
			BKPeople::Give(BodyModel, GetMesh());
		}
		ShowHeld();
	}
	if (bSlow && (Now >= SlowUntil || IsDead()))
	{
		EndSlow();
	}
	HitMark = FMath::Max(0.0f, HitMark - DT);
	Hurt = FMath::Max(0.0f, Hurt - DT * 0.9f);
	Dark = FMath::Max(0.0f, Dark - DT);
	if (SparkLeft > 0.0f)
	{
		SparkLeft -= DT;
		if (SparkLeft <= 0.0f)
		{
			Spark->SetVisibility(false);
			SparkLight->SetVisibility(false);
		}
	}
	if (IsDead())
	{
		return;
	}
	if (Car.IsValid())
	{
		SetActorLocation(Car->GetActorLocation() + FVector(0, 0, 60), false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (IsBusy())
	{
		Pace(DT);
		Hands(DT);
		return;
	}
	if (const APlayerController* Pad = Cast<APlayerController>(GetController()))
	{
		if (Pad->WasInputKeyJustPressed(EKeys::N))
		{
			SetFly(!bFly);
		}
		if (bFly)
		{
			Fly(Pad, DeltaSeconds);
			return;
		}
	}

	WishForward = 0.0f;
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		WishForward = (PC->IsInputKeyDown(EKeys::W) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::S) ? 1.0f : 0.0f);
		Keys(PC, DT);
	}
	Pace(DT);
	Hands(DT);
	Slide(Now);
}

void ABKHero::Pace(float DT)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const bool bSprint = bWantSprint && !bWantAim && !bIsCrouched && WishForward > 0.5f && Stamina > (bSprinting ? 0.0f : 0.15f) && Doing != EDo::Reload && Doing != EDo::Heal;
	bSprinting = bSprint;
	Stamina = FMath::Clamp(Stamina + (bSprint && Speed > 300.0f ? -DT / 11.0f : DT / (Speed < 20.0f ? 4.0f : 7.0f)), 0.0f, 1.0f);
	AimAlpha = FMath::FInterpTo(AimAlpha, bWantAim && GetGun() && Doing == EDo::Nothing && !bSprint ? 1.0f : 0.0f, DT, GetGun() && GetGun()->Zoom < 40.0f ? 9.0f : 12.0f);
	SprintAlpha = FMath::FInterpTo(SprintAlpha, bSprint && Speed > 380.0f && Doing == EDo::Nothing ? 1.0f : 0.0f, DT, 9.0f);

	const float Heavy = GetGun() && !GetGun()->IsPistol() ? 1.0f : 1.06f;
	const float Weak = GetHPPercent() < 0.25f ? 0.82f : 1.0f;
	float Goal = bSprint ? 640.0f : 430.0f;
	if (WishForward < -0.5f)
	{
		Goal = 330.0f;
	}
	Goal = FMath::Lerp(Goal, 230.0f, AimAlpha);
	if (Doing == EDo::Heal)
	{
		Goal = 130.0f;
	}
	Move->MaxWalkSpeed = Goal * Heavy * Weak;
	Move->MaxWalkSpeedCrouched = 215.0f;

	// eyes follow the height of the body smoothly
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	EyeHeight = FMath::FInterpTo(EyeHeight, bIsCrouched ? 106.0f : 160.0f, DT, 11.0f);
	GetFirstPersonCameraComponent()->SetRelativeLocation(FVector(0.0f, 0.0f, EyeHeight - Half));

	// steps
	const bool bGround = Move->IsMovingOnGround();
	if (bGround && Speed > 40.0f && !bSliding)
	{
		const float Stride = bIsCrouched ? 120.0f : FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 640.0f), FVector2f(145.0f, 235.0f), Speed);
		const float Was = Walked;
		Walked += Speed * DT / Stride;
		if (FMath::FloorToInt32(Was) != FMath::FloorToInt32(Walked))
		{
			BKAsset::Play2D(this, FMath::RandBool() ? TEXT("StepA") : TEXT("StepB"), bIsCrouched ? 0.09f : FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 640.0f), FVector2f(0.16f, 0.42f), Speed), FMath::FRandRange(0.9f, 1.1f));
		}
		BobAlpha = FMath::FInterpTo(BobAlpha, FMath::GetMappedRangeValueClamped(FVector2f(80.0f, 640.0f), FVector2f(0.25f, 1.0f), Speed), DT, 7.0f);
	}
	else
	{
		BobAlpha = FMath::FInterpTo(BobAlpha, 0.0f, DT, 6.0f);
	}
	if (!bGround)
	{
		FallSpeed = static_cast<float>(-GetVelocity().Z);
	}
	else if (FallSpeed > 180.0f)
	{
		DipSpeed -= FMath::Min(FallSpeed * 0.16f, 150.0f);
		BKAsset::Play2D(this, TEXT("Land"), FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 900.0f), FVector2f(0.2f, 0.8f), FallSpeed));
		FallSpeed = 0.0f;
	}
	BKSpring(Dip, DipSpeed, 190.0f, 19.0f, DT);

	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		Body->Stance = GetGun() ? (GetGun()->IsPistol() ? 2 : 1) : 0;
		Body->Guard = GetGun() ? GetGun()->Guard : FVector::ZeroVector;
		Body->bAim = bWantAim || GetWorld()->GetTimeSeconds() < NextShot + 0.8;
		Body->AimPitch = FRotator::NormalizeAxis(GetControlRotation().Pitch);
		Body->bCrouch = bIsCrouched;
	}
}

void ABKHero::Hands(float DT)
{
	UBKAnim* Arms = Cast<UBKAnim>(GetFirstPersonMesh()->GetAnimInstance());
	if (!Arms)
	{
		return;
	}
	const FBKGun* Gun = GetGun();
	const float Clock = static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0));

	// the gun lags behind the eyes a little
	const FRotator Look = GetControlRotation();
	const FRotator Moved = (Look - LastLook).GetNormalized();
	LastLook = Look;
	const FVector2D Drag(FMath::Clamp(Moved.Yaw / FMath::Max(0.004f, DT), -420.0, 420.0), FMath::Clamp(Moved.Pitch / FMath::Max(0.004f, DT), -420.0, 420.0));
	Sway = FMath::Vector2DInterpTo(Sway, Drag, DT, 9.0f);

	// recoil is a spring
	BKSpring(Recoil, RecoilSpeed, 330.0f, 27.0f, DT);
	BKSpring(RecoilAngle, RecoilTurn, 300.0f, 24.0f, DT);
	Bloom = FMath::Max(0.0f, Bloom - DT * 5.5f);

	const bool bPistol = Gun && Gun->IsPistol();
	const bool bThing = !Gun;
	FVector At = bThing ? FVector(40, 13, -19) : bPistol ? FVector(47, 8.5f, -16.5f) : FVector(CVarGunX.GetValueOnGameThread(), CVarGunY.GetValueOnGameThread(), CVarGunZ.GetValueOnGameThread());
	float Pitch = 0.5f, Yaw = bPistol ? -1.0f : -1.5f, Roll = bPistol ? -2.0f : -1.0f;

	if (Gun)
	{
		// the sights come exactly to the line of sight
		const FVector Line = Gun->FrontSight - Gun->RearSight;
		const float Slope = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Line.Z), static_cast<float>(Line.Y)));
		const FQuat Level(FVector(1, 0, 0), FMath::DegreesToRadians(-Slope));
		const FVector Rear = Level.RotateVector(Gun->RearSight);
		const FVector Aim(((bPistol ? 47.0f : Gun->Zoom < 40.0f ? 17.0f : FMath::Max(26.0f, static_cast<float>(Rear.Y) + 13.0f)) - Rear.Y), 0.0f, -Rear.Z);
		At.Z -= bPistol ? 0.0f : (Gun->Muzzle.Z - 2.2f) * 0.75f;	// a barrel high above the grip
		if (Guns[Held].Id == static_cast<int32>(EBKItem::Smg))
		{
			At += FVector(-4.0f, -2.5f, 5.5f);	// a short one is held closer to the eyes
		}
		At = FMath::Lerp(At, Aim, AimAlpha);
		Pitch = FMath::Lerp(Pitch, -Slope, AimAlpha);
		Yaw = FMath::Lerp(Yaw, 0.0f, AimAlpha);
		Roll = FMath::Lerp(Roll, 0.0f, AimAlpha);
	}

	const float Calm = FMath::Lerp(1.0f, 0.13f, AimAlpha);
	const float Step = Walked * PI;
	const float Hard = BobAlpha * Calm;
	At += FVector(0.0f, FMath::Sin(Step) * 1.5f, -FMath::Abs(FMath::Cos(Step)) * 1.5f + 0.6f) * Hard;
	Roll += FMath::Sin(Step) * 1.8f * Hard;
	Pitch += FMath::Cos(Step * 2.0f) * 0.8f * Hard;
	At += FVector(0.0f, FMath::PerlinNoise1D(Clock * 0.5f), FMath::Sin(Clock * 1.6f) * 0.4f) * 0.55f * Calm;
	At += FVector(0.0f, -Sway.X * 0.010f, -Sway.Y * 0.008f) * Calm;
	Yaw -= static_cast<float>(Sway.X) * 0.016f * Calm;
	Pitch -= static_cast<float>(Sway.Y) * 0.014f * Calm;
	Roll += static_cast<float>(Sway.X) * 0.012f * Calm;
	At.Z += FMath::Clamp(static_cast<float>(GetVelocity().Z) * -0.004f, -3.0f, 3.0f) * Calm + Dip * 0.35f;

	// running with the gun across the chest
	if (SprintAlpha > 0.001f)
	{
		At = FMath::Lerp(At, At + (bPistol || bThing ? FVector(-8, 2, -9) : FVector(-3, -5, -7)), SprintAlpha);
		Pitch = FMath::Lerp(Pitch, bPistol || bThing ? 34.0f : -14.0f, SprintAlpha);
		Yaw = FMath::Lerp(Yaw, bPistol || bThing ? 0.0f : -44.0f, SprintAlpha);
		Roll = FMath::Lerp(Roll, bPistol ? 0.0f : 16.0f, SprintAlpha);
		At += FVector(0.0f, FMath::Sin(Step) * 2.4f, -FMath::Abs(FMath::Cos(Step)) * 2.4f) * SprintAlpha;
	}
	if (bIsCrouched && !bThing)
	{
		Roll -= 6.0f * (1.0f - AimAlpha);
	}

	FVector Guard = Gun ? Gun->Guard : FVector(3.0f, 2.0f, -2.0f);
	if (Doing != EDo::Nothing)
	{
		DoTime += DT;
		const float T = FMath::Clamp(DoTime / FMath::Max(0.05f, DoLength), 0.0f, 1.0f);
		using namespace BKHand;
		switch (Doing)
		{
		case EDo::Equip:
		{
			const float Down = 1.0f - Part(T, 0.0f, 1.0f);
			At += FVector(-6.0f, 4.0f, -26.0f) * Down;
			Pitch -= 38.0f * Down;
			Roll += 14.0f * Down;
			break;
		}
		case EDo::Reload:
		{
			const float Tilt = Part(T, 0.0f, 0.14f) * (1.0f - Part(T, 0.84f, 1.0f));
			At += FVector(-3.0f, -3.0f, 1.5f) * Tilt;
			Roll -= (bPistol ? 14.0f : 24.0f) * Tilt;
			Pitch += (bPistol ? 14.0f : 9.0f) * Tilt;
			At.Z += -1.6f * Bump(T, 0.16f, 0.22f, 0.30f) + 1.8f * Bump(T, 0.56f, 0.61f, 0.70f);
			const FVector Mag = Gun ? Gun->Magazine : FVector::ZeroVector;
			const FVector Away = Mag + FVector(9.0f, -14.0f, -30.0f);
			if (T < 0.16f) { Guard = FMath::Lerp(Guard, Mag, Part(T, 0.0f, 0.16f)); }
			else if (T < 0.36f) { Guard = FMath::Lerp(Mag, Away, Part(T, 0.18f, 0.36f)); }
			else if (T < 0.60f) { Guard = FMath::Lerp(Away, Mag, Part(T, 0.40f, 0.60f)); }
			else { Guard = FMath::Lerp(Mag, Guard, Part(T, 0.70f, 0.92f)); }
			Pitch += 5.0f * Bump(T, 0.74f, 0.79f, 0.86f);
			if (T >= 0.6f && !bDoHalf && Gun)
			{
				bDoHalf = true;
				FSlot& Slot = Guns[Held];
				const int32 Need = Gun->Mag - Slot.Mag;
				const int32 Give = Slot.Reserve < 0 ? Need : FMath::Min(Need, Slot.Reserve);
				Slot.Mag += Give;
				if (Slot.Reserve >= 0)
				{
					Slot.Reserve -= Give;
				}
			}
			break;
		}
		case EDo::Shove:
		{
			const float Push = Bump(T, 0.0f, 0.34f, 1.0f);
			At += FVector(17.0f, -8.0f, 3.0f) * Push;
			Yaw -= 52.0f * Push;
			Roll -= 18.0f * Push;
			if (T >= 0.3f && !bDoHalf)
			{
				bDoHalf = true;
				ShoveHit();
			}
			break;
		}
		case EDo::Throw:
		{
			const float Back = Bump(T, 0.0f, 0.34f, 0.5f);
			const float Out = Part(T, 0.34f, 0.55f);
			At += FVector(-16.0f, 6.0f, 14.0f) * Back + FVector(34.0f, -6.0f, -6.0f) * Out;
			if (T >= 0.48f && !bDoHalf)
			{
				bDoHalf = true;
				--Grenades;
				HandModel->SetVisibility(false);
				FActorSpawnParameters Spawn;
				Spawn.Owner = this;
				Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
				if (ABKGrenade* Bomb = GetWorld()->SpawnActor<ABKGrenade>(ABKGrenade::StaticClass(), Eye + Look.Vector() * 50.0f, Look, Spawn))
				{
					Bomb->Launch(Look.Vector() * 1350.0f + FVector(0, 0, 330) + GetVelocity() * 0.6f, false);
				}
				BKAsset::Play2D(this, TEXT("Swing"), 0.6f, 0.9f);
			}
			break;
		}
		case EDo::Heal:
			At = FVector(42.0f, 2.0f, -15.0f) + FVector(0.0f, FMath::Sin(DoTime * 7.0f) * 2.0f, FMath::Sin(DoTime * 9.0f) * 1.2f);
			Guard += FVector(0.0f, 3.0f + FMath::Cos(DoTime * 7.0f) * 4.0f, 3.0f);
			Pitch = 24.0f;
			break;
		default:
			break;
		}
		if (DoTime >= DoLength)
		{
			const EDo Was = Doing;
			Doing = EDo::Nothing;
			if (Was == EDo::Heal)
			{
				--Medkits;
				Heal(MaxHP * 0.7f);
				Tell(TEXT("Здоровье восстановлено"));
			}
			if ((Was == EDo::Heal && Medkits <= 0) || (Was == EDo::Throw && Grenades <= 0))
			{
				Hold(Guns[0].Id >= 0 ? 0 : 1);
			}
			else if (Was == EDo::Throw)
			{
				Hold(2);
			}
		}
	}

	At += Recoil * 0.055f * FMath::Lerp(1.0f, 0.65f, AimAlpha);
	Pitch += static_cast<float>(RecoilAngle.X) * 0.32f * FMath::Lerp(1.0f, 0.3f, AimAlpha);
	Yaw += static_cast<float>(RecoilAngle.Y) * 0.12f * Calm;
	Roll += static_cast<float>(RecoilAngle.Z) * 0.2f * FMath::Lerp(1.0f, 0.4f, AimAlpha);

	Arms->Rig = EBKRig::Arms;
	Arms->Stance = bPistol || bThing ? 2 : 1;
	Arms->ArmsGun = BKHand::Place(At, Pitch, Yaw, Roll);
	Arms->bPalms = bPistol && Doing != EDo::Reload;
	Arms->Guard = Guard;
	Arms->ArmsLeft = UBKAnim::LeftHand(Arms->bPalms, Guard);

	// a scope covers the eye, the gun itself is not needed then
	const bool bScope = Gun && Gun->Zoom < 40.0f && AimAlpha > 0.86f;
	if (bScope != bScoped)
	{
		bScoped = bScope;
		GetFirstPersonMesh()->SetVisibility(!bScope && !Car.IsValid(), true);
		Spark->SetVisibility(false);
	}
}

void ABKHero::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	const float DT = FMath::Min(DeltaTime, 0.1f);
	Trauma = FMath::Max(0.0f, Trauma - DT * (4.0f + Trauma * 2.2f));
	const float Clock = static_cast<float>(FMath::Fmod(RealTime(), 1000.0));
	const FRotator Rattle(FMath::PerlinNoise1D(Clock * 23.0f) * Trauma, FMath::PerlinNoise1D(Clock * 21.0f + 40.0f) * Trauma * 0.7f, FMath::PerlinNoise1D(Clock * 19.0f + 80.0f) * Trauma);
	if (Car.IsValid())
	{
		Car->GetView(OutResult, GetControlRotation(), DT);
		OutResult.Rotation += Rattle * 0.6f;
		return;
	}
	const FBKGun* Gun = GetGun();
	const float Step = Walked * PI;
	const FRotationMatrix Axes(OutResult.Rotation);
	const float Calm = FMath::Lerp(1.0f, 0.25f, AimAlpha);
	OutResult.Location += Axes.GetScaledAxis(EAxis::Y) * FMath::Sin(Step) * 1.5f * BobAlpha * Calm;
	OutResult.Location.Z += (-FMath::Abs(FMath::Cos(Step)) * 2.6f + 1.2f) * BobAlpha * Calm + Dip * 0.5f;
	const float Aside = static_cast<float>(FVector::DotProduct(GetVelocity(), Axes.GetScaledAxis(EAxis::Y)));
	LeanView = FMath::FInterpTo(LeanView, FMath::Clamp(Aside * 0.0032f, -1.7f, 1.7f), DT, 7.0f);
	OutResult.Rotation.Roll += LeanView + FMath::Sin(Step) * 0.35f * BobAlpha * Calm;
	OutResult.Rotation.Pitch += Dip * 0.25f + static_cast<float>(RecoilAngle.X) * 0.03f;
	OutResult.Rotation += Rattle;
	const float Base = 88.0f + 5.0f * SprintAlpha;
	OutResult.FOV = FMath::Lerp(Base, Gun ? Gun->Zoom : Base, FMath::SmoothStep(0.0f, 1.0f, AimAlpha));
}

// ---------------------------------------------------------------- Abilities

void ABKHero::Slide(double Now)
{
	if (bSliding && Now >= SlideUntil)
	{
		bSliding = false;
		GetCharacterMovement()->GroundFriction = SavedFriction;
		GetCharacterMovement()->BrakingDecelerationWalking = SavedBraking;
	}
	// while sliding, throw aside everyone in the way
	if (Now < SlideUntil)
	{
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			const TArray<ABKInfected*> Copy = Director->GetInfected();
			for (ABKInfected* It : Copy)
			{
				if (IsValid(It) && !It->IsDead() && !SlideHits.Contains(It) && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 210.0f)
				{
					SlideHits.Add(It);
					It->Knock((It->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() * 800.0f + FVector(0, 0, 350), 1.8f, 35.0f, this);
				}
			}
		}
	}
}

void ABKHero::UseSlide()
{
	const double Now = RealTime();
	ReadyAt[0] = Now + Cooldowns[0];
	SlideUntil = Now + 0.55;
	SlideHits.Reset();
	if (!bSliding)
	{
		bSliding = true;
		SavedFriction = GetCharacterMovement()->GroundFriction;
		SavedBraking = GetCharacterMovement()->BrakingDecelerationWalking;
		GetCharacterMovement()->GroundFriction = 0.6f;
		GetCharacterMovement()->BrakingDecelerationWalking = 200.0f;
	}
	FVector Direction = GetVelocity().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}
	LaunchCharacter(Direction * 1900.0f + FVector(0, 0, 60.0f), true, true);
	BKAsset::Play2D(this, TEXT("Swing"), 0.8f, 0.7f);
}

void ABKHero::UseEcho()
{
	ReadyAt[1] = RealTime() + Cooldowns[1];
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Look = GetControlRotation().Vector();
	if (ABKEcho* Phone = GetWorld()->SpawnActor<ABKEcho>(ABKEcho::StaticClass(), GetFirstPersonCameraComponent()->GetComponentLocation() + Look * 45.0f, GetControlRotation(), Params))
	{
		Phone->Throw(Look * 1250.0f + FVector(0, 0, 220.0f));
		BKAsset::Play2D(this, TEXT("Swing"), 0.6f, 1.2f);
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			Director->AddEcho(Phone);
		}
	}
}

void ABKHero::UseSlow()
{
	const double Now = RealTime();
	ReadyAt[2] = Now + Cooldowns[2];
	SlowUntil = Now + 4.5;
	bSlow = true;
	UGameplayStatics::SetGlobalTimeDilation(this, 0.3f);
	CustomTimeDilation = 2.2f;
}

void ABKHero::EndSlow()
{
	bSlow = false;
	CustomTimeDilation = 1.0f;
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
}

void ABKHero::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (bSlow)
	{
		EndSlow();
	}
	Super::EndPlay(EndPlayReason);
}
