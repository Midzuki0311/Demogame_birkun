// Bir kun: Mirfayz. Movement, guns in the hands, abilities, cars and metro

#include "BKField.h"
#include "BKCampaign.h"

#include "BKNet.h"
#include "Net/UnrealNetwork.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerState.h"
#include "UObject/ConstructorHelpers.h"
#include "BKAnim.h"
#include "BKPeople.h"
#include "BKGuns.h"
#include "BKLife.h"
#include "Engine/DamageEvents.h"
#include "BKRide.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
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
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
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

static TAutoConsoleVariable<float> CVarPhoneX(TEXT("bk.PhoneX"), 40.0f, TEXT("The phone: from the eyes"));
static TAutoConsoleVariable<float> CVarPhoneS(TEXT("bk.PhoneS"), 1.3f, TEXT("The phone: size in the own hand"));
static TAutoConsoleVariable<float> CVarPhoneT(TEXT("bk.PhoneT"), 72.0f, TEXT("The phone: how the forearm stands"));
static TAutoConsoleVariable<float> CVarPhoneY(TEXT("bk.PhoneY"), 7.0f, TEXT("The phone: to the right"));
static TAutoConsoleVariable<float> CVarPhoneZ(TEXT("bk.PhoneZ"), -8.0f, TEXT("The phone: up"));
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

ABKHero::ABKHero(const FObjectInitializer& Init)
	: Super(Init)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(40.0f);
	bAlwaysRelevant = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bStayBasedInAir = true;		// a jump inside a moving train ends in the same train
	GetCharacterMovement()->StayBasedInAirHeight = 260.0f;
	Tags.Add(FName("Player"));

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	GetMesh()->SetSkeletalMeshAsset(Manny.Object);
	GetMesh()->SetAnimInstanceClass(UBKAnim::StaticClass());
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// the eyes do not depend on the animation, the arms hang on the eyes
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	Camera->bUsePawnControlRotation = true;
	Camera->bEnableFirstPersonFieldOfView = true;
	Camera->bEnableFirstPersonScale = true;
	Camera->FirstPersonFieldOfView = 70.0f;
	Camera->FirstPersonScale = 0.6f;

	ArmsMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Arms"));
	ArmsMesh->SetupAttachment(Camera);
	ArmsMesh->SetRelativeTransform(FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(0.0f, 0.0f, -160.0f)));
	ArmsMesh->SetOnlyOwnerSee(true);
	ArmsMesh->SetCastShadow(false);
	ArmsMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	ArmsMesh->SetCollisionProfileName(FName("NoCollision"));
	ArmsMesh->SetSkeletalMeshAsset(Manny.Object);
	ArmsMesh->SetAnimInstanceClass(UBKAnim::StaticClass());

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
	SparkLight->SetRelativeLocation(FVector(135.0f, 8.0f, 22.0f));		// far from the sleeves: up close every fold became a stripe
	SparkLight->SetIntensity(9000.0f);
	SparkLight->SetSourceRadius(22.0f);
	SparkLight->SetSoftSourceRadius(45.0f);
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
	Move->MaxAcceleration = 2100.0f;
	Move->BrakingDecelerationWalking = 1900.0f;
	Move->GroundFriction = 7.5f;
	Move->JumpZVelocity = 440.0f;
	Move->AirControl = 0.28f;
	Move->MaxStepHeight = 45.0f;
	Move->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
	Move->BrakingDecelerationFalling = 1500.0f;

	// friends play together, nobody has to be caught cheating: the own player is right about his place
	Move->bServerAcceptClientAuthoritativePosition = true;
	Move->bIgnoreClientMovementErrorChecksAndCorrection = true;
}

void ABKHero::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKHero, Person);
	DOREPLIFETIME(ABKHero, CurrentHP);
	DOREPLIFETIME(ABKHero, Life);
	DOREPLIFETIME(ABKHero, Bleed);
	DOREPLIFETIME(ABKHero, Help);
	DOREPLIFETIME_CONDITION(ABKHero, Show, COND_SkipOwner);
}

double ABKHero::RealTime() const
{
	return GetWorld()->GetRealTimeSeconds();
}

void ABKHero::BeginPlay()
{
	Super::BeginPlay();
	EyeHeight = 160.0f;
	Spark->SetStaticMesh(BKAsset::Mesh(TEXT("/Engine/BasicShapes/Plane.Plane")));
	if (UMaterialInterface* Fire = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_FX_Muzzle.M_FX_Muzzle"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Spark->SetMaterial(0, Fire);
	}
	Guns[0] = FSlot{ static_cast<int32>(EBKItem::Smg), 40, 240 };
	Guns[1] = FSlot{ static_cast<int32>(EBKItem::Pistol), 15, -1 };
	Grenades = 1;
	Medkits = 1;
	// the crowd walks over the street canals, a hero steps down into the water
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("BKAriq")))
		{
			GetCapsuleComponent()->IgnoreActorWhenMoving(*It, true);
		}
	}
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Enlist(this);
	}
	Suit();
	OnRep_Life();
	OnRep_Show();
}

void ABKHero::SetPerson(int32 Who)
{
	Person = Who;
	Suit();
}

void ABKHero::OnRep_Person()
{
	Suit();
}

/** Clothes and the face of the friend this player has become */
void ABKHero::Suit()
{
	if (Person < 0 || SuitOf == Person || !HasActorBegunPlay())
	{
		return;
	}
	SuitOf = Person;
	const FBKLook Look = FBKLook::Friend(Person);
	SetActorScale3D(FVector(1.0f));
	GetMesh()->SetRelativeScale3D(FVector(FBKLook::Tall(Person)));
	static const TCHAR* const Faces[] = { TEXT("Mirfayz"), TEXT("Asadbek"), TEXT("Aiti"), TEXT("Amirbek"), TEXT("Kamron") };
	const FString Model = Person == 0 ? FString(TEXT("/Game/Birkun/People/SK_Hero")) : FString::Printf(TEXT("/Game/Birkun/People/SK_Friend_%d"), Person - 1);
	if (!BK::WearFace(this, GetMesh(), *Model, Faces[FMath::Clamp(Person, 0, 4)]) && BKPeople::Dress(GetMesh(), Look))
	{
		BKPeople::Give(BodyModel, GetMesh());
		FBKGun::Seat(BodyModel, IsLocallyControlled() ? GetGun() : Show.Item < FBKGun::Num ? &FBKGun::Get(Show.Item) : nullptr);
	}
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
	}
}

FString ABKHero::GetNick() const
{
	const APlayerState* State = GetPlayerState();
	const FString Name = State ? State->GetPlayerName() : FString();
	const FString Own = BKStory::Word(FString::Printf(TEXT("Герой %d"), FMath::Max(0, Person)), FString::Printf(TEXT("Player %d"), FMath::Max(0, Person) + 1));
	const ABKDirector* Director = ABKDirector::Get(this);
	// a name that the player has typed himself is stronger
	return Director && Director->GetHumans() > 1 && !Name.IsEmpty() && !Name.StartsWith(TEXT("Player")) ? Name : Own;
}

FLinearColor ABKHero::GetColor() const
{
	static const FLinearColor All[5] = { FLinearColor(0.80f, 0.82f, 0.86f), FLinearColor(1.0f, 0.72f, 0.25f), FLinearColor(0.35f, 0.75f, 1.0f), FLinearColor(1.0f, 0.42f, 0.35f), FLinearColor(0.55f, 0.95f, 0.6f) };
	return All[FMath::Clamp(Person, 0, 4)];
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
	if (Held == 4 && Blade.Id >= 0)
	{
		return FBKBlade::Get(Blade.Id).Name;
	}
	return Held == 2 && Grenades > 0 ? TEXT("Граната") : Held == 3 && Medkits > 0 ? TEXT("Аптечка") : TEXT("Пустые руки");
}

int32 ABKHero::GetMag() const
{
	return Held == 4 ? Blade.Mag : GetGun() ? Guns[Held].Mag : Held == 2 ? Grenades : Held == 3 ? Medkits : 0;
}

int32 ABKHero::GetReserve() const
{
	return GetGun() ? Guns[Held].Reserve : 0;
}

bool ABKHero::Has(int32 Slot) const
{
	return Slot < 2 ? Guns[Slot].Id >= 0 : Slot == 2 ? Grenades > 0 : Slot == 3 ? Medkits > 0 : Blade.Id >= 0;
}

/** The best of what is left */
void ABKHero::HoldAny()
{
	for (const int32 Slot : { 0, 1, 4, 2, 3 })
	{
		if (Has(Slot))
		{
			Hold(Slot);
			return;
		}
	}
	Doing = EDo::Nothing;
	ShowHeld();
}

void ABKHero::Strip()
{
	Guns[0] = Guns[1] = Blade = FSlot();
	Grenades = Medkits = 0;
	Held = 4;
	LastHeld = 4;
	bPhone = false;
	Doing = EDo::Nothing;
	ShowHeld();
}

/** Things are not made for this: after some blows they break */
void ABKHero::Wear(int32 Much)
{
	if (Blade.Id < 0 || Much <= 0)
	{
		return;
	}
	Blade.Mag -= Much;
	if (Blade.Mag > 0)
	{
		return;
	}
	const FBKBlade& Spec = FBKBlade::Get(Blade.Id);
	BKAsset::Play2D(this, Spec.Kind == 3 ? TEXT("Bottle") : TEXT("HitWoodA"), 0.9f, 0.8f);
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		const FVector At = GetFirstPersonCameraComponent()->GetComponentLocation() + GetControlRotation().Vector() * 70.0f;
		Fx->Chips(At, FVector::UpVector, 9, Spec.Kind == 3 ? FLinearColor(0.02f, 0.07f, 0.03f) : Spec.Kind == 1 ? FLinearColor(0.35f, 0.2f, 0.1f) : FLinearColor(0.3f, 0.3f, 0.3f), 2.6f, Spec.Kind == 3, 240.0f);
	}
	Tell(Spec.Kind == 3 ? FString(TEXT("Бутылка разбилась")) : FString::Printf(TEXT("%s: сломалось"), Spec.Name));
	Blade = FSlot();
	HoldAny();
}

void ABKHero::Hold(int32 Slot)
{
	if (!Has(Slot))
	{
		return;
	}
	if (Slot != Held)
	{
		LastHeld = Held;
	}
	Held = Slot;
	bPhone = false;
	ShowHeld();
	Begin(EDo::Equip, 0.42f);
	BKAsset::Play2D(this, TEXT("Equip"), 0.45f, FMath::FRandRange(0.95f, 1.05f));
}

/** The glass looks at the one who holds it */
static void SeatPhone(USceneComponent* Thing, float Scale)
{
	FBKGun::Seat(Thing, nullptr);
	Thing->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(FVector(0, 0, -1), FVector(0, 1, 0)).ToQuat(), FVector(0.4f, 4.6f * Scale, 1.5f + 1.5f * Scale), FVector(Scale)) * Thing->GetRelativeTransform());
}

