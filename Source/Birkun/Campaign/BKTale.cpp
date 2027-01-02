// Bir kun: the way from the mall to the train. Six chapters, ten tasks in each, the army, the helicopter and the navigator

#include "BKTale.h"

#include "AIController.h"
#include "BKAnim.h"
#include "BKBreak.h"
#include "BKEvening.h"
#include "BKField.h"
#include "BKLife.h"
#include "BKNet.h"
#include "BKPeople.h"
#include "BKRail.h"
#include "BKRide.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Navigation/PathFollowingComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	TWeakObjectPtr<ABKTale> GTale;

	EBKTask KindOf(const FString& Word)
	{
		static const TCHAR* const Names[] = { TEXT("mall"), TEXT("go"), TEXT("phone"), TEXT("arm"), TEXT("call"), TEXT("answer"), TEXT("talk"), TEXT("take"), TEXT("use"), TEXT("kill"), TEXT("hold"), TEXT("ride"), TEXT("drive"), TEXT("lead"), TEXT("convoy"), TEXT("plant"), TEXT("boss"), TEXT("board") };
		for (int32 i = 0; i < UE_ARRAY_COUNT(Names); ++i)
		{
			if (Word == Names[i])
			{
				return static_cast<EBKTask>(i);
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("BirKun: no such task %s"), *Word);
		return EBKTask::Go;
	}
}

// ---------------------------------------------------------------- the file of tasks

const TArray<FBKTask>& FBKTask::All()
{
	static TArray<FBKTask> Tasks;
	static bool bRead = false;
	if (bRead)
	{
		return Tasks;
	}
	bRead = true;
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Text/missions.txt")));
	for (const FString& Line : Lines)
	{
		if (Line.Len() < 3 || Line[0] == TEXT('#'))
		{
			continue;
		}
		TArray<FString> Part;
		Line.ParseIntoArray(Part, TEXT("|"), false);
		TArray<FString> W;
		Part[0].ParseIntoArrayWS(W);
		auto F = [&W](int32 i) { return W.IsValidIndex(i) ? FCString::Atof(*W[i]) : 0.0f; };
		auto T = [&Part](int32 i) { return Part.IsValidIndex(i) ? Part[i].TrimStartAndEnd() : FString(); };
		if (W[0] == TEXT("M"))
		{
			// M chapter number kind x y z near need seconds wave crowd | title | goal | who
			FBKTask& New = Tasks.AddDefaulted_GetRef();
			New.Chapter = static_cast<int32>(F(1));
			New.Number = static_cast<int32>(F(2));
			New.Kind = KindOf(W[3]);
			New.At = FVector(F(4), F(5), F(6));
			New.Near = F(7) > 0.0f ? F(7) : 700.0f;
			New.Need = FMath::Max(1, static_cast<int32>(F(8)));
			New.Seconds = F(9);
			New.Wave = F(10);
			New.Crowd = F(11) > 0.0f ? static_cast<int32>(F(11)) : 6;
			New.Title = T(1);
			New.Goal = T(2);
			New.Who = T(3);
			New.Home = Tasks.Num() > 1 ? Tasks[Tasks.Num() - 2].At : New.At;
			continue;
		}
		if (Tasks.IsEmpty())
		{
			continue;
		}
		FBKTask& Now = Tasks.Last();
		const TCHAR Sort = W[0][0];
		if (Sort == TEXT('H')) { Now.Home = FVector(F(1), F(2), F(3)); Now.HomeYaw = F(4); }
		else if (Sort == TEXT('U'))
		{
			// U x y z yaw seconds model | text
			FSpot& New = Now.Spots.AddDefaulted_GetRef();
			New.At = FVector(F(1), F(2), F(3));
			New.Yaw = F(4);
			New.Seconds = F(5);
			New.Model = W.IsValidIndex(6) ? W[6] : FString();
			New.Text = T(1);
		}
		else if (Sort == TEXT('D'))
		{
			// D model x y z yaw
			FSpot& New = Now.Decor.AddDefaulted_GetRef();
			New.Model = W.IsValidIndex(1) ? W[1] : FString();
			New.At = FVector(F(2), F(3), F(4));
			New.Yaw = F(5);
		}
		else if (Sort == TEXT('Z'))
		{
			// Z count x y z wide hunting type
			FPack& New = Now.Packs.AddDefaulted_GetRef();
			New.Count = static_cast<int32>(F(1));
			New.At = FVector(F(2), F(3), F(4));
			New.Wide = F(5);
			New.bHunting = F(6) > 0.0f;
			New.Type = static_cast<uint8>(F(7));
		}
		else if (Sort == TEXT('S'))
		{
			// S kind x y z yaw mode
			FMan& New = Now.Men.AddDefaulted_GetRef();
			New.Kind = static_cast<uint8>(F(1));
			New.At = FVector(F(2), F(3), F(4));
			New.Yaw = F(5);
			New.Mode = static_cast<uint8>(F(6));
		}
		else if (Sort == TEXT('P'))
		{
			// P x y z yaw mood seed | name
			FPerson& New = Now.People.AddDefaulted_GetRef();
			New.At = FVector(F(1), F(2), F(3));
			New.Yaw = F(4);
			New.Mood = static_cast<uint8>(F(5));
			New.Seed = static_cast<int32>(F(6));
			New.Name = T(1);
		}
		else if (Sort == TEXT('C'))
		{
			FWheels& New = Now.Cars.AddDefaulted_GetRef();
			New.Body = static_cast<int32>(F(1));
			New.At = FVector(F(2), F(3), F(4));
			New.Yaw = F(5);
		}
		else if (Sort == TEXT('R')) { Now.Road.Add(FVector(F(1), F(2), F(3))); }
		else if (Sort == TEXT('F'))
		{
			for (const FString& It : W)
			{
				Now.bCalm |= It == TEXT("calm");
				Now.bFlight |= It == TEXT("heli");
				Now.bGuns |= It == TEXT("guns");
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("BirKun: %d tasks"), Tasks.Num());
	return Tasks;
}

FString FBKTask::Chapter_(int32 Number)
{
	return BKStory::Word(FString::Printf(TEXT("Часть %d"), Number), FString::Printf(TEXT("Глава %d"), Number));
}

// ---------------------------------------------------------------- a thing of a task

ABKSpot::ABKSpot()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	RootComponent = Shape;
	Shape->SetMobility(EComponentMobility::Movable);
	Shape->SetCollisionProfileName(FName("BlockAll"));
	Shape->SetCanEverAffectNavigation(false);
}

void ABKSpot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKSpot, Text);
	DOREPLIFETIME(ABKSpot, Model);
	DOREPLIFETIME(ABKSpot, Seconds);
	DOREPLIFETIME(ABKSpot, Progress);
	DOREPLIFETIME(ABKSpot, bTake);
	DOREPLIFETIME(ABKSpot, bDone);
}