void ABKHero::ShowHeld()
{
	if (bPhone)
	{
		UStaticMesh* Body = BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Phone"));
		HandModel->SetStaticMesh(Body);
		BodyModel->SetStaticMesh(Body);
		const int32 Slot = HandModel->GetMaterialIndex(FName("AR_Screen"));
		if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Army/M_AR_Screen.M_AR_Screen"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			if (UMaterialInstanceDynamic* Lit = HandModel->CreateDynamicMaterialInstance(FMath::Max(0, Slot), Skin))
			{
				Lit->SetTextureParameterValue(FName("Picture"), Glass);
			}
		}
		Show.Item = 102;
		SeatPhone(HandModel, CVarPhoneS.GetValueOnGameThread());
		SeatPhone(BodyModel, 1.0f);
		GetFirstPersonMesh()->SetVisibility(true, true);
		HandModel->SetVisibility(true);
		Spark->SetVisibility(false);
		Bloom = 0.0f;
		return;
	}
	HandModel->EmptyOverrideMaterials();
	HandModel->SetRelativeScale3D(FVector::OneVector);
	FString Path;
	if (const FBKGun* Gun = GetGun())
	{
		Path = Gun->Path();
		Spark->SetRelativeLocation(Gun->Muzzle - Gun->Base() + FVector(0, 6, 0));
	}
	else if (Held == 2 && Grenades > 0)
	{
		Path = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67");
	}
	else if (Held == 3 && Medkits > 0)
	{
		Path = TEXT("/Game/Birkun/Weapons/SM_WPN_Medkit");
	}
	else if (Held == 4 && Blade.Id >= 0)
	{
		Path = FBKBlade::Get(Blade.Id).Path();
	}
	UStaticMesh* Model = Path.IsEmpty() ? nullptr : BKAsset::Mesh(Path);
	HandModel->SetStaticMesh(Model);
	Show.Item = !Model ? 255 : Held < 2 ? static_cast<uint8>(Guns[Held].Id) : Held == 4 ? static_cast<uint8>(110 + Blade.Id) : static_cast<uint8>(Held + 98);		// 100 grenade, 101 medkit, 110 and more: things to hit with
	BodyModel->SetStaticMesh(Model);
	FBKGun::Seat(HandModel, GetGun());
	FBKGun::Seat(BodyModel, GetGun());
	GetFirstPersonMesh()->SetVisibility(Model != nullptr && !Car.IsValid(), true);
	Spark->SetVisibility(false);
	HandModel->SetVisibility(!Car.IsValid());
	Bloom = 0.0f;
}

void ABKHero::Cycle(int32 Way)
{
	for (int32 i = 1; i < Slots; ++i)
	{
		const int32 Slot = ((Held + Way * i) % Slots + Slots) % Slots;
		if (Has(Slot))
		{
			Hold(Slot);
			return;
		}
	}
}

void ABKHero::PutDown(EBKItem Item, int32 Mag, int32 Reserve, bool bFar)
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
	ServerDrop(Item, Mag, Reserve, At, GetVelocity() * 0.7f + Look * (bFar ? 330.0f : 90.0f) + FVector(0, 0, 130));
}

void ABKHero::ServerDrop_Implementation(EBKItem Item, int32 Mag, int32 Reserve, FVector_NetQuantize At, FVector_NetQuantize Velocity)
{
	const FTransform Spot(FRotator(0.0f, GetActorRotation().Yaw + 60.0f, 0.0f), At);
	ABKPickup* New = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Spot, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (New)
	{
		New->Item = Item;
		New->Mag = Mag;
		New->Reserve = Reserve;
		New->FinishSpawning(Spot);
		New->Throw(Velocity);
	}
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
	else if (Held == 4 && Blade.Id >= 0)
	{
		PutDown(FBKBlade::Item(Blade.Id), Blade.Mag, 0, true);
		Blade = FSlot();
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
	HoldAny();
}

bool ABKHero::Wants(const ABKPickup* From)
{
	if (!From || !IsUp())
	{
		return false;
	}
	switch (From->Item)
	{
	case EBKItem::Ammo:
		if (Guns[0].Id >= 0)
		{
			Guns[0].Reserve = FBKGun::Get(Guns[0].Id).Reserve;
			BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
			Tell(TEXT("Патроны пополнены"));
		}
		else if (Guns[1].Id >= 0 && Guns[1].Reserve >= 0)
		{
			Guns[1].Reserve = FMath::Max(Guns[1].Reserve, 60);
			BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
			Tell(TEXT("Патроны пополнены"));
		}
		else
		{
			Tell(TEXT("Сначала найдите большое оружие"));
		}
		return false;	// the box never ends
	case EBKItem::Naswai:
		if (bSlow)
		{
			Tell(TEXT("Пока хватит: прошлый ещё держит"));
			return false;
		}
		return true;
	case EBKItem::Grenade:
		if (Grenades >= 3)
		{
			Tell(TEXT("Больше трёх гранат не унести"));
			return false;
		}
		return true;
	case EBKItem::Medkit:
		if (Medkits >= 2)
		{
			Tell(TEXT("Больше двух аптечек не унести"));
			return false;
		}
		return true;
	default:
		break;
	}
	if (FBKBlade::Is(From->Item))
	{
		const int32 Kind = FBKBlade::Of(From->Item);
		if (Blade.Id == Kind && Blade.Mag >= (From->Mag > 0 ? From->Mag : FBKBlade::Get(Kind).Uses))
		{
			Tell(TEXT("Такое уже в руках"));
			return false;
		}
		return true;
	}
	const int32 Id = static_cast<int32>(From->Item);
	const FBKGun& Gun = FBKGun::Get(Id);
	const FSlot& Place = Guns[Gun.Slot];
	if (Place.Id == Id && (Gun.Reserve < 0 ? Place.Reserve < 0 || From->Reserve >= 0 && Place.Mag + Place.Reserve >= 45 : Place.Reserve >= Gun.Reserve))
	{
		Tell(Gun.Reserve < 0 ? TEXT("Такое оружие уже есть") : TEXT("Патронов уже полный запас"));
		return false;
	}
	return true;
}

/** The host has given the thing to this player */
void ABKHero::ClientGot_Implementation(EBKItem Item, int32 InMag, int32 InReserve)
{
	if (Item == EBKItem::Naswai)
	{
		Naswai();
		return;
	}
	if (Item == EBKItem::Grenade || Item == EBKItem::Medkit)
	{
		int32& Count = Item == EBKItem::Grenade ? Grenades : Medkits;
		++Count;
		BKAsset::Play2D(this, TEXT("Equip"), 0.6f, 1.12f);
		return;
	}
	if (FBKBlade::Is(Item))
	{
		if (Blade.Id >= 0)
		{
			PutDown(FBKBlade::Item(Blade.Id), Blade.Mag, 0, false);
		}
		const int32 Kind = FBKBlade::Of(Item);
		Blade = FSlot{ Kind, InMag > 0 ? InMag : FBKBlade::Get(Kind).Uses, 0 };
		if (Held == 4 || !GetGun())
		{
			Hold(4);
		}
		return;
	}
	const int32 Id = static_cast<int32>(Item);
	const FBKGun& Gun = FBKGun::Get(Id);
	FSlot& Place = Guns[Gun.Slot];
	const int32 Mag = InMag >= 0 ? InMag : Gun.Mag;
	const int32 Reserve = InReserve >= 0 ? InReserve : Gun.Reserve < 0 ? -1 : Gun.Reserve / 2;
	if (Place.Id == Id && Gun.Reserve < 0 && Reserve >= 0)
	{
		Place.Reserve += Mag + Reserve;		// a pistol with counted rounds
		BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
		return;
	}
	if (Place.Id == Id && Gun.Reserve >= 0)
	{
		Place.Reserve = FMath::Min(Gun.Reserve, Place.Reserve + Mag + Reserve);
		BKAsset::Play2D(this, TEXT("Ammo"), 0.7f);
		return;
	}
	if (Place.Id >= 0)
	{
		// one big gun and one pistol: the old one stays on the ground
		PutDown(static_cast<EBKItem>(Place.Id), Place.Mag, Place.Reserve, false);
	}
	Place = FSlot{ Id, Mag, Reserve };
	Hold(Gun.Slot);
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
	ServerAct(Gun->IsPistol() ? 1 : 0);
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

void ABKHero::ServerShove_Implementation(FVector_NetQuantizeNormal Look)
{
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Director)
	{
		return;
	}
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
		Director->MulticastSound(TEXT("Thud"), GetActorLocation(), 0.8f, FMath::FRandRange(0.95f, 1.15f), 2500.0f);
	}
}

// ---------------------------------------------------------------- Blows

/** Who is under the blow. The own machine sees it first, the host counts the harm */
void ABKHero::Blow()
{
	const ABKDirector* Director = ABKDirector::Get(this);
	if (!Director || Blade.Id < 0)
	{
		return;
	}
	const FBKBlade& Spec = FBKBlade::Get(Blade.Id);
	const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector Look = GetControlRotation().Vector();
	struct FNear { ABKInfected* Who; float Score; FVector At; bool bHead; };
	TArray<FNear> All;
	for (ABKInfected* It : Director->GetInfected())
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		// the nearest point of the body to the line of the eyes
		const float Low = It->IsLying() ? -78.0f : -62.0f, High = It->IsLying() ? -60.0f : 78.0f;
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(Eye, Eye + Look * Spec.Reach, It->GetActorLocation() + FVector(0, 0, Low), It->GetActorLocation() + FVector(0, 0, High), A, B);
		const float Far = static_cast<float>(FVector::Dist(Eye, B)), Aside = static_cast<float>(FVector::Dist(A, B));
		const float Wide = Spec.Many > 1 ? 82.0f : 58.0f;
		if (Far > Spec.Reach + 42.0f || Aside > Wide)
		{
			continue;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKBlow), false, this);
		Params.AddIgnoredActor(It);
		if (GetWorld()->LineTraceTestByChannel(Eye, It->GetActorLocation() + FVector(0, 0, 30), ECC_Visibility, Params))
		{
			continue;
		}
		const FVector Flat = (It->GetActorLocation() - Eye).GetSafeNormal2D();
		const float Part = static_cast<float>(FVector::DotProduct(Look.GetSafeNormal2D(), Flat));
		const double Aim = Eye.Z + Look.Z * Far - It->GetActorLocation().Z;
		All.Add({ It, Aside + Far * 0.25f - Part * 30.0f, B, Aim > 46.0 && Aside < 34.0f });
	}
	All.Sort([](const FNear& A, const FNear& B) { return A.Score < B.Score; });
	TArray<FBKHit> Hits;
	for (int32 i = 0; i < FMath::Min(All.Num(), Spec.Many); ++i)
	{
		FBKHit Hit;
		Hit.Who = All[i].Who;
		Hit.bHead = All[i].bHead;
		Hit.Damage = Spec.Damage * (i ? 0.6f : 1.0f) * (bSlow ? 1.3f : 1.0f);
		Hit.Way = (All[i].Who->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		Hits.Add(Hit);
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Impact(FMath::Lerp(All[i].At, Eye + Look * 60.0f, 0.2), -Look, true);
		}
	}
	if (Hits.Num())
	{
		ServerSwing(Hits, static_cast<uint8>(Blade.Id));
		HitMark = 0.2f;
		bHitKill = false;
		bHitHead = Hits[0].bHead;
		BKAsset::Play2D(this, Spec.Kind == 0 ? TEXT("Cut") : Spec.Kind == 2 ? TEXT("Clang") : Spec.Kind == 3 ? TEXT("Bottle") : TEXT("Bonk"), 0.95f, FMath::FRandRange(0.93f, 1.08f));
		Shake(0.35f + Spec.Force * 0.0011f);
		RecoilSpeed += FVector(-90.0f, 0.0f, 0.0f);
		Wear(1);
		return;
	}
	// a shop window, a wall, a table
	const FVector End = Eye + Look * (Spec.Reach + 15.0f);
	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKBlow), true, this);
	Params.bReturnFaceIndex = true;
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Wall, Eye, End, ECC_Visibility, Params);
	if (ABKBreak* City = ABKBreak::Get(this))
	{
		FBKFind Thing;
		if (City->Find(Eye, bWall ? FVector(Wall.ImpactPoint) + Look * (ABKBreak::Ghost(Wall) ? 60.0f : 3.0f) : End, Thing))
		{
			Thing.Strike.Force = static_cast<uint8>(FMath::Clamp(Spec.Damage * 1.6f, 30.0f, 230.0f));
			ServerStrikes({ Thing.Strike });
			Wear(Spec.Kind == 3 ? 1 : FMath::RandBool() ? 1 : 0);
			return;
		}
		if (bWall)
		{
			if (ABKFx* Fx = ABKFx::Get(this))
			{
				Fx->Struck(Wall.ImpactPoint, Wall.ImpactNormal, ABKBreak::Stuff(Wall), 0.5f);
			}
			BKAsset::Play2D(this, Spec.Kind == 3 ? TEXT("Bottle") : Spec.Kind == 1 ? TEXT("HitWoodB") : TEXT("Clang"), 0.55f, FMath::FRandRange(0.9f, 1.15f));
			RecoilSpeed += FVector(-130.0f, 0.0f, 0.0f);
			Shake(0.3f);
			if (Spec.Kind == 3)
			{
				Wear(1);
			}
		}
	}
}

void ABKHero::ServerSwing_Implementation(const TArray<FBKHit>& Hits, uint8 BladeId)
{
	const FBKBlade& Spec = FBKBlade::Get(BladeId);
	bool bKill = false;
	for (int32 i = 0; i < FMath::Min(Hits.Num(), 4); ++i)
	{
		const FBKHit& It = Hits[i];
		if (!IsValid(It.Who) || It.Who->IsDead() || FVector::Dist(It.Who->GetActorLocation(), GetActorLocation()) > Spec.Reach + 190.0f)
		{
			continue;
		}
		// he did not hear anybody: one blow is enough
		const bool bQuiet = !It.Who->IsHunting();
		It.Who->Wound(FMath::Clamp(It.Damage, 0.0f, 160.0f) * (bQuiet ? 3.0f : 1.0f), It.Way, It.bHead, this);
		if (It.Who->IsDead())
		{
			bKill = true;
		}
		else
		{
			It.Who->Knock(FVector(It.Way) * Spec.Force + FVector(0, 0, Spec.Force * 0.18f), Spec.Force > 400.0f ? 1.0f : 0.55f, 0.0f, this);
		}
	}
	if (bKill)
	{
		ClientKill();
	}
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->AlertAround(GetActorLocation(), Spec.Kind == 2 ? 900.0f : 520.0f);
	}
}

/** White powder in the eyes: they see nothing and choke */
void ABKHero::ServerFoam_Implementation(FVector_NetQuantizeNormal Look)
{
	MulticastFoam(Look);
	const ABKDirector* Director = ABKDirector::Get(this);
	if (!Director)
	{
		return;
	}
	const TArray<ABKInfected*> Copy = Director->GetInfected();
	for (ABKInfected* It : Copy)
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		const FVector Way = It->GetActorLocation() - GetActorLocation();
		if (Way.Size() < 460.0f && FVector::DotProduct(Way.GetSafeNormal(), FVector(Look)) > 0.72f)
		{
			It->Knock(Way.GetSafeNormal2D() * 90.0f, 2.2f, 0.0f, this);
		}
	}
}

void ABKHero::MulticastFoam_Implementation(FVector_NetQuantizeNormal Look)
{
	if (!IsLocallyControlled())
	{
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			for (int32 i = 1; i < 4; ++i)
			{
				Fx->Puff(GetActorLocation() + FVector(0, 0, 30) + FVector(Look) * 90.0f * i, FLinearColor(0.9f, 0.92f, 0.94f, 0.35f), 22.0f, 120.0f, 1.4f, FVector(Look) * 190.0f);
			}
		}
		BKAsset::Play(this, TEXT("Foam"), GetActorLocation(), 0.7f, 1.0f, 2200.0f);
	}
}

void ABKHero::ServerToss_Implementation(uint8 BladeId, int32 Uses, FVector_NetQuantize At, FVector_NetQuantize Velocity)
{
	const FTransform Spot(FRotator(0.0f, FVector(Velocity).Rotation().Yaw + 90.0f, 0.0f), At);
	if (ABKThrown* New = GetWorld()->SpawnActorDeferred<ABKThrown>(ABKThrown::StaticClass(), Spot, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		New->Launch(BladeId, FMath::Clamp(Uses, 1, 99), Velocity);
		New->FinishSpawning(Spot);
	}
}

/** Movements that the others have to see: 0 reload, 1 reload of a pistol, 2 pain, 3 a blow */
void ABKHero::ServerAct_Implementation(uint8 What)
{
	MulticastAct(What);
}

void ABKHero::MulticastAct_Implementation(uint8 What)
{
	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (!Body)
	{
		return;
	}
	if (What == 3)
	{
		if (!IsLocallyControlled())
		{
			static const TCHAR* const Blows[3] = { TEXT("Unarmed/Attack/MM_Attack_01"), TEXT("Unarmed/Attack/MM_Attack_02"), TEXT("Unarmed/Attack/MM_Attack_03") };
			Body->Play(Blows[FMath::RandRange(0, 2)], 1.45f, true, false, 0.0f, 0.08f);
			BKAsset::Play(this, TEXT("Swing"), GetActorLocation(), 0.5f, FMath::FRandRange(0.9f, 1.1f), 1500.0f);
		}
	}
	else if (What < 2)
	{
		Body->Load(What ? 1.5f : 2.2f);
		if (!IsLocallyControlled())
		{
			BKAsset::Play(this, What ? TEXT("ReloadPistol") : TEXT("Reload"), GetActorLocation(), 0.4f, 1.0f, 1500.0f);
		}
	}
	else
	{
		Body->Flinch(-GetActorForwardVector(), 12.0f);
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
	if (Held == 4)
	{
		if (Doing != EDo::Nothing && !(Doing == EDo::Equip && DoTime > DoLength * 0.6f))
		{
			return;
		}
		if (Blade.Id < 0)
		{
			if (bPressed)
			{
				Shove();	// bare hands
			}
			return;
		}
		if (Stamina < 0.05f)
		{
			return;
		}
		++Swings;
		const FBKBlade& Spec = FBKBlade::Get(Blade.Id);
		Begin(EDo::Swing, Spec.Time * (Stamina < 0.25f ? 1.35f : 1.0f));
		Stamina = FMath::Max(0.0f, Stamina - 0.035f - Spec.Time * 0.045f);
		BKAsset::Play2D(this, TEXT("Swing"), 0.7f, FMath::FRandRange(0.92f, 1.08f) * (Spec.Time > 0.7f ? 0.82f : 1.0f));
		ServerAct(3);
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
		ServerBomb(Muzzle, Look * 3000.0f + FVector(0, 0, 190), true);
		ServerShot(static_cast<uint8>(Guns[Held].Id), Muzzle);
	}
	else
	{
		FVector End = Muzzle;
		for (int32 i = 0; i < Gun.Pellets; ++i)
		{
			const FVector Way = FMath::VRandCone(Look, FMath::DegreesToRadians(Wide));
			FBKBullet& New = Bullets.AddDefaulted_GetRef();
			New.At = Eye;
			New.Speed = Way * Gun.Speed();
			New.Power = Gun.Damage * (bSlow ? 1.2f : 1.0f);
			New.Left = Gun.Pierce;
			New.Gun = static_cast<uint8>(Guns[Held].Id);
			if (i < 3)
			{
				End = Sight(Eye, Way);
				if (ABKFx* Fx = ABKFx::Get(this))
				{
					Fx->Tracer(Muzzle, End);
				}
			}
		}
		FlyBullets(FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.008f, 0.033f));
		ServerShot(static_cast<uint8>(Guns[Held].Id), End);
	}
	ShotAt = GetWorld()->GetTimeSeconds();

	Bloom = FMath::Min(Bloom + Gun.Kick * 0.55f, 3.2f);
	const float Soft = FMath::Lerp(1.0f, 0.72f, AimAlpha) * (bIsCrouched ? 0.8f : 1.0f);
	AddControllerPitchInput(-Gun.Kick * Soft * 0.42f);
	AddControllerYawInput(FMath::FRandRange(-0.35f, 0.35f) * Gun.Kick * Soft * 0.42f);
	RecoilSpeed += FVector(-165.0f - Gun.Kick * 55.0f, FMath::FRandRange(-14.0f, 14.0f), 18.0f + Gun.Kick * 10.0f);
	RecoilTurn += FVector(75.0f + Gun.Kick * 55.0f, FMath::FRandRange(-40.0f, 40.0f), FMath::FRandRange(-55.0f, 55.0f));

	const FString Sound = FString(TEXT("Shot")) + Gun.Sound;
	BKAsset::Play2D(this, *Sound, 1.0f, FMath::FRandRange(0.97f, 1.03f));
	// the street answers when the burst is over
	TailAt = GetWorld()->GetTimeSeconds() + (Gun.bAuto ? Gun.Rate * 1.45 : 0.03);
	TailOf = Gun.Sound;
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
}

void ABKHero::ServerHits_Implementation(const TArray<FBKHit>& Hits)
{
	bool bKill = false;
	for (const FBKHit& It : Hits)
	{
		if (IsValid(It.Who) && !It.Who->IsDead())
		{
			It.Who->Wound(FMath::Clamp(It.Damage, 0.0f, 400.0f), It.Way, It.bHead, this);
			bKill |= It.Who->IsDead();
		}
	}
	if (bKill)
	{
		ClientKill();
	}
}

void ABKHero::ClientKill_Implementation()
{
	HitMark = 0.26f;
	bHitKill = true;
}

void ABKHero::ServerShot_Implementation(uint8 GunId, FVector_NetQuantize To)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->AlertAround(GetActorLocation(), FBKGun::Get(GunId).Loud());
	}
	MulticastShot(GunId, To);
}

void ABKHero::MulticastShot_Implementation(uint8 GunId, FVector_NetQuantize To)
{
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Flinch(-GetActorForwardVector(), 2.5f);
	}
	if (IsLocallyControlled())
	{
		return;
	}
	// the shot of another player
	const FBKGun& Gun = FBKGun::Get(GunId);
	const FVector Muzzle = BodyModel->GetComponentTransform().TransformPosition(Gun.Muzzle - Gun.Base());
	ShotAt = GetWorld()->GetTimeSeconds();
	SparkLeft = 0.05f;
	SparkLight->SetVisibility(true);
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		Fx->Puff(Muzzle + GetActorForwardVector() * 6.0f, FLinearColor(1.0f, 0.62f, 0.25f, 1.0f), 12.0f, 60.0f, 0.05f, FVector::ZeroVector, 18.0f);
		if (Gun.Damage > 0.0f)
		{
			Fx->Tracer(Muzzle, To);
			if (ABKBreak* City = ABKBreak::Get(this))
			{
				City->Seen(Muzzle, To, this);
			}
		}
	}
	BKAsset::Play(this, *(FString(TEXT("Far")) + Gun.Sound), Muzzle, 0.9f, FMath::FRandRange(0.95f, 1.05f), 14000.0f);
}

void ABKHero::ServerBomb_Implementation(FVector_NetQuantize At, FVector_NetQuantize Velocity, bool bContact)
{
	const FTransform Spot(Velocity.Rotation(), At);
	if (ABKGrenade* Bomb = GetWorld()->SpawnActorDeferred<ABKGrenade>(ABKGrenade::StaticClass(), Spot, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Bomb->Launch(Velocity, bContact);
		Bomb->FinishSpawning(Spot);
	}
}

FVector ABKHero::Sight(const FVector& Eye, const FVector& Way) const
{
	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSight), true, this);
	const FVector End = Eye + Way * 30000.0f;
	return GetWorld()->LineTraceSingleByChannel(Wall, Eye, End, ECC_Visibility, Params) ? FVector(Wall.ImpactPoint) : End;
}