void ABKSpot::Setup(const FString& InText, const FString& InModel, float InSeconds, bool bInTake)
{
	Text = InText;
	Model = InModel;
	Seconds = InSeconds;
	bTake = bInTake;
	OnRep_Model();
}

void ABKSpot::OnRep_Model()
{
	if (Model.Len() > 1)
	{
		Shape->SetStaticMesh(BKAsset::Mesh(Model[0] == TEXT('/') ? Model : TEXT("/Game/Birkun/Army/SM_AR_") + Model));
	}
	if (bTake || !Shape->GetStaticMesh())
	{
		Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ABKSpot::OnRep_Done()
{
	if (bDone && bTake)
	{
		Shape->SetVisibility(false);
		Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

FVector ABKSpot::GetUsePoint() const
{
	return GetActorLocation() + FVector(0, 0, Shape->GetStaticMesh() ? FMath::Min(110.0, Shape->Bounds.BoxExtent.Z * 1.2) : 110.0);
}

FString ABKSpot::GetPrompt(const ABKHero* Hero) const
{
	return Progress > 0.0f ? FString::Printf(TEXT("%s  %d%%"), *Text, FMath::RoundToInt(Progress * 100.0f)) : TEXT("[E] ") + Text;
}

bool ABKSpot::CanUse(const ABKHero* Hero) const
{
	return !bDone;
}

void ABKSpot::Use(ABKHero* Hero)
{
	if (bDone || !HasAuthority())
	{
		return;
	}
	if (Seconds <= 0.0f)
	{
		bDone = true;
		OnRep_Done();
		ForceNetUpdate();
		if (ABKTale* Tale = ABKTale::Get(this))
		{
			Tale->OnSpot(this, Hero);
		}
		return;
	}
	Worker = Hero;
}

void ABKSpot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (Progress > 0.0f && !bDone && Now > NextTick_)
	{
		NextTick_ = Now + 0.55;
		BKAsset::Play(this, TEXT("Work"), GetUsePoint(), 0.5f, FMath::FRandRange(0.9f, 1.1f), 1500.0f);
	}
	if (!HasAuthority() || bDone)
	{
		return;
	}
	const bool bWorks = Worker.IsValid() && Worker->IsUp() && FVector::Dist(Worker->GetActorLocation(), GetUsePoint()) < 330.0;
	if (!bWorks)
	{
		Worker.Reset();
		Progress = FMath::Max(0.0f, Progress - DeltaSeconds * 0.05f);
		return;
	}
	Progress += DeltaSeconds / Seconds;
	if (Progress >= 1.0f)
	{
		ABKHero* Who = Worker.Get();
		Progress = 1.0f;
		bDone = true;
		OnRep_Done();
		ForceNetUpdate();
		if (ABKTale* Tale = ABKTale::Get(this))
		{
			Tale->OnSpot(this, Who);
		}
	}
}

// ---------------------------------------------------------------- the army

ABKSoldier::ABKSoldier()
{
	bAlwaysRelevant = false;
	SetNetCullDistanceSquared(FMath::Square(16000.0f));
	SetNetUpdateFrequency(15.0f);
	Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
	Shield->SetupAttachment(GetCapsuleComponent());
	Shield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shield->SetVisibility(false);
	GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;
}

void ABKSoldier::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKSoldier, Kind);
	DOREPLIFETIME(ABKSoldier, Seed);
}

void ABKSoldier::Enlist_(uint8 InKind, uint8 InMode, const FVector& InPost, float InYaw, int32 InSeed)
{
	Kind = InKind;
	Mode = InMode;
	Post = InPost;
	PostYaw = InYaw;
	Seed = InSeed;
	MaxHP = Kind == 1 ? 1500.0f : 800.0f;
	HP = MaxHP;
	ShotDamage = Kind == 4 ? 46.0f : Kind == 1 || Kind == 2 || Kind == 3 ? 17.0f : 21.0f;
	ShotInterval = Kind == 4 ? 1.1f : Kind == 0 ? 0.24f : 0.55f;
	ShotRange = Kind == 4 ? 7500.0f : Kind == 0 ? 4200.0f : 2600.0f;
	Accuracy = Kind == 4 ? 0.9f : 0.58f;
	Suit();
	Mag = FBKGun::Get(GunId).Mag;
}

void ABKSoldier::BeginPlay()
{
	ACharacter::BeginPlay();
	if (ABKTale* Tale = ABKTale::Get(this))
	{
		Tale->Enlist(this);
	}
	if (!HasAuthority() && Kind != 255)
	{
		Suit();
		OnRep_Down();
	}
}

void ABKSoldier::EndPlay(const EEndPlayReason::Type Why)
{
	if (ABKTale* Tale = ABKTale::Get(this))
	{
		Tale->Forget(this);
	}
	ACharacter::EndPlay(Why);
}

void ABKSoldier::OnRep_Kind()
{
	if (Kind != 255)
	{
		Suit();
	}
}

FString ABKSoldier::GetRank() const
{
	static const TCHAR* const Names[5] = { TEXT("Солдат"), TEXT("Щитоносец"), TEXT("Капитан Каримов"), TEXT("Военврач"), TEXT("Снайпер") };
	return Names[FMath::Min<int32>(Kind, 4)];
}

/** Camouflage on ordinary clothes, a helmet, a vest and everything else that hangs on a man */
void ABKSoldier::Suit()
{
	if (bSuited || Kind == 255)
	{
		return;
	}
	bSuited = true;
	FRandomStream Dice(Seed * 977 + 5);
	GetMesh()->SetRelativeScale3D(FVector(Dice.FRandRange(0.97f, 1.03f)));
	FBKLook Look;
	Look.Build = 0;
	static const int32 Faces[5] = { 2, 3, 4, 3, 4 };
	Look.Face = Kind == 2 ? 4 : Faces[Dice.RandRange(0, 4)];
	Look.Top = Kind == 2 ? TEXT("buttonDown") : TEXT("crewneck");
	Look.Legs = TEXT("jeans_belt");
	Look.Shoes = TEXT("oxfords");
	Look.Shirt = FLinearColor(0.09f, 0.10f, 0.06f);
	Look.Trousers = FLinearColor(0.08f, 0.09f, 0.055f);
	Look.Skin = FVector2f(Dice.FRandRange(0.36f, 0.6f), Dice.FRandRange(0.4f, 0.55f));
	Look.Hair = 0;
	Look.Beard = Kind == 2 ? 1 : Dice.FRand() < 0.5f ? 1 : 0;
	Look.Grey = Kind == 2 ? 0.35f : 0.0f;
	if (BKPeople::Dress(GetMesh(), Look))
	{
		BKPeople::Give(Gun, GetMesh());
		BKPeople::Uniform(GetMesh(), Kind, Seed);
	}
	GunId = static_cast<int32>(Kind == 0 ? EBKItem::Assault : Kind == 4 ? EBKItem::Rifle : EBKItem::Pistol);
	const FBKGun& Spec = FBKGun::Get(GunId);
	Gun->SetStaticMesh(BKAsset::Mesh(Spec.Path()));
	FBKGun::Seat(Gun, &Spec);
	Flash->SetRelativeLocation(Spec.Muzzle - Spec.Base() + FVector(0, 12, 0));
	if (UBKAnim* Body = Cast<UBKAnim>(GetMesh()->GetAnimInstance()))
	{
		Body->Rig = EBKRig::Person;
		FBKGun::Fit(Body, &Spec);
	}
	Shield->SetVisibility(Kind == 1);
	if (Kind == 1)
	{
		Shield->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Shield")));
		Shield->SetRelativeLocationAndRotation(FVector(50.0f, -11.0f, -14.0f), FRotator(0.0f, 0.0f, 0.0f));
	}
	OnRep_Blade();
}

/** Where his place is now */
bool ABKSoldier::Lead(FVector& Out, float& Stop, float& Aside) const
{
	Aside = Seed % 2 ? 1.0f : -1.0f;
	Stop = 70.0f;
	if (Mode == 2 && Wagon.IsValid())
	{
		Out = Wagon->GetActorTransform().TransformPosition(Place_);
		Stop = 130.0f;
		return true;
	}
	if (Mode == 1)
	{
		if (const ABKHero* Hero = BK::Closest(this, GetActorLocation()))
		{
			// shields go in front of the player, the others behind him
			const FRotator Yaw(0.0f, Hero->GetBaseAimRotation().Yaw, 0.0f);
			Out = Hero->GetActorLocation() + Yaw.RotateVector(Place_);
			Stop = Kind == 1 ? 120.0f : 240.0f;
			return true;
		}
		return false;
	}
	Out = Post;
	return true;
}

void ABKSoldier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Kind == 1)
	{
		// the shield goes with the body: lower when he sits down, on the ground when he lies
		const float Low = bDown ? 1.0f : 0.0f;
		const float Was = static_cast<float>(Shield->GetRelativeRotation().Pitch);
		const float Want = FMath::FInterpTo(Was, -84.0f * Low, DeltaSeconds, 5.0f);
		Shield->SetRelativeLocationAndRotation(FVector(50.0f + 12.0f * Low, -11.0f, -14.0f - 70.0f * Low), FRotator(Want, 0.0f, 0.0f));
	}
	if (!HasAuthority())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bDown)
	{
		DownAt = Now;
	}
	else if (Now > DownAt + 14.0)
	{
		SetDown(false);		// the vest has saved him
	}
}

float ABKSoldier::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (Kind == 1 && DamageCauser && FVector::DotProduct((DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), GetActorForwardVector()) > 0.3)
	{
		// into the shield
		BKAsset::Play(this, TEXT("Clang"), GetActorLocation(), 0.6f, FMath::FRandRange(0.6f, 0.75f), 2600.0f);
		Damage *= 0.12f;
	}
	return Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
}

void ABKSoldier::Think()
{
	ABKDirector* Director = ABKDirector::Get(this);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Director || !AI || Kind == 255)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Eye = GetActorLocation() + FVector(0, 0, 62);
	ABKInfected* Best = nullptr;
	float Nearest = ShotRange;
	for (ABKInfected* It : Director->GetInfected())
	{
		if (!IsValid(It) || It->IsDead() || It->IsLying())
		{
			continue;
		}
		const float Far = static_cast<float>(FVector::Dist(It->GetActorLocation(), GetActorLocation())) * (It == Enemy ? 0.85f : 1.0f);
		if (Far >= Nearest)
		{
			continue;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSoldierSight), false, this);
		Params.AddIgnoredActor(It);
		if (!GetWorld()->LineTraceTestByChannel(Eye, It->GetActorLocation() + FVector(0, 0, 45), ECC_Visibility, Params))
		{
			Best = It;
			Nearest = Far;
		}
	}
	Enemy = Best;
	if (Best)
	{
		AI->SetFocus(Best);
		if (Kind == 1 && Nearest < 190.0f && Now > NextBash)
		{
			// with the whole shield
			NextBash = Now + FMath::FRandRange(0.8f, 1.3f);
			const FVector Way = (Best->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			Best->Knock(Way * 760.0f + FVector(0, 0, 150), 1.2f, 22.0f, this);
			MulticastSwing(true);
		}
	}
	else
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}

	FVector To;
	float Stop, Aside;
	if (!Lead(To, Stop, Aside))
	{
		return;
	}
	const float Away = static_cast<float>(FVector::Dist2D(To, GetActorLocation()));
	GetCharacterMovement()->MaxWalkSpeed = Mode == 2 ? FMath::GetMappedRangeValueClamped(FVector2f(150.0f, 700.0f), FVector2f(190.0f, 480.0f), Away) : FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 900.0f), FVector2f(300.0f, 640.0f), Away);
	if (Mode == 1 && Away > 4200.0f)
	{
		TeleportTo(To + FVector(0, 0, 30), GetActorRotation());
		return;
	}
	bOffRoad = Away > Stop && (!BK::OnNav(GetWorld(), GetActorLocation()) || !BK::OnNav(GetWorld(), To));
	if (bOffRoad)
	{
		if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			AI->StopMovement();
		}
	}
	else if (Away > Stop + 40.0f)
	{
		if (AI->GetMoveStatus() != EPathFollowingStatus::Moving || Now > ChasedAt + 1.6)
		{
			ChasedAt = Now;
			AI->MoveToLocation(To, Stop * 0.7f, true, true, true, true);
		}
	}
	else if (!Best && Mode == 0)
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, PostYaw, 0.0f), 0.3f, 3.0f));
	}
	// something holds him
	if (Away > Stop + 150.0f && FVector::Dist2D(GetActorLocation(), HeldSpot) < 45.0)
	{
		if (Now > HeldAt + 1.5 && GetCharacterMovement()->IsMovingOnGround())
		{
			HeldAt = Now;
			LaunchCharacter((To - GetActorLocation()).GetSafeNormal2D() * 340.0f + FVector(0, 0, 480.0f), true, true);
		}
	}
	else
	{
		HeldSpot = GetActorLocation();
		HeldAt = Now;
	}
}