void ABKHero::FlyBullets(float DeltaSeconds)
{
	if (Bullets.IsEmpty())
	{
		return;
	}
	TArray<FBKHit> Hits;
	TArray<FBKStrike> Strikes;
	for (int32 i = Bullets.Num() - 1; i >= 0; --i)
	{
		if (!FlyBullet(Bullets[i], DeltaSeconds, Hits, Strikes))
		{
			Bullets.RemoveAtSwap(i);
		}
	}
	if (Hits.Num())
	{
		ServerHits(Hits);
	}
	if (Strikes.Num())
	{
		ServerStrikes(Strikes);
	}
}

void ABKHero::ServerStrikes_Implementation(const TArray<FBKStrike>& Strikes)
{
	if (ABKBreak* City = ABKBreak::Get(this))
	{
		for (int32 i = 0; i < FMath::Min(Strikes.Num(), 40); ++i)
		{
			if (IsValid(Strikes[i].Comp))
			{
				City->Take(Strikes[i]);
			}
		}
	}
}

/** One step of a bullet through everything on its way. False when it stops */
bool ABKHero::FlyBullet(FBKBullet& Bullet, float DeltaSeconds, TArray<FBKHit>& Hits, TArray<FBKStrike>& Strikes)
{
	const FBKGun& Gun = FBKGun::Get(Bullet.Gun);
	ABKFx* Fx = ABKFx::Get(this);
	ABKBreak* City = ABKBreak::Get(this);
	const ABKDirector* Director = ABKDirector::Get(this);
	Bullet.Age += DeltaSeconds;
	// air slows it down, the ground pulls it
	const FVector Pull(0, 0, -980.0f * DeltaSeconds);
	FVector Rest = (Bullet.Speed + Pull * 0.5f) * DeltaSeconds;
	Bullet.Speed = (Bullet.Speed + Pull) * FMath::Exp(-DeltaSeconds * (Gun.Pellets > 1 ? 1.6f : 0.55f));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKShot), true, this);
	Params.bReturnFaceIndex = true;
	for (int32 Step = 0; Step < 12; ++Step)
	{
		const float Length = static_cast<float>(Rest.Size());
		if (Length < 0.5f)
		{
			break;
		}
		const FVector Way = Rest / Length;
		const FVector To = Bullet.At + Rest;

		FHitResult Wall;
		const bool bWall = GetWorld()->LineTraceSingleByChannel(Wall, Bullet.At, To, ECC_Visibility, Params);
		const float WallAt = bWall ? static_cast<float>(FVector::Dist(Bullet.At, Wall.ImpactPoint)) : Length + 1.0f;

		FBKFind Thing;
		// walls of closed houses are simple boxes that nobody sees, real windows lie a bit deeper
		const float Slack = bWall && ABKBreak::Ghost(Wall) ? 150.0f : 3.0f;
		const bool bThing = City && City->Find(Bullet.At, bWall ? FVector(Wall.ImpactPoint) + Way * Slack : To, Thing);
		const float ThingAt = bThing ? static_cast<float>(FVector::Dist(Bullet.At, Thing.Point)) : Length + 1.0f;

		// bodies are checked by their bones, so a shot between an arm and the belt misses
		ABKInfected* Body = nullptr;
		float BodyAt = FMath::Min(WallAt, ThingAt);
		bool bHead = false;
		FVector BodyPoint = FVector::ZeroVector;
		if (Director)
		{
			const FVector Stop = Bullet.At + Way * FMath::Min(BodyAt, Length);
			for (ABKInfected* It : Director->GetInfected())
			{
				if (!IsValid(It) || It->IsDead() || Bullet.Past.Contains(It))
				{
					continue;
				}
				const FVector Middle = It->GetActorLocation();
				const float Scale = It->GetActorScale3D().X;
				if (FMath::PointDistToSegment(Middle, Bullet.At, Stop) > 195.0f * Scale)
				{
					continue;
				}
				const USkeletalMeshComponent* Skin = It->GetMesh();
				const FVector Head = Skin->GetBoneLocation(FName("head"));
				const FVector Neck = Skin->GetBoneLocation(FName("neck_01"));
				const FVector Hips = Skin->GetBoneLocation(FName("pelvis"));
				FVector Point;
				auto Cuts = [&](const FVector& A, const FVector& B, float Radius) -> bool
				{
					FVector P, Q;
					FMath::SegmentDistToSegmentSafe(Bullet.At, Stop, A, B, P, Q);
					Point = P;
					return FVector::DistSquared(P, Q) < FMath::Square(Radius * Scale);
				};
				const FVector Crown = Head + (Head - Neck).GetSafeNormal() * 9.0f * Scale;
				const bool bSkull = Cuts(Head, Crown, 12.5f);
				if (bSkull || Cuts(Neck, Hips, 21.0f) || Cuts(Hips, Skin->GetBoneLocation(FName("foot_l")), 12.0f) || Cuts(Hips, Skin->GetBoneLocation(FName("foot_r")), 12.0f) || Cuts(Skin->GetBoneLocation(FName("upperarm_l")), Skin->GetBoneLocation(FName("hand_l")), 8.0f) || Cuts(Skin->GetBoneLocation(FName("upperarm_r")), Skin->GetBoneLocation(FName("hand_r")), 8.0f))
				{
					const float Far = static_cast<float>(FVector::Dist(Bullet.At, Point));
					if (Far < BodyAt)
					{
						Body = It;
						BodyAt = Far;
						bHead = bSkull;
						BodyPoint = Point;
					}
				}
			}
		}

		// the far crowd has no bones, only its height and width
		if (ABKField* Field = Body ? nullptr : ABKField::Get(this))
		{
			bool bSkull = false;
			int32 Who = INDEX_NONE;
			const float Hit = Field->Shot(Bullet.At, Bullet.At + Way * FMath::Min(BodyAt, Length), bSkull, Who);
			if (Hit >= 0.0f)
			{
				const FVector Point = Bullet.At + Way * Hit;
				Field->Kill(Who, Way);
				HitMark = 0.22f;
				bHitHead = bSkull;
				bHitKill = true;
				if (Fx)
				{
					Fx->Impact(Point, -Way, true);
				}
				Bullet.Power *= 0.62f;
				if (--Bullet.Left <= 0)
				{
					return false;
				}
				Rest = To - Point;
				Bullet.Gone += Hit;
				Bullet.At = Point;
				continue;
			}
		}

		if (Body)
		{
			const float Far = FMath::GetMappedRangeValueClamped(FVector2f(1500.0f, 7000.0f), FVector2f(1.0f, Gun.Pellets > 1 ? 0.15f : 0.55f), Bullet.Gone + BodyAt);
			FBKHit& New = Hits.AddDefaulted_GetRef();
			New.Who = Body;
			New.Damage = Bullet.Power * Far * (bHead ? 3.4f : 1.0f);
			New.Way = Way;
			New.bHead = bHead;
			HitMark = 0.22f;
			bHitHead = bHead;
			bHitKill = false;
			Bullet.Past.Add(Body);
			if (Fx)
			{
				Fx->Impact(BodyPoint, -Way, true);
			}
			Bullet.Power *= 0.62f;
			if (--Bullet.Left <= 0)
			{
				return false;
			}
			Rest = To - BodyPoint;
			Bullet.Gone += BodyAt;
			Bullet.At = BodyPoint;
			continue;
		}

		if (bThing && ThingAt <= WallAt + Slack)
		{
			FBKStrike& New = Strikes.Add_GetRef(Thing.Strike);
			New.Force = static_cast<uint8>(FMath::Clamp(Bullet.Power, 8.0f, 240.0f));
			if (Fx)
			{
				Fx->Struck(Thing.Point, Thing.Normal, Thing.Stuff, 1.0f);
			}
			if (Thing.bClosed)
			{
				return false;		// lost in a dark room
			}
			// the frame and the wall round an open window are thinner than this
			const float Skip = Thing.bPane ? (Slack > 10.0f ? 42.0f : 3.0f) : 4.0f;
			Bullet.Power *= Thing.bPane ? 0.92f : 0.7f;
			Bullet.Gone += ThingAt + Skip;
			Bullet.At = Thing.Point + Way * Skip;
			Rest = Way * FMath::Max(0.0f, Length - ThingAt - Skip);
			continue;
		}

		if (bWall)
		{
			const FVector At = Wall.ImpactPoint;
			const EBKStuff Stuff = ABKBreak::Stuff(Wall);
			const float Steep = FMath::Abs(static_cast<float>(FVector::DotProduct(Way, Wall.ImpactNormal)));
			const float Size = Gun.Pellets > 1 ? 0.6f : Gun.Zoom < 30.0f ? 1.35f : Gun.IsPistol() ? 0.85f : 1.0f;
			if (City)
			{
				City->Mark(Wall, Stuff, Way, Size);
			}
			Bullet.Gone += WallAt;
			const float Left = FMath::Max(0.0f, Length - WallAt);
			// a flat hit jumps off
			if ((Stuff == EBKStuff::Stone || Stuff == EBKStuff::Metal) && Bullet.Turns > 0 && Steep < (Stuff == EBKStuff::Metal ? 0.42f : 0.28f) && FMath::FRand() < 0.7f)
			{
				--Bullet.Turns;
				const FVector Off = (FMath::GetReflectionVector(Way, Wall.ImpactNormal) + FMath::VRand() * 0.10f + FVector(Wall.ImpactNormal) * 0.05f).GetSafeNormal();
				Bullet.Speed = Off * Bullet.Speed.Size() * 0.55f;
				Bullet.Power *= 0.5f;
				Bullet.At = At + FVector(Wall.ImpactNormal) * 1.5f;
				Rest = Off * Left * 0.55f;
				Bullet.Past.Reset();
				if (Fx)
				{
					Fx->Tracer(Bullet.At, Bullet.At + Off * 1600.0f);
				}
				BKAsset::Play(this, *FString::Printf(TEXT("Ricochet%c"), TEXT('A') + FMath::RandHelper(4)), At, 0.75f, FMath::FRandRange(0.88f, 1.15f), 5000.0f);
				continue;
			}
			// a thin wall lets it through
			const float Thick = (Stuff == EBKStuff::Wood ? 11.0f : Stuff == EBKStuff::Soft ? 26.0f : Stuff == EBKStuff::Glass ? 30.0f : Stuff == EBKStuff::Metal ? 3.5f : Stuff == EBKStuff::Stone ? 5.0f : 0.0f) * Gun.Pass();
			if (Bullet.Walls > 0 && Thick > 0.0f)
			{
				FHitResult Back;
				bool bOut = GetWorld()->LineTraceSingleByChannel(Back, At + Way * Thick, At + Way * 0.4f, ECC_Visibility, Params) && !Back.bStartPenetrating;
				FVector Out = bOut ? FVector(Back.ImpactPoint) : At + Way * Thick;
				if (!bOut && Stuff == EBKStuff::Glass)
				{
					bOut = true;		// one sheet
					Out = At + Way * 1.0f;
				}
				if (bOut)
				{
					--Bullet.Walls;
					if (City && Back.GetComponent())
					{
						City->Mark(Back, Stuff, Way, Size * 1.25f);
					}
					Bullet.Power *= Stuff == EBKStuff::Glass ? 0.9f : 0.62f;
					Bullet.Speed *= 0.8f;
					Bullet.At = Out + Way * 1.0f;
					Rest = Way * Left * 0.8f;
					continue;
				}
			}
			return false;
		}
		Bullet.At = To;
		Bullet.Gone += Length;
		break;
	}
	return Bullet.Age < 2.0f && Bullet.Gone < 45000.0f && Bullet.At.Z > -6000.0;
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