// ---------------------------------------------------------------- the armoured car

ABKWagon::ABKWagon()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	Body->SetCollisionProfileName(FName("BlockAllDynamic"));
	Body->SetCanEverAffectNavigation(false);
	for (int32 i = 0; i < 4; ++i)
	{
		Wheels[i] = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), i));
		Wheels[i]->SetupAttachment(Body);
		Wheels[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheels[i]->SetRelativeLocation(FVector(i < 2 ? 178.0f : -162.0f, i % 2 ? 104.0f : -104.0f, 56.0f));
		Wheels[i]->SetRelativeRotation(FRotator(0.0f, i % 2 ? 0.0f : 180.0f, 0.0f));
	}
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Body);
	Lamp->SetRelativeLocation(FVector(285.0f, 0.0f, 120.0f));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(900.0f);
	Lamp->SetAttenuationRadius(3200.0f);
	Lamp->SetOuterConeAngle(38.0f);
	Lamp->SetCastShadows(false);
	Engine = CreateDefaultSubobject<UAudioComponent>(TEXT("Engine"));
	Engine->SetupAttachment(Body);
}

void ABKWagon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKWagon, Along);
	DOREPLIFETIME(ABKWagon, Road);
}

void ABKWagon::Go(const TArray<FVector>& InRoad)
{
	Road.Reset();
	for (const FVector& It : InRoad)
	{
		Road.Add(It);
	}
}

void ABKWagon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Road.Num() < 2)
	{
		return;
	}
	if (!Body->GetStaticMesh())
	{
		Body->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Wagon")));
		for (UStaticMeshComponent* It : Wheels)
		{
			It->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Wheel")));
		}
		if (USoundBase* Loop = BKAsset::Sound(TEXT("Engine")))
		{
			Engine->SetSound(Loop);
			Engine->AttenuationSettings = BKAsset::Attenuation(5000.0f);
			Engine->SetPitchMultiplier(0.55f);
			Engine->Play();
		}
		Length = 0.0f;
		for (int32 i = 1; i < Road.Num(); ++i)
		{
			Length += static_cast<float>(FVector::Dist2D(Road[i - 1], Road[i]));
		}
		Seen = Along;
	}
	const float DT = FMath::Min(DeltaSeconds, 0.1f);
	const double Now = GetWorld()->GetTimeSeconds();
	if (HasAuthority())
	{
		if (Now > NextLook)
		{
			NextLook = Now + 0.3;
			// waits for the players and until the way is clean
			const ABKHero* Near = BK::Closest(this, GetActorLocation());
			int32 Close = 0;
			if (const ABKDirector* Director = ABKDirector::Get(this))
			{
				for (const ABKInfected* It : Director->GetInfected())
				{
					Close += IsValid(It) && !It->IsDead() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation() + GetActorForwardVector() * 300.0f) < 700.0 ? 1 : 0;
				}
			}
			bWait = !Near || FVector::Dist2D(Near->GetActorLocation(), GetActorLocation()) > 2600.0 || Close > 2;
		}
		Pace = FMath::FInterpTo(Pace, bWait || Along >= Length ? 0.0f : 215.0f, DT, 1.3f);
		Along = FMath::Min(Length, Along + Pace * DT);
		Seen = Along;
	}
	else
	{
		const float Was = Seen;
		Seen = FMath::FInterpTo(Seen, Along, DT, 6.0f);
		Pace = (Seen - Was) / FMath::Max(DT, 0.001f);
	}
	auto At = [this](float Way)
	{
		for (int32 i = 1; i < Road.Num(); ++i)
		{
			const float Part = static_cast<float>(FVector::Dist2D(Road[i - 1], Road[i]));
			if (Way <= Part || i == Road.Num() - 1)
			{
				return FMath::Lerp(FVector(Road[i - 1]), FVector(Road[i]), FMath::Clamp(Way / FMath::Max(1.0f, Part), 0.0f, 1.0f));
			}
			Way -= Part;
		}
		return FVector(Road[0]);
	};
	const FVector Front = At(FMath::Min(Length, Seen + 190.0f)), Back = At(FMath::Max(0.0f, Seen - 190.0f));
	auto Under = [this](const FVector& Point)
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKWagonRoad), false, this);
		TArray<FHitResult> Hits;
		GetWorld()->LineTraceMultiByObjectType(Hits, Point + FVector(0, 0, 260), Point - FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		double Best = Point.Z;
		for (const FHitResult& It : Hits)
		{
			if (FMath::Abs(It.ImpactPoint.Z - Point.Z) < 60.0)
			{
				Best = It.ImpactPoint.Z;
			}
		}
		return FVector(Point.X, Point.Y, Best);
	};
	const FVector A = Under(Front), B = Under(Back);
	const FVector Middle = (A + B) * 0.5;
	const FRotator Want = (A - B).Rotation();
	const FVector Soft(Middle.X, Middle.Y, GetActorLocation().IsNearlyZero() ? Middle.Z : FMath::FInterpTo(GetActorLocation().Z, Middle.Z, DT, 7.0f));
	SetActorLocationAndRotation(Soft, FMath::RInterpTo(GetActorRotation(), Want, DT, GetActorRotation().IsNearlyZero() ? 0.0f : 4.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Roll = FMath::Fmod(Roll + Pace * DT / 56.0f * 57.2958f, 360.0f);
	for (int32 i = 0; i < 4; ++i)
	{
		Wheels[i]->SetRelativeRotation(FQuat(FRotator(0.0f, i % 2 ? 0.0f : 180.0f, 0.0f)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(i % 2 ? Roll : -Roll)));
	}
	Engine->SetPitchMultiplier(0.55f + 0.25f * FMath::Clamp(Pace / 215.0f, 0.0f, 1.0f));
}

// ---------------------------------------------------------------- the helicopter

ABKHeli::ABKHeli()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Rotor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rotor"));
	Tail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tail"));
	Body->SetupAttachment(RootComponent);
	Rotor->SetupAttachment(Body);
	Tail->SetupAttachment(Body);
	Rotor->SetRelativeLocation(FVector(0.0f, 0.0f, 262.0f));
	Tail->SetRelativeLocation(FVector(-985.0f, 34.0f, 262.0f));
	for (UStaticMeshComponent* It : { Body, Rotor, Tail })
	{
		It->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		It->SetCanEverAffectNavigation(false);
	}
	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Body);
	Lamp->SetRelativeLocationAndRotation(FVector(260.0f, 0.0f, -110.0f), FRotator(-55.0f, 0.0f, 0.0f));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(90000.0f);
	Lamp->SetAttenuationRadius(14000.0f);
	Lamp->SetOuterConeAngle(11.0f);
	Lamp->SetInnerConeAngle(7.0f);
	Lamp->SetCastShadows(false);
	Noise = CreateDefaultSubobject<UAudioComponent>(TEXT("Noise"));
	Noise->SetupAttachment(Body);
}