void ABKHero::Board(ABKCar* InCar, int32 InSeat)
{
	TakePhone(false);
	Car = InCar;
	Seat = InSeat;
	Doing = EDo::Nothing;
	bWantAim = false;
	UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	bUseControllerRotationYaw = false;
	BodyModel->SetVisibility(false);
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Seat;
		Body->bWheel = InSeat == 0;
	}
	if (IsLocallyControlled())
	{
		ShowHeld();
		ShowBody(true);
		Tell(Seat == 0 ? TEXT("W S A D ехать, Пробел ручник, V вид, H сигнал, T фары, E выйти") : TEXT("Вы пассажир. V вид, E выйти"));
		NoteUntil = RealTime() + 7.0;
	}
}

void ABKHero::Alight()
{
	Car.Reset();
	bUseControllerRotationYaw = true;
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		Body->bWheel = false;
	}
	BodyModel->SetVisibility(true);
	if (!IsFlying())
	{
		SetActorEnableCollision(true);
		if (Life == EBKLife::Up)
		{
			GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		}
	}
	if (IsLocallyControlled())
	{
		ShowBody(false);
		ShowHeld();
	}
}

/** In a car the player sees himself from behind */
void ABKHero::ShowBody(bool bSeen)
{
	if (bBodySeen == bSeen)
	{
		return;
	}
	bBodySeen = bSeen;
	TArray<USceneComponent*> Kids;
	GetMesh()->GetChildrenComponents(true, Kids);
	Kids.Add(GetMesh());
	for (USceneComponent* It : Kids)
	{
		if (UPrimitiveComponent* Part = Cast<UPrimitiveComponent>(It))
		{
			Part->SetOwnerNoSee(!bSeen);
		}
	}
}

/** On the host: moves the player wherever he sits */
void ABKHero::Place(const FVector& At, float Yaw)
{
	SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	if (IsLocallyControlled())
	{
		ClientPlace_Implementation(At, Yaw);
	}
	else
	{
		ClientPlace(At, Yaw);
	}
}

void ABKHero::ClientPlace_Implementation(FVector_NetQuantize At, float Yaw)
{
	SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	if (!Car.IsValid() && !bFly && Life == EBKLife::Up)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	FallSpeed = 0.0f;
	if (GetController())
	{
		GetController()->SetControlRotation(FRotator(0.0f, Yaw, 0.0f));
	}
}

void ABKHero::Push(const FVector& Velocity)
{
	if (IsLocallyControlled())
	{
		ClientPush_Implementation(Velocity);
	}
	else
	{
		ClientPush(Velocity);
	}
}

void ABKHero::ClientPush_Implementation(FVector_NetQuantize Velocity)
{
	if (Life == EBKLife::Up && !Car.IsValid() && !bFly)
	{
		LaunchCharacter(Velocity, true, true);
	}
}

void ABKHero::ServerUse_Implementation(ABKUse* Thing)
{
	if (IsValid(Thing) && IsUp() && !Car.IsValid() && FVector::Dist(Thing->GetUsePoint(), GetActorLocation()) < Thing->GetUseRange() + 400.0f && Thing->CanUse(this))
	{
		Thing->Use(this);
	}
}

void ABKHero::ServerLeave_Implementation()
{
	if (Car.IsValid())
	{
		Car->Leave(this);
	}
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
	if (To)
	{
		ServerMetro(To);
	}
}

/** Everybody who stands at the gate rides together */
void ABKHero::ServerMetro_Implementation(ABKMetro* To)
{
	ABKDirector* Director = ABKDirector::Get(this);
	if (!IsValid(To) || !Director || !IsUp())
	{
		return;
	}
	const FVector From = GetActorLocation();
	const FRotator Face(0.0f, To->GetActorRotation().Yaw, 0.0f);
	const FVector Out = To->GetActorTransform().TransformPosition(FVector(430.0f, 0.0f, 0.0f));
	auto Ground = [&](const FVector& At) -> FVector
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKArrive), false, this);
		return GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 160), At - FVector(0, 0, 500), ECC_Visibility, Params) ? Hit.ImpactPoint + FVector(0, 0, 104) : At + FVector(0, 0, 110);
	};
	int32 i = 0;
	auto Next = [&]() -> FVector
	{
		const FVector Spot = i == 0 ? Out : Out + Face.RotateVector(FVector(-60.0f + 110.0f * ((i - 1) / 2), i % 2 ? 120.0f : -120.0f, 0.0f));
		++i;
		return Ground(Spot);
	};
	Place(Next(), Face.Yaw);
	ClientArrive(To->Station);
	for (ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && It != this && It->IsUp() && !It->GetCar() && !It->IsFlying() && FVector::Dist(It->GetActorLocation(), From) < 2500.0f)
		{
			It->Place(Next(), Face.Yaw);
			It->ClientArrive(To->Station);
		}
	}
	for (ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It) && !It->IsRiding() && FVector::Dist(It->GetActorLocation(), From) < 9000.0f)
		{
			It->SetActorLocation(Next(), false, nullptr, ETeleportType::TeleportPhysics);
			It->SetActorRotation(Face);
		}
	}
	Director->ClearFar(5000.0f);
}

void ABKHero::WalkTo(const FVector& To, float Yaw)
{
	const ABKDirector* Director = ABKDirector::Get(this);
	if (!Director || !IsUp())
	{
		return;
	}
	const FVector From = GetActorLocation();
	Place(To, Yaw);
	ClientDoor();
	int32 i = 0;
	const FRotator Face(0.0f, Yaw, 0.0f);
	for (ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It) && !It->IsRiding() && FVector::Dist(It->GetActorLocation(), From) < 3500.0f)
		{
			It->SetActorLocation(To + Face.RotateVector(FVector(-20.0f + 60.0f * (i / 2), i % 2 ? 90.0f : -90.0f, 0.0f)), false, nullptr, ETeleportType::TeleportPhysics);
			It->SetActorRotation(Face);
			++i;
		}
	}
}

void ABKHero::ClientDoor_Implementation()
{
	Dark = 0.9f;
	BKAsset::Play2D(this, TEXT("Door"), 0.7f);
}

void ABKHero::ClientArrive_Implementation(const FString& Station)
{
	Dark = 1.6f;
	BKAsset::Play2D(this, TEXT("Train"), 0.8f);
	Tell(FString::Printf(TEXT("Станция «%s»"), *BKStory::Place(Station)));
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
	// the nearest station on the plan in the direction of the key
	FVector2f Go = FVector2f::ZeroVector;
	if (PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::S)) { Go.Y = -1.0f; }
	if (PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::W)) { Go.Y = 1.0f; }
	if (PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::D)) { Go.X = 1.0f; }
	if (PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::A)) { Go.X = -1.0f; }
	FVector2f Here;
	int32 Line = 0;
	if (!Go.IsZero() && Stations.IsValidIndex(Choice) && IsValid(Stations[Choice]) && ABKMetro::OnPlan(Stations[Choice]->Station, Here, Line))
	{
		float Least = 1.0e6f;
		for (int32 i = 0; i < Count; ++i)
		{
			FVector2f At;
			if (i == Was || !IsValid(Stations[i]) || !ABKMetro::OnPlan(Stations[i]->Station, At, Line))
			{
				continue;
			}
			const FVector2f Way = At - Here;
			const float Along = FVector2f::DotProduct(Way, Go), Aside = FMath::Abs(Way.X * Go.Y - Way.Y * Go.X);
			if (Along > 0.15f && Aside < Along * 2.6f && Along + Aside * 1.7f < Least)
			{
				Least = Along + Aside * 1.7f;
				Choice = i;
			}
		}
	}
	Choice += (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) ? 1 : 0) - (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) ? 1 : 0);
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
	if (!IsLocallyControlled())
	{
		return Show.bAway;
	}
	const ABKDirector* Director = ABKDirector::Get(this);
	return Director && (Director->Screen != EBKScreen::None || Director->bScene);
}

/** The mouse turns the head */
void ABKHero::TurnHead(APlayerController* PC)
{
	const ABKDirector* Director = ABKDirector::Get(this);
	const FBKGun* Gun = GetGun();
	const float Speed = (Director && Director->Save ? Director->Save->Mouse * 0.1f : 1.0f) * FMath::Lerp(1.0f, Gun && Gun->Zoom < 40.0f ? 0.35f : 0.68f, bFly ? 0.0f : AimAlpha);
	float X = 0.0f, Y = 0.0f;
	PC->GetInputMouseDelta(X, Y);
	AddControllerYawInput((X + PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 0.9f) * Speed);
	AddControllerPitchInput(-(Y + PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY) * 0.7f) * Speed);
}

void ABKHero::SetFly(bool bOn)
{
	if (bOn && !BKOwner::MayFly())
	{
		return;
	}
	if (bOn == bFly || !IsUp() || Metro.IsValid() || Car.IsValid())
	{
		return;
	}
	if (bOn)
	{
		TakePhone(false);
	}
	bFly = bOn;
	Show.bFly = bOn;
	if (bFly)
	{
		FlyFrom = GetActorLocation();
		SetActorEnableCollision(false);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		SetActorLocation(GetActorLocation() + FVector(0, 0, 60), false, nullptr, ETeleportType::TeleportPhysics);
		GetFirstPersonMesh()->SetVisibility(false, true);
		Tell(TEXT("Полёт включён. K: выйти, Tab: следующее место, колесо: скорость"));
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
		if (!HasAuthority())
		{
			ServerStand(Spot);
		}
		FallSpeed = 0.0f;
		GetFirstPersonMesh()->SetVisibility(true, true);
		Spark->SetVisibility(false);
		SparkLight->SetVisibility(false);
		Torch->SetVisibility(false);
		ShowHeld();
		Tell(TEXT("Полёт выключен"));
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
			Tell(BKStory::Place(Director->PlaceNames[FlyPlace]));
		}
	}
	SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
	if (!HasAuthority() && RealTime() > NextFlyWord)
	{
		NextFlyWord = RealTime() + 0.1;
		ServerFly(Spot);
	}
}