void ABKHeli::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKHeli, Mode);
	DOREPLIFETIME(ABKHeli, Over);
	DOREPLIFETIME(ABKHeli, Began);
	DOREPLIFETIME(ABKHeli, Seconds);
}

double ABKHeli::Clock() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void ABKHeli::Go(uint8 InMode, const FVector& InOver, float InSeconds)
{
	Mode = InMode;
	Over = InOver;
	Seconds = InSeconds;
	Began = Clock();
}

void ABKHeli::MulticastBurst_Implementation(FVector_NetQuantize At)
{
	const FVector Nose = Body->GetComponentTransform().TransformPosition(FVector(250, 60, -90));
	if (ABKFx* Fx = ABKFx::Get(this))
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector To = FVector(At) + FVector(FMath::FRandRange(-120.0f, 120.0f), FMath::FRandRange(-120.0f, 120.0f), -40.0f);
			Fx->Tracer(Nose, To);
			Fx->Impact(To, FVector::UpVector, false);
		}
	}
	BKAsset::Play(this, TEXT("FarAssault"), Nose, 1.0f, FMath::FRandRange(0.72f, 0.8f), 26000.0f);
}

void ABKHeli::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Began <= 0.0)
	{
		return;
	}
	if (!Body->GetStaticMesh())
	{
		Body->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Heli")));
		Rotor->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_Rotor")));
		Tail->SetStaticMesh(BKAsset::Mesh(TEXT("/Game/Birkun/Army/SM_AR_TailRotor")));
		if (USoundBase* Loop = BKAsset::Sound(TEXT("Heli")))
		{
			Noise->SetSound(Loop);
			Noise->AttenuationSettings = BKAsset::Attenuation(32000.0f);
			Noise->Play();
		}
	}
	const float DT = FMath::Min(DeltaSeconds, 0.1f);
	const float T = static_cast<float>(Clock() - Began);
	const float Come = 13.0f;
	const float High = Mode == 2 ? 4200.0f : 3400.0f;
	const FVector Base = FVector(Over) + FVector(0, 0, High);
	const FVector Way = FRotator(0.0f, static_cast<float>(FMath::Fmod(FMath::Abs(Over.X + Over.Y) * 0.013, 360.0)), 0.0f).Vector();
	FVector At;
	if (Mode == 0)
	{
		At = Base + Way * ((T - 11.0f) * 3600.0f) + FVector(0, 0, 1500.0f);
	}
	else if (T < Come)
	{
		const float P = 1.0f - T / Come;
		At = Base - Way * (30000.0f * P * P + (Mode == 2 ? 2600.0f : 0.0f)) + FVector(0, 0, 2600.0f * P);
	}
	else if (T < Come + Seconds)
	{
		const float P = T - Come;
		At = Mode == 2 ? Base - Way.RotateAngleAxis(P * 11.0f, FVector::UpVector) * 2600.0f : Base + FVector(FMath::Sin(P * 0.7f) * 60.0f, FMath::Cos(P * 0.55f) * 60.0f, FMath::Sin(P * 0.9f) * 35.0f);
	}
	else
	{
		const float P = (T - Come - Seconds) / Come;
		const FVector From = Mode == 2 ? Base - Way.RotateAngleAxis(Seconds * 11.0f, FVector::UpVector) * 2600.0f : Base;
		At = From + Way * 32000.0f * P * P + FVector(0, 0, 3000.0f * P);
	}
	const FVector Speed = Last.IsZero() ? Way * 1000.0f : (At - Last) / FMath::Max(DT, 0.001f);
	Last = At;
	const FRotator Want = Mode == 2 && T > Come && T < Come + Seconds ? (FVector(Over) - At).GetSafeNormal2D().Rotation() : Speed.Size2D() > 300.0 ? Speed.GetSafeNormal2D().Rotation() : Lean;
	Lean.Yaw = FMath::RInterpTo(FRotator(0, Lean.Yaw, 0), FRotator(0, Want.Yaw, 0), DT, 1.6f).Yaw;
	Lean.Pitch = FMath::FInterpTo(Lean.Pitch, -FMath::Clamp(static_cast<float>(FVector::DotProduct(Speed, FRotator(0, Lean.Yaw, 0).Vector())) * 0.0045f, -12.0f, 14.0f), DT, 1.5f);
	Lean.Roll = FMath::FInterpTo(Lean.Roll, FMath::Clamp(static_cast<float>(FVector::DotProduct(Speed, FRotationMatrix(FRotator(0, Lean.Yaw, 0)).GetScaledAxis(EAxis::Y))) * 0.006f, -14.0f, 14.0f), DT, 1.5f);
	SetActorLocationAndRotation(At, Lean);
	Turn = FMath::Fmod(Turn + DT * 1450.0f, 360.0f);
	Rotor->SetRelativeRotation(FRotator(0.0f, Turn, 0.0f));
	Tail->SetRelativeRotation(FRotator(FMath::Fmod(Turn * 3.1f, 360.0f), 0.0f, 0.0f));
	if (!HasAuthority())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Mode == 2 && T > Come && T < Come + Seconds && Now > NextShot)
	{
		NextShot = Now + 0.16;
		ABKInfected* Prey = nullptr;
		if (const ABKDirector* Director = ABKDirector::Get(this))
		{
			double Best = 1.0e9;
			for (ABKInfected* It : Director->GetInfected())
			{
				if (!IsValid(It) || It->IsDead())
				{
					continue;
				}
				bool bClose = false;		// never near the living
				for (const ABKHero* Hero : Director->GetHeroes())
				{
					bClose |= IsValid(Hero) && FVector::Dist(Hero->GetActorLocation(), It->GetActorLocation()) < 420.0;
				}
				const double Far = FVector::Dist2D(It->GetActorLocation(), FVector(Over));
				if (!bClose && Far < 4200.0 && Far < Best)
				{
					Best = Far;
					Prey = It;
				}
			}
		}
		if (Prey)
		{
			MulticastBurst(Prey->GetActorLocation());
			if (FMath::FRand() < 0.4f)
			{
				Prey->Wound(80.0f, (Prey->GetActorLocation() - At).GetSafeNormal(), FMath::FRand() < 0.2f, this);
			}
		}
		else
		{
			NextShot = Now + 0.7;
		}
	}
	if (T > (Mode == 0 ? 26.0f : Come * 2.0f + Seconds))
	{
		Destroy();
	}
}