void ABKHero::ServerFly_Implementation(FVector_NetQuantize At)
{
	if (Show.bFly)
	{
		SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ABKHero::ServerStand_Implementation(FVector_NetQuantize At)
{
	SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

void ABKHero::ServerShow_Implementation(const FBKShow& New)
{
	Show = New;
	OnRep_Show();
}

/** What the others see: the thing in the hands, the torch, a ghost in the free look */
void ABKHero::OnRep_Show()
{
	if (IsLocallyControlled())
	{
		return;
	}
	FString Path;
	if (Show.Item < FBKGun::Num)
	{
		Path = FBKGun::Get(Show.Item).Path();
	}
	else if (Show.Item == 100)
	{
		Path = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67");
	}
	else if (Show.Item == 101)
	{
		Path = TEXT("/Game/Birkun/Weapons/SM_WPN_Medkit");
	}
	else if (Show.Item == 102)
	{
		Path = TEXT("/Game/Birkun/Army/SM_AR_Phone");
	}
	else if (Show.Item >= 110 && Show.Item < 110 + FBKBlade::Num)
	{
		Path = FBKBlade::Get(Show.Item - 110).Path();
	}
	BodyModel->SetStaticMesh(Path.IsEmpty() ? nullptr : BKAsset::Mesh(Path));
	FBKGun::Seat(BodyModel, Show.Item < FBKGun::Num ? &FBKGun::Get(Show.Item) : nullptr);
	if (Show.Item == 102)
	{
		SeatPhone(BodyModel, 1.0f);
	}
	Torch->SetVisibility(Show.bTorch);
	GetCharacterMovement()->MaxWalkSpeed = Show.Pace;
	SetActorHiddenInGame(Show.bFly);
	if (!Car.IsValid())
	{
		SetActorEnableCollision(!Show.bFly && Life != EBKLife::Dead);
	}
}

float ABKHero::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || IsFlying() || IsBusy() || Life == EBKLife::Dead || Damage <= 0.0f)
	{
		return 0.0f;
	}
	const float Taken = Car.IsValid() ? Damage * 0.25f : Damage;
	if (Life == EBKLife::Down)
	{
		Bleed -= Taken / 500.0f;
	}
	else
	{
		CurrentHP -= Taken;
		if (CurrentHP <= 0.0f)
		{
			SetLife(EBKLife::Down);
		}
	}
	const FVector From = DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation();
	if (IsLocallyControlled())
	{
		ClientHurt_Implementation(Taken, From);
	}
	else
	{
		ClientHurt(Taken, From);
	}
	MulticastAct(2);
	return Taken;
}

void ABKHero::ClientHurt_Implementation(float Taken, FVector_NetQuantize From)
{
	Hurt = FMath::Min(1.0f, Hurt + 0.35f + Taken / 160.0f);
	HurtFrom = From;
	Shake(2.6f);
	BKAsset::Play2D(this, TEXT("Hurt"), 0.6f, FMath::FRandRange(0.92f, 1.06f));
	if (Doing == EDo::Heal)
	{
		Doing = EDo::Nothing;
	}
}

void ABKHero::Heal(float Amount)
{
	if (Life == EBKLife::Up)
	{
		CurrentHP = FMath::Min(MaxHP, CurrentHP + Amount);
	}
}

void ABKHero::ServerHeal_Implementation()
{
	Heal(MaxHP * 0.7f);
}

void ABKHero::SetLife(EBKLife New)
{
	if (Life == New)
	{
		return;
	}
	Life = New;
	Help = 0.0f;
	if (New == EBKLife::Down)
	{
		CurrentHP = 0.0f;
		Bleed = 1.0f;
		if (Car.IsValid())
		{
			Car->Leave(this);
		}
	}
	else if (New == EBKLife::Dead)
	{
		DeadAt = GetWorld()->GetTimeSeconds();
	}
	OnRep_Life();
}

/** The same fall and the same rise on every machine */
void ABKHero::OnRep_Life()
{
	if (!HasActorBegunPlay())
	{
		return;
	}
	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	UCharacterMovementComponent* Move = GetCharacterMovement();
	switch (Life)
	{
	case EBKLife::Up:
		Tags.Remove(FName("Dead"));
		if (Body)
		{
			Body->StopAction(0.7f);
		}
		if (!Car.IsValid() && !IsFlying())
		{
			SetActorEnableCollision(true);
			if (Move->MovementMode == MOVE_None)
			{
				Move->SetMovementMode(MOVE_Falling);
			}
		}
		if (IsLocallyControlled())
		{
			ShowHeld();
		}
		break;
	case EBKLife::Down:
		if (Body && !IsLocallyControlled())
		{
			Body->Play(TEXT("Death/MM_Death_Back_01"), 1.15f, true, true);
		}
		if (IsLocallyControlled())
		{
			Metro.Reset();
			Doing = EDo::Nothing;
			UnCrouch();
			Tell(TEXT("Вы ранены. Стреляйте и ждите: друг рядом поднимет вас"));
			NoteUntil = RealTime() + 5.0;
		}
		break;
	case EBKLife::Dead:
		Tags.AddUnique(FName("Dead"));
		Move->StopMovementImmediately();
		Move->DisableMovement();
		SetActorEnableCollision(false);
		if (Body)
		{
			Body->Play(TEXT("Death/MM_Death_Back_01"), 1.15f, true, true);
		}
		if (IsLocallyControlled())
		{
			GetFirstPersonMesh()->SetVisibility(false, true);
		}
		break;
	}
}

void ABKHero::Return(const FVector& At, float Yaw, float Part)
{
	CurrentHP = MaxHP * Part;
	Bleed = 1.0f;
	SetLife(EBKLife::Up);
	Place(At, Yaw);
}

/** On the host: a standing friend next to the wounded one gets him back on his feet */
void ABKHero::Wounded(float DT)
{
	const ABKDirector* Director = ABKDirector::Get(this);
	if (!Director)
	{
		return;
	}
	bool bHelped = false;
	for (const ABKHero* It : Director->GetHeroes())
	{
		bHelped |= IsValid(It) && It != this && It->IsUp() && !It->IsFlying() && !It->GetCar() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 230.0f;
	}
	for (const ABKFriend* It : Director->GetFriends())
	{
		bHelped |= IsValid(It) && !It->IsDown() && !It->IsRiding() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 230.0f;
	}
	Help = bHelped ? Help + DT : FMath::Max(0.0f, Help - DT);
	Bleed -= bHelped ? 0.0f : DT / 45.0f;
	if (Help >= 3.0f)
	{
		CurrentHP = MaxHP * 0.35f;
		SetLife(EBKLife::Up);
	}
	else if (Bleed <= 0.0f)
	{
		SetLife(EBKLife::Dead);
	}
}

float ABKHero::GetAbilityReady(int32 Index) const
{
	const double Left = ReadyAt[Index] - RealTime();
	return Left <= 0.0 ? 1.0f : 1.0f - static_cast<float>(Left / Cooldowns[Index]);
}

void ABKHero::Keys(APlayerController* PC, float DeltaSeconds)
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
			ServerLeave();
		}
		if (PC->WasInputKeyJustPressed(EKeys::V))
		{
			Car->bInside = !Car->bInside;
			ShowBody(!Car->bInside);
		}
		return;
	}

	// legs
	const FRotationMatrix Flat(FRotator(0.0f, GetControlRotation().Yaw, 0.0f));
	const float Forward = (PC->IsInputKeyDown(EKeys::W) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::S) ? 1.0f : 0.0f) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	const float Aside = (PC->IsInputKeyDown(EKeys::D) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::A) ? 1.0f : 0.0f) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	WishForward = FMath::Clamp(Forward, -1.0f, 1.0f);
	if (IsUp())
	{
		AddMovementInput(Flat.GetUnitAxis(EAxis::X), Forward);
		AddMovementInput(Flat.GetUnitAxis(EAxis::Y), Aside);
		if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
		{
			if (bIsCrouched)
			{
				bWantCrouch = false;
				UnCrouch();
			}
			else if (Stamina > 0.05f && CanJump())
			{
				Stamina = FMath::Max(0.0f, Stamina - 0.07f);
				const FVector Foot = GetActorLocation() - FVector(0, 0, 96);
				if (Foot.Z < -55.0 && Foot.Z > -420.0 && BKGround::At(Foot.X, Foot.Y) == BKGround::Water)
				{
					// out of a canal: a strong push up the wall and over the rail
					const FVector Way = (Flat.GetUnitAxis(EAxis::X) * Forward + Flat.GetUnitAxis(EAxis::Y) * Aside).GetSafeNormal();
					LaunchCharacter(Way * 330.0 + FVector(0, 0, FMath::Sqrt(1960.0 * GetCharacterMovement()->GravityScale * (150.0 - Foot.Z))), true, true);
				}
				else
				{
					Jump();
				}
			}
		}
		else if (PC->WasInputKeyJustReleased(EKeys::SpaceBar))
		{
			StopJumping();
		}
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
	if (IsDown())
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
	if (PC->WasInputKeyJustPressed(EKeys::Tab))
	{
		TakePhone(!bPhone);
	}
	if (bPhone && !IsUp())
	{
		TakePhone(false);
	}
	if (bPhone)
	{
		bWantAim = false;
		PhoneKeys(PC);
		for (const FKey& It : { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Q, EKeys::V, EKeys::R })
		{
			if (PC->WasInputKeyJustPressed(It))
			{
				TakePhone(false);
				break;
			}
		}
		if (bPhone)
		{
			LookFor(PC);
			return;
		}
	}
	bWantAim = PC->IsInputKeyDown(EKeys::RightMouseButton) || CVarAim.GetValueOnGameThread() > 0;

	if (PC->WasInputKeyJustPressed(EKeys::One)) { Hold(0); }
	if (PC->WasInputKeyJustPressed(EKeys::Two)) { Hold(1); }
	if (PC->WasInputKeyJustPressed(EKeys::Three)) { Hold(2); }
	if (PC->WasInputKeyJustPressed(EKeys::Four)) { Hold(3); }
	if (PC->WasInputKeyJustPressed(EKeys::Five)) { Hold(4); }
	if (Held == 4)
	{
		bWantAim = false;
		if (Blade.Id == FBKBlade::Of(EBKItem::Extinguisher) && PC->IsInputKeyDown(EKeys::RightMouseButton) && (Doing == EDo::Nothing || Doing == EDo::Spray))
		{
			if (Doing == EDo::Nothing)
			{
				Begin(EDo::Spray, 0.35f);
			}
			DoTime = FMath::Min(DoTime, DoLength * 0.5f);
			const double Clock = GetWorld()->GetTimeSeconds();
			const FVector Way = GetControlRotation().Vector();
			if (Clock > NextPuff)
			{
				NextPuff = Clock + 0.05;
				if (ABKFx* Fx = ABKFx::Get(this))
				{
					const FVector Nose = GetFirstPersonCameraComponent()->GetComponentLocation() + GetControlRotation().RotateVector(FVector(62, 12, -14));
					Fx->Puff(Nose, FLinearColor(0.92f, 0.94f, 0.96f, 0.42f), 7.0f, 150.0f, 1.1f, FMath::VRandCone(Way, 0.14f) * FMath::FRandRange(420.0f, 620.0f), 0.0f, 60.0f);
				}
			}
			if (Clock > NextFoam)
			{
				NextFoam = Clock + 0.3;
				ServerFoam(Way);
				BKAsset::Play2D(this, TEXT("Foam"), 0.7f, FMath::FRandRange(0.96f, 1.04f));
				if (Blade.Mag > 1)
				{
					Wear(1);
				}
			}
		}
		else if (Blade.Id >= 0 && Blade.Id != FBKBlade::Of(EBKItem::Extinguisher) && PC->WasInputKeyJustPressed(EKeys::RightMouseButton) && Doing == EDo::Nothing)
		{
			Begin(EDo::Toss, 0.55f);
		}
	}
	if (PC->WasInputKeyJustPressed(EKeys::Q)) { Hold(LastHeld); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { Cycle(1); }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { Cycle(-1); }
	if (PC->WasInputKeyJustPressed(EKeys::R)) { Reload(); }
	if (PC->WasInputKeyJustPressed(EKeys::G)) { Drop(); }
	if (PC->WasInputKeyJustPressed(EKeys::V) || PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton)) { Shove(); }
	if (PC->WasInputKeyJustPressed(EKeys::T))
	{
		Torch->ToggleVisibility();
		Show.bTorch = Torch->IsVisible();
		BKAsset::Play2D(this, TEXT("Dry"), 0.4f, 1.3f);
	}
	if (PC->IsInputKeyDown(EKeys::LeftMouseButton))
	{
		Trigger(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
	}

	if (IsDown())
	{
		Near.Reset();
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::X) && GetAbilityReady(1) >= 1.0f) { UseEcho(); }

	LookFor(PC);
}

/** What is in front of the hands */
void ABKHero::LookFor(const APlayerController* PC)
{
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
		if (!Near->UseHere(this))
		{
			ServerUse(Near.Get());
		}
		Near.Reset();
		NextLook = 0.0;
	}
}

void ABKHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FlyBullets(DeltaSeconds);

	const double Now = RealTime();
	const float DT = FMath::Min(DeltaSeconds, 0.1f);
	if (HasAuthority() && Life == EBKLife::Down)
	{
		Wounded(DT);
	}
	if (TailAt > 0.0 && Now >= TailAt)
	{
		TailAt = 0.0;
		BKAsset::Play2D(this, *(FString(TEXT("Tail")) + TailOf), 0.8f, FMath::FRandRange(0.96f, 1.04f));
	}
	if (SparkLeft > 0.0f)
	{
		SparkLeft -= DT;
		if (SparkLeft <= 0.0f)
		{
			Spark->SetVisibility(false);
			SparkLight->SetVisibility(false);
		}
	}
	if (Car.IsValid())
	{
		// the seat carries everybody on every machine
		const FTransform At = Car->SeatPlace(Seat);
		SetActorLocationAndRotation(At.GetLocation() + FVector(0, 0, 96), FRotator(0.0f, At.Rotator().Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (!IsLocallyControlled())
	{
		Others(DT);
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!bInputReady && Person >= 0)
	{
		bInputReady = true;
		BK::Dress(GetFirstPersonMesh(), TEXT("/Game/Birkun/People/SK_HeroArms"), nullptr);
		if (BKPeople::Dress(GetFirstPersonMesh(), FBKLook::Friend(Person), true))
		{
			BKPeople::Give(HandModel, GetFirstPersonMesh());
			FBKGun::Seat(HandModel, GetGun());
		}
		if (USoundBase* Wind = BKAsset::Sound(TEXT("Wind")))
		{
			if (UAudioComponent* Air = UGameplayStatics::SpawnSoundAttached(Wind, GetCapsuleComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 0.35f))
			{
				Air->bAllowSpatialization = false;
			}
		}
		HoldAny();
	}
	if (bSlow && (Now >= SlowUntil || !IsUp()))
	{
		EndSlow();
	}
	HitMark = FMath::Max(0.0f, HitMark - DT);
	Hurt = FMath::Max(0.0f, Hurt - DT * 0.9f);
	Dark = FMath::Max(0.0f, Dark - DT);

	WishForward = 0.0f;
	bWantSprint = false;
	const bool bBusy = IsBusy();
	if (PC && !bBusy && !IsDead())
	{
		TurnHead(PC);
		if (PC->WasInputKeyJustPressed(EKeys::M))
		{
			Chart = (Chart + 1) % 3;
		}
		if (PC->WasInputKeyJustPressed(EKeys::K) || PC->WasInputKeyJustPressed(EKeys::N))
		{
			SetFly(!bFly);
		}
		if (bFly)
		{
			Fly(PC, DeltaSeconds);
		}
		else
		{
			Keys(PC, DT);
		}
	}
	if (!bFly && !IsDead())
	{
		Pace(DT);
		Hands(DT);
	}
	if (bSliding && Now >= SlideUntil)
	{
		bSliding = false;
		GetCharacterMovement()->GroundFriction = SavedFriction;
		GetCharacterMovement()->BrakingDecelerationWalking = SavedBraking;
	}

	// tell the others only what has changed
	FBKShow New = Show;
	New.bAim = (bWantAim && Held != 4) || GetWorld()->GetTimeSeconds() < ShotAt + 0.8;
	New.bFly = bFly;
	New.bAway = bBusy;
	New.Pace = static_cast<uint16>(GetCharacterMovement()->MaxWalkSpeed / 10.0f) * 10;
	New.bTorch = Torch->IsVisible();
	if (!(New == Sent))
	{
		Show = Sent = New;
		if (!HasAuthority())
		{
			ServerShow(New);
		}
	}
}

/** The body of another player */
void ABKHero::Others(float DT)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bGun = Show.Item < FBKGun::Num;
	if (ArmsMesh->IsComponentTickEnabled())
	{
		ArmsMesh->SetComponentTickEnabled(false);
		ArmsMesh->SetVisibility(false, true);
	}
	const FRotator Aim = GetBaseAimRotation();
	Camera->SetWorldRotation(Aim);		// the torch and the flash hang on it
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, (Life == EBKLife::Down ? 45.0f : bIsCrouched ? 106.0f : 160.0f) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		if (!Car.IsValid())
		{
			Body->Rig = EBKRig::Person;
		}
		FBKGun::Fit(Body, bGun ? &FBKGun::Get(Show.Item) : nullptr);
		Body->bAim = Show.bAim || Now < ShotAt + 0.8;
		Body->AimPitch = FRotator::NormalizeAxis(Aim.Pitch);
		Body->bCrouch = bIsCrouched;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	if (Speed > 60.0f && Now >= NextStep && !Car.IsValid() && !Show.bFly)
	{
		NextStep = Now + FMath::GetMappedRangeValueClamped(FVector2f(120.0f, 640.0f), FVector2f(0.62f, 0.33f), Speed);
		BKAsset::Play(this, FMath::RandBool() ? TEXT("StepA") : TEXT("StepB"), GetActorLocation() - FVector(0, 0, 85), 0.3f, FMath::FRandRange(0.88f, 1.1f), 1400.0f);
	}
}

void ABKHero::Pace(float DT)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const bool bSprint = IsUp() && bWantSprint && !bWantAim && !bIsCrouched && WishForward > 0.5f && Stamina > (bSprinting ? 0.0f : 0.15f) && Doing != EDo::Reload && Doing != EDo::Heal;
	bSprinting = bSprint;
	Stamina = bSlow ? 1.0f : FMath::Clamp(Stamina + (bSprint && Speed > 300.0f ? -DT / 11.0f : DT / (Speed < 20.0f ? 4.0f : 7.0f)), 0.0f, 1.0f);
	AimAlpha = FMath::FInterpTo(AimAlpha, bWantAim && GetGun() && Doing == EDo::Nothing && !bSprint ? 1.0f : 0.0f, DT, GetGun() && GetGun()->Zoom < 40.0f ? 9.0f : 12.0f);
	SprintAlpha = FMath::FInterpTo(SprintAlpha, bSprint && Speed > 380.0f && Doing == EDo::Nothing ? 1.0f : 0.0f, DT, 9.0f);

	const float Heavy = GetGun() && !GetGun()->IsPistol() ? 1.0f : 1.06f;
	const float Weak = GetHPPercent() < 0.25f ? 0.82f : 1.0f;
	const double Real = RealTime();
	float Goal = bSprint ? 620.0f : 400.0f;
	if (Real < LowUntil)
	{
		Goal *= 0.88f;		// it lets go
	}
	Goal *= FMath::Lerp(1.0f, 0.68f, Wet);
	if (WishForward < -0.5f)
	{
		Goal = 330.0f;
	}
	Goal = FMath::Lerp(Goal, 230.0f, AimAlpha);
	if (Doing == EDo::Heal)
	{
		Goal = 130.0f;
	}
	Move->MaxWalkSpeed = IsDown() ? 1.0f : Goal * Heavy * Weak * (bSlow && !bSlowWorld ? 1.3f : 1.0f);
	Move->MaxWalkSpeedCrouched = 215.0f;

	// eyes follow the height of the body smoothly
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	EyeHeight = FMath::FInterpTo(EyeHeight, IsDown() ? 48.0f : bIsCrouched ? 106.0f : 160.0f, DT, IsDown() ? 5.0f : 11.0f);
	GetFirstPersonCameraComponent()->SetRelativeLocation(FVector(0.0f, 0.0f, EyeHeight - Half));

	// a rink: no grip, one glides on
	if (GetWorld()->GetTimeSeconds() > NextIce)
	{
		NextIce = GetWorld()->GetTimeSeconds() + 0.12;
		const bool bWas = bIce;
		bIce = ABKFx::Ice(GetWorld(), GetActorLocation(), Half + 30.0f, this);
		if (bIce != bWas && !bSliding)
		{
			Move->GroundFriction = bIce ? 0.9f : 7.5f;
			Move->BrakingDecelerationWalking = bIce ? 170.0f : 1900.0f;
			Move->MaxAcceleration = bIce ? 620.0f : 2100.0f;
		}
	}

	// steps
	const bool bGround = Move->IsMovingOnGround();
	if (bGround && Speed > 40.0f && !bSliding)
	{
		const float Stride = bIsCrouched ? 120.0f : FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 640.0f), FVector2f(145.0f, 235.0f), Speed);
		const float Was = Walked;
		Walked += Speed * DT / Stride;
		if (FMath::FloorToInt32(Was) != FMath::FloorToInt32(Walked))
		{
			FVector Pond;
			if (ABKFx::Water(GetWorld(), GetActorLocation() + FVector(0, 0, 30), 150.0f, Pond, this))
			{
				const float Deep = static_cast<float>(Pond.Z - (GetActorLocation().Z - Half));
				Wet = FMath::Clamp(Deep / 45.0f, 0.0f, 1.0f);
				if (ABKFx* Fx = ABKFx::Get(this))
				{
					Fx->Drip(Pond + GetVelocity().GetSafeNormal2D() * 28.0f, FMath::GetMappedRangeValueClamped(FVector2f(150.0f, 620.0f), FVector2f(0.3f, 0.75f), Speed), false);
				}
				BKAsset::Play2D(this, TEXT("WaterStep"), 0.45f, FMath::FRandRange(0.9f, 1.12f));
			}
			else
			{
				Wet = 0.0f;
			}
			if (bIce)
			{
				BKAsset::Play2D(this, TEXT("Skate"), 0.35f, FMath::FRandRange(0.9f, 1.15f));
			}
			else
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

	UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance());
	if (Body && !Car.IsValid())
	{
		Body->Rig = EBKRig::Person;
		FBKGun::Fit(Body, GetGun());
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
	const FBKGun* Gun = bPhone ? nullptr : GetGun();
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
	const FBKBlade* Tool = !bPhone && Held == 4 && Blade.Id >= 0 ? &FBKBlade::Get(Blade.Id) : nullptr;
	const bool bHang = Tool && Blade.Id == FBKBlade::Of(EBKItem::Extinguisher);
	FVector At = bThing ? FVector(40, 13, -19) : bPistol ? FVector(47, 8.5f, -16.5f) : FVector(CVarGunX.GetValueOnGameThread(), CVarGunY.GetValueOnGameThread(), CVarGunZ.GetValueOnGameThread());
	float Pitch = 0.5f, Yaw = bPistol ? -1.0f : -1.5f, Roll = bPistol ? -2.0f : -1.0f;
	if (Tool)
	{
		// the thing stands in the fist and leans forward and to the middle of the view
		At = bHang ? FVector(54, 17, -1) : FVector(43, 18, -21);
		Pitch = -Tool->Lean;
		Yaw = bHang ? -6.0f : 8.0f;
		Roll = bHang ? 0.0f : -16.0f;
	}

	if (bPhone)
	{
		// in front of the eyes, a little to the right
		At = FVector(CVarPhoneX.GetValueOnGameThread(), CVarPhoneY.GetValueOnGameThread(), CVarPhoneZ.GetValueOnGameThread());
		Pitch = CVarPhoneT.GetValueOnGameThread();
		Yaw = 0.0f;
		Roll = 0.0f;
	}
	if (Gun)
	{
		// the sights come exactly to the line of sight
		const FVector Line = Gun->FrontSight - Gun->RearSight;
		const float Slope = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Line.Z), static_cast<float>(Line.Y)));
		const FQuat Level(FVector(1, 0, 0), FMath::DegreesToRadians(-Slope));
		const FVector Rear = Level.RotateVector(Gun->RearSight);
		const FVector Aim(((bPistol ? 47.0f : Gun->Zoom < 40.0f ? 17.0f : Gun->Guard.Y < 16.0f ? 40.0f : FMath::Max(26.0f, static_cast<float>(Rear.Y) + 13.0f)) - Rear.Y), 0.0f, -Rear.Z);
		At.Z += Gun->Model[0] == TEXT('/') ? 3.2f : 0.0f;
		At.Z -= bPistol ? 0.0f : FMath::Max(0.0f, static_cast<float>(Gun->Muzzle.Z) - 2.2f) * 0.6f;	// a barrel high above the grip
		At = FMath::Lerp(At, Aim, AimAlpha);
		Pitch = FMath::Lerp(Pitch, -Slope, AimAlpha);
		Yaw = FMath::Lerp(Yaw, 0.0f, AimAlpha);
		Roll = FMath::Lerp(Roll, 0.0f, AimAlpha);
	}

	const float Calm = FMath::Lerp(1.0f, 0.13f, AimAlpha);
	const float Step = Walked * PI;
	const float Hard = BobAlpha * Calm;
	At += FVector(0.0f, FMath::Sin(Step) * 1.1f, FMath::Sin(Step * 2.0f + 0.6f) * 0.55f) * Hard;
	Roll += FMath::Sin(Step) * 1.3f * Hard;
	Pitch += FMath::Sin(Step * 2.0f) * 0.5f * Hard;
	At += FVector(0.0f, FMath::PerlinNoise1D(Clock * 0.5f), FMath::Sin(Clock * 1.6f) * 0.4f) * 0.55f * Calm;
	At += FVector(0.0f, -Sway.X * 0.010f, -Sway.Y * 0.008f) * Calm;
	Yaw -= static_cast<float>(Sway.X) * 0.016f * Calm;
	Pitch -= static_cast<float>(Sway.Y) * 0.014f * Calm;
	Roll += static_cast<float>(Sway.X) * 0.012f * Calm;
	At.Z += FMath::Clamp(static_cast<float>(GetVelocity().Z) * -0.004f, -3.0f, 3.0f) * Calm + Dip * 0.35f;

	// running with the gun across the chest
	if (SprintAlpha > 0.001f)
	{
		At = FMath::Lerp(At, At + (bPistol || bThing ? FVector(-9, 1, -8) : FVector(-5, -4, -8)), SprintAlpha);
		Pitch = FMath::Lerp(Pitch, bPistol || bThing ? 28.0f : -9.0f, SprintAlpha);
		Yaw = FMath::Lerp(Yaw, bPistol || bThing ? -6.0f : -34.0f, SprintAlpha);
		Roll = FMath::Lerp(Roll, bPistol ? 0.0f : 12.0f, SprintAlpha);
		// a lying eight, like the shoulders of a runner
		At += FVector(FMath::Sin(Step * 2.0f) * 0.6f, FMath::Sin(Step) * 2.0f, FMath::Sin(Step * 2.0f + 0.6f) * 1.1f) * SprintAlpha;
		Roll += FMath::Sin(Step) * 2.6f * SprintAlpha;
		Yaw += FMath::Sin(Step) * 2.2f * SprintAlpha;
	}
	if (bIsCrouched && !bThing)
	{
		Roll -= 6.0f * (1.0f - AimAlpha);
	}

	FVector Guard = bPhone ? FVector(30.0f, -45.0f, 5.0f) : Gun ? Gun->Guard : Tool || Held == 4 ? FVector(34.0f, -12.0f, -38.0f) : FVector(3.0f, 2.0f, -2.0f);
	if (Doing != EDo::Nothing)
	{
		DoTime += DT * (bSlow && !bSlowWorld ? 1.45f : 1.0f);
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
			if (Gun && Gun->Shells()) { Guard = UBKAnim::Feed(T, Guard, Mag); }
			else if (T < 0.16f) { Guard = FMath::Lerp(Guard, Mag, Part(T, 0.0f, 0.16f)); }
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
				ServerShove(Look.Vector().GetSafeNormal2D());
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
				ServerBomb(GetFirstPersonCameraComponent()->GetComponentLocation() + Look.Vector() * 50.0f, Look.Vector() * 1350.0f + FVector(0, 0, 330) + GetVelocity() * 0.6f, false);
				BKAsset::Play2D(this, TEXT("Swing"), 0.6f, 0.9f);
			}
			break;
		}
		case EDo::Swing:
		{
			if (!Tool)
			{
				break;
			}
			const bool bStab = Blade.Id == 0 && Swings % 3 == 0;
			const float Back = Bump(T, 0.0f, 0.26f, 0.46f), Out = Bump(T, 0.26f, 0.50f, 1.0f);
			if (bStab)
			{
				At += FVector(-9.0f, 3.0f, 3.0f) * Back + FVector(27.0f, -11.0f, 6.0f) * Out;
				Pitch += -34.0f * Out;
				Roll += 12.0f * Out;
			}
			else if (bHang)
			{
				At += FVector(-14.0f, 2.0f, 4.0f) * Back + FVector(30.0f, -12.0f, 9.0f) * Out;
				Pitch += 26.0f * Out;
			}
			else
			{
				// from the shoulder down across the view, every second time from the other side
				const float Way = Swings % 2 ? 1.0f : -1.0f;
				At += FVector(-7.0f, 7.0f * Way + 2.0f, 15.0f) * Back + FVector(17.0f, -19.0f * Way - 3.0f, -3.0f) * Out;
				Pitch += (34.0f + Tool->Lean) * Back - 58.0f * Out;
				Yaw += 24.0f * Way * Back - 46.0f * Way * Out;
				Roll += -18.0f * Way * Back + 62.0f * Way * Out;
			}
			RecoilAngle.X += (Back * 5.0f - Out * 11.0f) * DT;
			if (T >= 0.40f && !bDoHalf)
			{
				bDoHalf = true;
				Blow();
			}
			break;
		}
		case EDo::Toss:
		{
			const float Back = Bump(T, 0.0f, 0.36f, 0.52f), Out = Part(T, 0.36f, 0.56f);
			At += FVector(-16.0f, 6.0f, 16.0f) * Back + FVector(34.0f, -8.0f, -6.0f) * Out;
			Pitch += 46.0f * Back - 40.0f * Out;
			if (T >= 0.5f && !bDoHalf && Blade.Id >= 0)
			{
				bDoHalf = true;
				HandModel->SetVisibility(false);
				ServerToss(static_cast<uint8>(Blade.Id), Blade.Mag, GetFirstPersonCameraComponent()->GetComponentLocation() + Look.Vector() * 55.0f, Look.Vector() * 1500.0f + FVector(0, 0, 210) + GetVelocity() * 0.6f);
				BKAsset::Play2D(this, TEXT("Swing"), 0.7f, 0.85f);
				Blade = FSlot();
			}
			break;
		}
		case EDo::Spray:
			At += FVector(5.0f, -3.0f, 4.0f + FMath::Sin(DoTime * 60.0f) * 0.25f);
			break;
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
				ServerHeal();
				Tell(TEXT("Здоровье восстановлено"));
			}
			if ((Was == EDo::Heal && Medkits <= 0) || (Was == EDo::Throw && Grenades <= 0))
			{
				HoldAny();
			}
			else if (Was == EDo::Toss)
			{
				HoldAny();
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

	if (Held == 4 && !Tool && !Car.IsValid() && !bPhone)
	{
		// bare hands are seen only when they push
		const bool bPush = Doing == EDo::Shove;
		if (GetFirstPersonMesh()->IsVisible() != bPush)
		{
			GetFirstPersonMesh()->SetVisibility(bPush, true);
			HandModel->SetVisibility(false);
			Spark->SetVisibility(false);
		}
	}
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
		Car->GetView(OutResult, GetControlRotation(), DT, Seat);
		OutResult.Rotation += Rattle * 0.6f;
		return;
	}
	const FBKGun* Gun = GetGun();
	const float Step = Walked * PI;
	const FRotationMatrix Axes(OutResult.Rotation);
	const float Calm = FMath::Lerp(1.0f, 0.25f, AimAlpha);
	OutResult.Location += Axes.GetScaledAxis(EAxis::Y) * FMath::Sin(Step) * 1.2f * BobAlpha * Calm;
	OutResult.Location.Z += FMath::Sin(Step * 2.0f) * 1.15f * BobAlpha * Calm + Dip * 0.5f;
	const float Aside = static_cast<float>(FVector::DotProduct(GetVelocity(), Axes.GetScaledAxis(EAxis::Y)));
	LeanView = FMath::FInterpTo(LeanView, FMath::Clamp(Aside * 0.0032f, -1.7f, 1.7f), DT, 7.0f);
	OutResult.Rotation.Roll += LeanView + FMath::Sin(Step) * 0.35f * BobAlpha * Calm;
	OutResult.Rotation.Pitch += Dip * 0.25f + static_cast<float>(RecoilAngle.X) * 0.03f;
	OutResult.Rotation += Rattle;
	if (IsDown())
	{
		OutResult.Rotation.Roll += 14.0f;
	}
	const float Base = 88.0f + 5.0f * SprintAlpha;
	OutResult.FOV = FMath::Lerp(Base, Gun ? Gun->Zoom : Base, FMath::SmoothStep(0.0f, 1.0f, AimAlpha));
}

// ---------------------------------------------------------------- Abilities

void ABKHero::UseEcho()
{
	ReadyAt[1] = RealTime() + Cooldowns[1];
	const FVector Way = GetControlRotation().Vector();
	ServerPhone(GetFirstPersonCameraComponent()->GetComponentLocation() + Way * 45.0f, Way * 1250.0f + FVector(0, 0, 220.0f));
	BKAsset::Play2D(this, TEXT("Swing"), 0.6f, 1.2f);
}

void ABKHero::ServerPhone_Implementation(FVector_NetQuantize At, FVector_NetQuantize Velocity)
{
	const FTransform Spot(Velocity.Rotation(), At);
	if (ABKEcho* Phone = GetWorld()->SpawnActorDeferred<ABKEcho>(ABKEcho::StaticClass(), Spot, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Phone->Throw(Velocity);
		Phone->FinishSpawning(Spot);
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			Director->AddEcho(Phone);
		}
	}
}

void ABKHero::Naswai()
{
	const double Now = RealTime();
	SlowUntil = Now + 24.0;
	LowUntil = 0.0;
	bSlow = true;
	bSlowWorld = false;
	BKAsset::Play2D(this, TEXT("Equip"), 0.5f, 1.35f);
	Tell(TEXT("Насвай под губой: сил больше, дыхание не сбивается"));
}

float ABKHero::GetHigh() const
{
	return bSlow ? FMath::Clamp(static_cast<float>((SlowUntil - RealTime()) / 24.0), 0.0f, 1.0f) : 0.0f;
}

void ABKHero::ThrowOff(const FVector& To, float Speed)
{
	GetCharacterMovement()->StopMovementImmediately();
	Shake(7.0f);
	Tell(TEXT("Поезд! С путей надо уходить"));
	ServerBump(FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 1900.0f), FVector2f(4.0f, 38.0f), Speed));
}

void ABKHero::ServerBump_Implementation(float Force)
{
	TakeDamage(FMath::Clamp(Force, 0.0f, 60.0f), FDamageEvent(), nullptr, nullptr);
}

void ABKHero::EndSlow()
{
	bSlow = false;
	if (!bSlowWorld && IsUp())
	{
		LowUntil = RealTime() + 9.0;
		Stamina = FMath::Min(Stamina, 0.35f);
		Tell(TEXT("Отпустило. Ноги ватные"));
	}
	if (bSlowWorld)
	{
		CustomTimeDilation = 1.0f;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	}
}

void ABKHero::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Forget(this);
	}
	if (bSlow)
	{
		EndSlow();
	}
	Super::EndPlay(EndPlayReason);
}
