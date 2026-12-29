// Bir kun: cars that can be driven and the metro

#include "BKRide.h"

#include "BKCampaign.h"
#include "BKNet.h"
#include "Net/UnrealNetwork.h"
#include "Camera/CameraTypes.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

const FBKBody& FBKBody::Get(int32 Index)
{
	static const FBKBody All[Num] = {
		{ TEXT("06"), TEXT("Купе"), 4.370f, 1.800f, 1.380f, 2.390f, 1.520f, 0.335f, 0.900f, 185.000f, 4.200f, 1.100f, 0.020f },
		{ TEXT("07"), TEXT("Компактный седан"), 4.410f, 1.850f, 1.430f, 2.725f, 1.500f, 0.315f, 0.950f, 180.000f, 3.800f, 1.140f, 0.050f },
		{ TEXT("03"), TEXT("Седан"), 5.400f, 1.950f, 1.520f, 2.975f, 1.620f, 0.355f, 1.150f, 190.000f, 3.900f, 1.200f, 0.120f },
		{ TEXT("02"), TEXT("Внедорожник"), 4.790f, 1.920f, 1.760f, 2.815f, 1.600f, 0.355f, 1.450f, 180.000f, 3.800f, 1.450f, 0.100f },
		{ TEXT("05"), TEXT("Кроссовер"), 4.520f, 1.850f, 1.700f, 2.810f, 1.440f, 0.355f, 1.150f, 175.000f, 3.600f, 1.380f, 0.150f },
		{ TEXT("12"), TEXT("Такси"), 5.400f, 1.950f, 1.600f, 2.975f, 1.620f, 0.355f, 1.150f, 190.000f, 3.900f, 1.200f, 0.120f },
		{ TEXT("01"), TEXT("Минивэн"), 4.790f, 1.980f, 1.860f, 3.000f, 1.600f, 0.355f, 1.350f, 165.000f, 3.300f, 1.500f, 0.350f },
		{ TEXT("05"), TEXT("Кроссовер"), 4.520f, 1.850f, 1.700f, 2.810f, 1.440f, 0.355f, 1.150f, 175.000f, 3.600f, 1.380f, 0.150f },
		{ TEXT("13"), TEXT("Патрульная машина"), 5.520f, 1.950f, 1.600f, 2.975f, 1.620f, 0.355f, 1.200f, 215.000f, 4.800f, 1.200f, 0.120f },
		{ TEXT("02"), TEXT("Внедорожник"), 4.790f, 1.920f, 1.760f, 2.815f, 1.600f, 0.355f, 1.450f, 180.000f, 3.800f, 1.450f, 0.100f },
		{ TEXT("04"), TEXT("Пикап"), 5.550f, 2.050f, 1.840f, 3.430f, 1.600f, 0.395f, 1.700f, 175.000f, 3.900f, 1.500f, 0.450f },
	};
	return All[FMath::Clamp(Index, 0, Num - 1)];
}

ABKCar::ABKCar()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	NetDormancy = DORM_Initial;		// sleeps until somebody opens the door
	SetNetUpdateFrequency(20.0f);
	SetNetCullDistanceSquared(FMath::Square(60000.0f));

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetCollisionProfileName(FName("BlockAllDynamic"));
	Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Box->SetBoxExtent(FVector(220.0f, 85.0f, 50.0f));

	Sprung = CreateDefaultSubobject<USceneComponent>(TEXT("Sprung"));
	Sprung->SetupAttachment(Box);

	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	Shape->SetupAttachment(Sprung);
	Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
	Shape->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Sprung);
	Glass->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Glass->SetCollisionResponseToAllChannels(ECR_Ignore);
	Glass->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Glass->SetCastShadow(false);

	for (int32 i = 0; i < 4; ++i)
	{
		Wheels[i] = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), i));
		Wheels[i]->SetupAttachment(Box);
		Wheels[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		Beams[i] = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Beam%d"), i));
		Beams[i]->SetupAttachment(Sprung);
		Beams[i]->SetIntensityUnits(ELightUnits::Candelas);
		Beams[i]->SetIntensity(420.0f);
		Beams[i]->SetAttenuationRadius(4200.0f);
		Beams[i]->SetOuterConeAngle(34.0f);
		Beams[i]->SetInnerConeAngle(12.0f);
		Beams[i]->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
		Beams[i]->SetCastShadows(i == 0);
		Beams[i]->SetVisibility(false);
	}
	Engine = CreateDefaultSubobject<UAudioComponent>(TEXT("Engine"));
	Engine->SetupAttachment(Box);
	Engine->bAutoActivate = false;
}

void ABKCar::Build()
{
	const FBKBody& B = FBKBody::Get(Body);
	const FString Id(B.Id);
	const TCHAR* Kind = Id == TEXT("01") || Id == TEXT("09") ? TEXT("Van") : Id == TEXT("04") ? TEXT("Truck") : TEXT("Car");
	const FString Path = FString::Printf(TEXT("/Game/CitySampleVehicles/vehicle%s_%s/Mesh/SM_"), *Id, Kind);
	const FString Name = FString::Printf(TEXT("veh%s_vehicle%s"), Kind, *Id);
	// the box floats above the ground, so kerbs do not stop the car
	const float Low = 34.0f;
	const float Half = (B.Height * 100.0f - Low) * 0.5f;
	Box->SetBoxExtent(FVector(B.Length * 50.0f - 4.0f, B.Width * 50.0f - 2.0f, Half));
	Sprung->SetRelativeLocation(FVector(0.0f, 0.0f, -Half - Low));
	if (UStaticMesh* Mesh = BKAsset::Mesh(Path + Name + TEXT("_No_Wheel")))
	{
		Shape->SetStaticMesh(Mesh);
		static const TCHAR* const Paints[6] = { TEXT("white"), TEXT("silver"), TEXT("black"), TEXT("grey"), TEXT("blue"), TEXT("red") };
		UMaterialInterface* Colour = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Birkun/Cars10/Mat/MI_P_%s_%s"), *Id, Paints[FMath::Clamp(Paint, 0, 5)]), nullptr, LOAD_NoWarn | LOAD_Quiet);
		const int32 Slot = Shape->GetMaterialIndex(FName("veh_carPaint"));
		if (Colour && Slot != INDEX_NONE && Id != TEXT("12") && Id != TEXT("13"))
		{
			Shape->SetMaterial(Slot, Colour);
		}
	}
	Glass->SetStaticMesh(BKAsset::Mesh(Path + TEXT("All_Trans_") + Name));
	static const TCHAR* const Corners[4] = { TEXT("Wheel_Front_L_"), TEXT("Wheel_Front_R_"), TEXT("Wheel_Rear_L_"), TEXT("Wheel_Rear_R_") };
	for (int32 i = 0; i < 4; ++i)
	{
		// every wheel is modelled in its place on the car
		UStaticMesh* Wheel = BKAsset::Mesh(Path + Corners[i] + Name);
		Wheels[i]->SetStaticMesh(Wheel);
		Wheels[i]->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -Half - Low), FRotator::ZeroRotator);
	}
	for (int32 i = 0; i < 2; ++i)
	{
		Beams[i]->SetRelativeLocationAndRotation(FVector(B.Length * 50.0f + 4.0f, B.Width * (i ? 34.0f : -34.0f), 62.0f), FRotator(-3.0f, 0.0f, 0.0f));
	}
}

void ABKCar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();
}

void ABKCar::BeginPlay()
{
	Super::BeginPlay();
	Build();
	Yaw = GetActorRotation().Yaw;
	Feel(1.0f);		// stands on its own wheels from the start
	if (USoundBase* Loop = BKAsset::Sound(TEXT("Engine")))
	{
		Engine->SetSound(Loop);
	}
}

float ABKCar::GetKmh() const
{
	return static_cast<float>(FVector::DotProduct(Velocity, FRotator(0.0f, Yaw, 0.0f).Vector())) * 0.036f;
}

void ABKCar::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKCar, Crew);
	DOREPLIFETIME(ABKCar, Drive);
}

ABKHero* ABKCar::GetDriver() const
{
	return Crew.Num() ? Cast<ABKHero>(Crew[0]) : nullptr;
}

/** This machine moves the car: the one of the driver, or the host when nobody drives */
bool ABKCar::IsMine() const
{
	const ABKHero* Driver = GetDriver();
	return Driver ? Driver->IsLocallyControlled() : HasAuthority();
}

FTransform ABKCar::SeatPlace(int32 Index) const
{
	const FBKBody& B = FBKBody::Get(Body);
	static const FVector2D Places[5] = { FVector2D(0, -1), FVector2D(0, 1), FVector2D(-1, -1), FVector2D(-1, 1), FVector2D(-1, 0) };
	const FVector2D& Where = Places[FMath::Clamp(Index, 0, 4)];
	const FVector At(B.Seat * 100.0f + Where.X * 82.0f, Where.Y * B.Width * 21.0f, B.Eye * 100.0f - 106.0f);
	return FTransform(FQuat::Identity, At) * Sprung->GetComponentTransform();
}

FString ABKCar::GetPrompt(const ABKHero* Hero) const
{
	return FString(GetDriver() ? TEXT("[E] Сесть рядом: ") : TEXT("[E] Сесть за руль: ")) + FBKBody::Get(Body).Title;
}

bool ABKCar::CanUse(const ABKHero* Hero) const
{
	if (!GetDriver())
	{
		return true;
	}
	for (int32 i = 1; i < 5; ++i)
	{
		if (!Crew.IsValidIndex(i) || !Cast<ABKHero>(Crew[i]))
		{
			return true;
		}
	}
	return false;
}

/** On the host */
void ABKCar::Use(ABKHero* Hero)
{
	if (!Hero || Crew.Contains(Hero))
	{
		return;
	}
	Crew.SetNum(5);
	if (Crew[0])
	{
		// a passenger. A friend who goes by himself gives his seat
		int32 Place = Crew.IndexOfByPredicate([](const AActor* It) { return !IsValid(It); });
		if (Place == INDEX_NONE)
		{
			Place = Crew.IndexOfByPredicate([](const AActor* It) { return It && It->IsA<ABKFriend>(); });
			if (Place == INDEX_NONE)
			{
				return;
			}
			Cast<ABKFriend>(Crew[Place])->GetOff(GetActorLocation() - FRotator(0.0f, Yaw, 0.0f).Vector() * (FBKBody::Get(Body).Length * 50.0f + 90.0f), Yaw);
		}
		Crew[Place] = Hero;
		OnRep_Crew();
		return;
	}
	SetNetDormancy(DORM_Awake);
	Crew[0] = Hero;
	SetOwner(Hero);
	Yaw = GetActorRotation().Yaw;
	SetActorTickEnabled(true);
	Report();

	// everyone who is near takes a seat
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		int32 Place = 1;
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It) && !It->IsDown() && !It->IsRiding() && Place < 5 && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 4500.0f)
			{
				It->Ride(this, Sprung, Sprung->GetComponentTransform().InverseTransformPosition(SeatPlace(Place).GetLocation()));
				Crew[Place++] = It;
			}
		}
	}
	OnRep_Crew();
	ForceNetUpdate();
}

/** Everybody sees who has got in and who has got out */
void ABKCar::OnRep_Crew()
{
	const bool bWasDriven = Known.Num() && Known[0];
	for (AActor* It : Known)
	{
		if (ABKHero* Hero = Cast<ABKHero>(It))
		{
			if (!Crew.Contains(It) && Hero->GetCar() == this)
			{
				Hero->Alight();
			}
		}
	}
	for (int32 i = 0; i < Crew.Num(); ++i)
	{
		ABKHero* Hero = Cast<ABKHero>(Crew[i]);
		if (Hero && Hero->GetCar() != this)
		{
			Hero->Board(this, i);
			if (Hero->IsLocallyControlled())
			{
				Chase = GetActorLocation() - FRotator(0.0f, Yaw, 0.0f).Vector() * 600.0f + FVector(0, 0, 220);
			}
		}
	}
	Known = Crew;
	const bool bDriven = GetDriver() != nullptr;
	if (bDriven != bWasDriven)
	{
		SetActorTickEnabled(true);
		BKAsset::Play(this, TEXT("Door"), GetActorLocation(), 0.9f);
		if (bDriven)
		{
			BKAsset::Play(this, TEXT("Start"), GetActorLocation(), 0.8f);
			if (Engine->Sound)
			{
				Engine->Play();
			}
		}
		else
		{
			Engine->FadeOut(0.4f, 0.0f);
		}
	}
	for (USpotLightComponent* Beam : Beams)
	{
		Beam->SetVisibility(bDriven && bLights);
	}
}

/** On the host */
void ABKCar::Leave(ABKHero* Who)
{
	const int32 Place = Crew.IndexOfByKey(Who);
	if (Place == INDEX_NONE)
	{
		return;
	}
	const FBKBody& B = FBKBody::Get(Body);
	const FRotator Flat(0.0f, Yaw, 0.0f);
	auto Free = [&](float Along, float Side) -> FVector
	{
		return GetActorLocation() + Flat.RotateVector(FVector(Along, Side * (B.Width * 50.0f + 60.0f), 60.0f));
	};
	// the first side where a person fits
	const float Side = Place == 1 || Place == 3 ? 1.0f : -1.0f;
	const float Along = Place > 1 ? -90.0f : 0.0f;
	FVector Out = Free(Along, Side);
	for (const FVector2D Try : { FVector2D(Along, Side), FVector2D(Along, -Side), FVector2D(-120, Side), FVector2D(-120, -Side), FVector2D(120, Side), FVector2D(120, -Side) })
	{
		const FVector At = Free(Try.X, Try.Y);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BKLeave), false, this);
		Params.AddIgnoredActor(Who);
		if (!GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.0f, 90.0f), Params))
		{
			Out = At;
			break;
		}
	}
	Crew[Place] = nullptr;
	if (Place == 0)
	{
		// without the driver all friends get out, the players decide by themselves
		for (int32 i = 1; i < Crew.Num(); ++i)
		{
			if (ABKFriend* It = Cast<ABKFriend>(Crew[i]))
			{
				It->GetOff(Free(-90.0f * ((i - 1) / 2), i % 2 ? 1.0f : -1.0f), Yaw);
				Crew[i] = nullptr;
			}
		}
		SetOwner(nullptr);
		SetActorTickEnabled(true);
	}
	OnRep_Crew();
	Who->Place(Out + FVector(0, 0, 45), Yaw);
	ForceNetUpdate();
}

void ABKCar::Report()
{
	Drive.At = GetActorLocation();
	Drive.Velocity = Velocity;
	Drive.Yaw = Yaw;
	Drive.Turn = Turn;
	Drive.Health = static_cast<uint8>(FMath::Clamp(Health, 0.0f, 1.0f) * 255.0f);
	Drive.bLights = bLights;
}

void ABKCar::ServerDrive_Implementation(const FBKDrive& New)
{
	if (!GetDriver() || IsMine())
	{
		return;
	}
	Drive = New;
	OnRep_Drive();
}

void ABKCar::OnRep_Drive()
{
	if (IsMine())
	{
		return;
	}
	HeardAt = GetWorld()->GetTimeSeconds();
	Health = Drive.Health / 255.0f;
	if (bLights != Drive.bLights)
	{
		bLights = Drive.bLights;
		for (USpotLightComponent* Beam : Beams)
		{
			Beam->SetVisibility(bLights && GetDriver());
		}
	}
	SetActorTickEnabled(true);
}

/** The car of somebody else: goes smoothly to where it has been seen last */
void ABKCar::Follow(float DT)
{
	const float Late = FMath::Min(0.25f, static_cast<float>(GetWorld()->GetTimeSeconds() - HeardAt));
	const FVector Goal = FVector(Drive.At) + FVector(Drive.Velocity) * Late;
	const FVector Now = GetActorLocation();
	const bool bFar = FVector::Dist2D(Goal, Now) > 1200.0f;
	const FVector Next = bFar ? Goal : FMath::VInterpTo(Now, Goal, DT, 9.0f);
	Yaw = bFar ? Drive.Yaw : Yaw + FMath::FindDeltaAngleDegrees(Yaw, Drive.Yaw) * FMath::Clamp(DT * 9.0f, 0.0f, 1.0f);
	Velocity = Drive.Velocity;
	Turn = FMath::FInterpTo(Turn, Drive.Turn, DT, 10.0f);
	SetActorLocationAndRotation(FVector(Next.X, Next.Y, bFar ? Goal.Z : Now.Z), FRotator(0.0f, Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
	const float Along = static_cast<float>(FVector::DotProduct(Velocity, FRotator(0.0f, Yaw, 0.0f).Vector()));
	Spin += FMath::RadiansToDegrees(Along * DT / (FBKBody::Get(Body).Wheel * 100.0f));
	Hum(Along, FMath::Abs(Along) > 60.0f ? 0.6f : 0.0f, DT);
}

void ABKCar::MulticastHorn_Implementation()
{
	BKAsset::Play(this, TEXT("Horn"), GetActorLocation(), 1.0f, FBKBody::Get(Body).Mass > 1.2f ? 0.88f : 1.08f, 9000.0f);
	ABKDirector* Director = ABKDirector::Get(this);
	if (Director && HasAuthority())
	{
		Director->AlertAround(GetActorLocation(), 5000.0f);
	}
}

void ABKCar::ServerHorn_Implementation()
{
	MulticastHorn();
}

/** Five gears of sound */
void ABKCar::Hum(float Along, float Gas, float DT)
{
	if (Engine->IsPlaying())
	{
		const float Part = FMath::Abs(Along) / (FBKBody::Get(Body).Top / 0.036f) * 5.0f;
		const float Gear = FMath::Frac(Part);
		Engine->SetPitchMultiplier(FMath::FInterpTo(Engine->PitchMultiplier, (Body == 10 ? 1.4f : 0.75f) + 0.55f * Gear + 0.12f * FMath::Min(Part, 4.0f) + (Gas != 0.0f ? 0.2f : 0.0f), DT, 6.0f));
		Engine->SetVolumeMultiplier(Body == 10 ? 0.16f : 0.42f + 0.25f * FMath::Abs(Gas));
	}
}

void ABKCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float DT = FMath::Min(DeltaSeconds, 0.05f);
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bMine = IsMine();
	if (bMine)
	{
		Steer(DT);
	}
	else
	{
		Follow(DT);
	}
	Feel(DT);
	RunOver();
	if (bMine && Now >= NextReport)
	{
		NextReport = Now + 0.05;
		Report();
		if (!HasAuthority())
		{
			ServerDrive(Drive);
		}
	}
	if (!GetDriver() && Velocity.Size() < 6.0f && FMath::Abs(Fall) < 1.0f && (HasAuthority() || Now > HeardAt + 1.5))
	{
		SetActorTickEnabled(false);
		if (HasAuthority() && !Crew.ContainsByPredicate([](const AActor* It) { return IsValid(It); }))
		{
			Report();
			ForceNetUpdate();
			SetNetDormancy(DORM_DormantAll);
		}
	}
}

void ABKCar::Steer(float DT)
{
	const FBKBody& B = FBKBody::Get(Body);
	ABKHero* Hero = GetDriver();
	const APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	const double Now = GetWorld()->GetTimeSeconds();
	float Gas = 0.0f, Want = 0.0f;
	bool bHand = !Hero;
	if (PC && Health > 0.0f)
	{
		Gas = (PC->IsInputKeyDown(EKeys::W) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::S) ? 1.0f : 0.0f);
		Want = (PC->IsInputKeyDown(EKeys::D) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(EKeys::A) ? 1.0f : 0.0f);
		bHand = PC->IsInputKeyDown(EKeys::SpaceBar);
		if (PC->WasInputKeyJustPressed(EKeys::T))
		{
			bLights = !bLights;
			for (USpotLightComponent* Beam : Beams)
			{
				Beam->SetVisibility(bLights);
			}
		}
		// the view follows the car when the mouse is left alone
		float MouseX = 0.0f, MouseY = 0.0f;
		PC->GetInputMouseDelta(MouseX, MouseY);
		if (FMath::Abs(MouseX) + FMath::Abs(MouseY) > 0.05f)
		{
			LookedAt = Now;
		}
		else if (Now > LookedAt + 0.9 && Velocity.Size() > 180.0f)
		{
			const FRotator Look = Hero->GetControlRotation();
			const float Back = FVector::DotProduct(Velocity, FRotator(0.0f, Yaw, 0.0f).Vector()) < -150.0f ? 180.0f : 0.0f;
			Hero->GetController()->SetControlRotation(FMath::RInterpTo(Look, FRotator(bInside ? -3.0f : -11.0f, Yaw + Back, 0.0f), DT, 2.6f));
		}
		if (PC->WasInputKeyJustPressed(EKeys::H) && Now > NextHorn)
		{
			NextHorn = Now + 0.6;
			ServerHorn();
		}
	}

	const FVector Ahead = FRotator(0.0f, Yaw, 0.0f).Vector();
	const FVector Right(-Ahead.Y, Ahead.X, 0.0);
	float Along = static_cast<float>(FVector::DotProduct(Velocity, Ahead));
	float Across = static_cast<float>(FVector::DotProduct(Velocity, Right));
	const float Top = B.Top / 0.036f;
	const float Was = Along;

	if (Gas > 0.0f && Along > -40.0f)
	{
		// strong at the start, weaker near the top speed
		Along += B.Pull * 150.0f * Gas * FMath::Max(0.0f, 1.0f - FMath::Square(Along / Top)) * FMath::Lerp(0.45f, 1.0f, Health) * DT;
	}
	else if (Gas < 0.0f && Along < 40.0f)
	{
		Along += FMath::Max(0.0f, 1.0f + Along / 900.0f) * -260.0f * DT;
	}
	else if (Gas != 0.0f)
	{
		Along = FMath::FInterpConstantTo(Along, 0.0f, DT, 820.0f);
	}
	Along = FMath::FInterpConstantTo(Along, 0.0f, DT, 32.0f + FMath::Abs(Along) * 0.045f + (bHand ? 520.0f : 0.0f));

	// the faster the car, the less the wheels turn
	const float Limit = FMath::GetMappedRangeValueClamped(FVector2f(200.0f, 3200.0f), FVector2f(36.0f, 6.5f), FMath::Abs(Along));
	Turn = FMath::FInterpTo(Turn, Want * Limit, DT, FMath::Abs(Want) > 0.0f ? 4.2f : 7.0f);
	const float YawRate = FMath::Clamp(Along / (B.Base * 100.0f) * FMath::Tan(FMath::DegreesToRadians(Turn)), -1.9f, 1.9f) * (bHand && FMath::Abs(Along) > 500.0f ? 1.35f : 1.0f);
	Yaw += FMath::RadiansToDegrees(YawRate) * DT;

	// tyres hold the road until they are asked for too much
	const float Grip = bHand ? 2.2f : FMath::GetMappedRangeValueClamped(FVector2f(500.0f, 1100.0f), FVector2f(11.0f, 5.0f), FMath::Abs(YawRate * Along));
	Across *= FMath::Exp(-Grip * DT);
	if (FMath::Abs(Across) > 260.0f && Now > NextSmoke)
	{
		NextSmoke = Now + 0.07;
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			const FVector Tail = GetActorLocation() - Ahead * B.Base * 50.0f - FVector(0, 0, Box->GetUnscaledBoxExtent().Z + 20.0f);
			Fx->Puff(Tail + Right * B.Track * (FMath::RandBool() ? 50.0f : -50.0f), FLinearColor(0.4f, 0.4f, 0.4f, 0.32f), 24.0f, 120.0f, 0.8f, FVector(0, 0, 30));
		}
	}
	const FVector NewAhead = FRotator(0.0f, Yaw, 0.0f).Vector();
	Velocity = NewAhead * Along + FVector(-NewAhead.Y, NewAhead.X, 0.0) * Across;
	Load.X = FMath::FInterpTo(static_cast<float>(Load.X), (Along - Was) / FMath::Max(0.001f, DT), DT, 6.0f);
	Load.Y = FMath::FInterpTo(static_cast<float>(Load.Y), YawRate * Along, DT, 6.0f);
	Spin += FMath::RadiansToDegrees(Along * DT / (B.Wheel * 100.0f));

	// move and slide along whatever is in the way
	FVector Step = Velocity * DT;
	const FQuat Facing(FRotator(0.0f, Yaw, 0.0f));
	const FCollisionShape Body3 = FCollisionShape::MakeBox(Box->GetScaledBoxExtent());
	FCollisionQueryParams Way(SCENE_QUERY_STAT(BKCarMove), false, this);
	FCollisionResponseParams Meets(ECR_Block);		// people and loose things never stop a car
	Meets.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
	Meets.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Ignore);
	SetActorRotation(Facing);
	for (int32 Pass = 0; Pass < 2 && !Step.IsNearlyZero(0.01); ++Pass)
	{
		FHitResult Hit;
		const FVector From = GetActorLocation();
		if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Step, Facing, ECC_WorldDynamic, Body3, Way, Meets))
		{
			SetActorLocation(From + Step);
			break;
		}
		if (Hit.bStartPenetrating)
		{
			// pressed into something: slide out sideways, never upwards
			const FVector Out = Hit.Normal.GetSafeNormal2D();
			if (Out.IsNearlyZero() || FVector::DotProduct(Out, Step) > 0.0)
			{
				SetActorLocation(From + Step);
			}
			else
			{
				SetActorLocation(From + Out * FMath::Clamp(Hit.PenetrationDepth + 1.0f, 1.0f, 12.0f));
				Velocity *= 0.85f;
			}
			break;
		}
		SetActorLocation(From + Step * FMath::Max(0.0f, Hit.Time - 0.002f));
		const FVector Normal = Hit.Normal.GetSafeNormal2D();
		const float Into = -static_cast<float>(FVector::DotProduct(Velocity, Normal));
		if (Into > 0.0f)
		{
			Velocity += Normal * Into * 1.18f;
			Velocity *= FMath::GetMappedRangeValueClamped(FVector2f(100.0f, 1500.0f), FVector2f(0.97f, 0.55f), Into);
			if (Into > 260.0f && Now > NextCrash)
			{
				NextCrash = Now + 0.35;
				Health = FMath::Max(0.0f, Health - FMath::Square(Into / 2600.0f) - 0.01f);
				BKAsset::Play(this, TEXT("Crash"), Hit.ImpactPoint, FMath::GetMappedRangeValueClamped(FVector2f(260.0f, 1500.0f), FVector2f(0.35f, 1.0f), Into), FMath::FRandRange(0.9f, 1.1f), 7000.0f);
				if (Hero)
				{
					Hero->Shake(FMath::Min(8.0f, Into / 180.0f));
				}
				if (ABKFx* Fx = ABKFx::Get(this))
				{
					Fx->Impact(Hit.ImpactPoint, Hit.Normal, false);
				}
			}
		}
		Step = FVector::VectorPlaneProject(Step * (1.0f - Hit.Time), Normal);
		Step.Z = 0.0;
	}

	if (Health < 0.35f && Now > NextSmoke)
	{
		NextSmoke = Now + 0.12;
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Puff(GetActorLocation() + NewAhead * B.Length * 42.0f + FVector(0, 0, 20), FLinearColor(0.05f, 0.05f, 0.05f, 0.5f), 18.0f, 70.0f, 1.3f, FVector(0, 0, 130) + Velocity * 0.4f);
		}
	}
	Hum(Along, Gas, DT);
}

void ABKCar::Feel(float DT)
{
	const FBKBody& B = FBKBody::Get(Body);
	const float Half = Box->GetUnscaledBoxExtent().Z;
	const float Low = 34.0f;
	const FRotator Flat(0.0f, Yaw, 0.0f);
	const FVector At = GetActorLocation();
	float Ground[4];
	bool bAny = false;
	float Sum = 0.0f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKWheel), false, this);
	for (const AActor* It : Crew)
	{
		if (IsValid(It))
		{
			Params.AddIgnoredActor(It);
		}
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Foot = At + Flat.RotateVector(FVector(B.Base * (i < 2 ? 50.0f : -50.0f), B.Track * (i % 2 ? 50.0f : -50.0f), 0.0f));
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Foot + FVector(0, 0, 30.0f - Half + 40.0f), Foot - FVector(0, 0, Half + Low + 120.0f), ECC_Visibility, Params) && Hit.Normal.Z > 0.5f;
		Ground[i] = bHit ? static_cast<float>(Hit.ImpactPoint.Z) : static_cast<float>(At.Z) - Half - Low - 60.0f;
		bAny |= bHit;
		Sum += Ground[i];
	}
	const float Goal = Sum * 0.25f + Half + Low;
	float Height = static_cast<float>(At.Z);
	if (bAny && Height <= Goal + 2.0f)
	{
		// the springs push the body up smoothly
		Height = FMath::FInterpTo(Height, Goal, DT, 14.0f);
		Fall = 0.0f;
	}
	else
	{
		Fall += 980.0f * DT;
		Height = FMath::Max(bAny ? Goal : -100000.0f, Height - Fall * DT);
	}
	SetActorLocation(FVector(At.X, At.Y, Height), false);

	const float Pitch = FMath::RadiansToDegrees(FMath::Atan2((Ground[0] + Ground[1] - Ground[2] - Ground[3]) * 0.5f, B.Base * 100.0f));
	const float Roll = FMath::RadiansToDegrees(FMath::Atan2((Ground[0] + Ground[2] - Ground[1] - Ground[3]) * 0.5f, B.Track * 100.0f));
	const float Squat = FMath::Clamp(static_cast<float>(Load.X) * 0.0042f, -4.5f, 2.6f);
	const float Sway = FMath::Clamp(static_cast<float>(Load.Y) * 0.0042f, -5.0f, 5.0f);
	Tilt = FMath::RInterpTo(Tilt, FRotator(FMath::Clamp(Pitch, -25.0f, 25.0f) + Squat, 0.0f, FMath::Clamp(Roll, -25.0f, 25.0f) - Sway), DT, 7.0f);
	Sprung->SetRelativeRotation(Tilt);

	for (int32 i = 0; i < 4; ++i)
	{
		const float Lift = FMath::Clamp(Ground[i] - (Height - Half - Low), -12.0f, 16.0f);
		Hang[i] = FMath::FInterpTo(Hang[i], Lift, DT, 22.0f);
		const FVector Hub = Wheels[i]->GetStaticMesh() ? Wheels[i]->GetStaticMesh()->GetBounds().Origin : FVector::ZeroVector;
		const FQuat Rolled = FQuat(FRotator(0.0f, i < 2 ? Turn : 0.0f, 0.0f)) * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(Spin));
		Wheels[i]->SetRelativeLocationAndRotation(Hub + FVector(0.0f, 0.0f, -Half - Low + Hang[i]) - Rolled.RotateVector(Hub), Rolled);
	}
}

/** The host throws the bodies, the machine of the driver feels the blows */
void ABKCar::RunOver()
{
	const float Speed = static_cast<float>(Velocity.Size2D());
	ABKDirector* Director = ABKDirector::Get(this);
	const bool bMine = IsMine();
	if (Speed < 220.0f || !Director || !(HasAuthority() || bMine))
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FBKBody& B = FBKBody::Get(Body);
	ABKHero* Driver = GetDriver();
	const TArray<ABKInfected*> Copy = Director->GetInfected();
	for (ABKInfected* It : Copy)
	{
		if (!IsValid(It) || It->IsDead())
		{
			continue;
		}
		const FVector Local = FRotator(0.0f, Yaw, 0.0f).UnrotateVector(It->GetActorLocation() - GetActorLocation());
		if (FMath::Abs(Local.X) > B.Length * 50.0f + 45.0f || FMath::Abs(Local.Y) > B.Width * 50.0f + 32.0f || FMath::Abs(Local.Z) > 190.0f)
		{
			continue;
		}
		double& Last = Struck.FindOrAdd(It);
		if (Now < Last + 0.35)
		{
			continue;
		}
		Last = Now;
		if (HasAuthority())
		{
			It->Knock(Velocity * 0.75f + FVector(0, 0, 260.0f), 2.2f, Speed * 0.17f, Driver ? static_cast<AActor*>(Driver) : this);
		}
		BKAsset::Play(this, TEXT("Thud"), It->GetActorLocation(), 0.9f, FMath::FRandRange(0.85f, 1.15f), 5000.0f);
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Impact(It->GetActorLocation(), -Velocity.GetSafeNormal(), true);
		}
		if (bMine)
		{
			Velocity *= It->GetInfectedType() == EBKInfectedType::Strong ? 0.86f : 0.94f;
			Health = FMath::Max(0.0f, Health - 0.006f);
			if (Driver)
			{
				Driver->Shake(2.0f);
			}
		}
	}
	if (Struck.Num() > 60)
	{
		Struck.Reset();
	}
}

void ABKCar::GetView(FMinimalViewInfo& Out, const FRotator& Look, float DT, int32 Place)
{
	const FBKBody& B = FBKBody::Get(Body);
	if (bInside)
	{
		static const FVector2D Places[5] = { FVector2D(0, -1), FVector2D(0, 1), FVector2D(-1, -1), FVector2D(-1, 1), FVector2D(-1, 0) };
		const FVector2D& Where = Places[FMath::Clamp(Place, 0, 4)];
		Out.Location = Sprung->GetComponentTransform().TransformPosition(FVector(B.Seat * 100.0f - 4.0f + Where.X * 82.0f, Where.Y * B.Width * 21.0f, B.Eye * 100.0f));
		Out.Rotation = Look;
		Out.Rotation.Roll = Sprung->GetComponentRotation().Roll * 0.6f;
		return;
	}
	const FVector Middle = GetActorLocation() + FVector(0, 0, 70.0f + B.Height * 25.0f);
	const float Far = B.Length * 100.0f * 0.92f + 210.0f + FMath::Min(160.0f, static_cast<float>(Velocity.Size()) * 0.055f);
	FVector Goal = Middle - Look.Vector() * Far + FVector(0, 0, 45);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKChase), false, this);
	for (const AActor* It : Crew)
	{
		if (IsValid(It))
		{
			Params.AddIgnoredActor(It);
		}
	}
	if (GetWorld()->SweepSingleByChannel(Hit, Middle, Goal, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(16.0f), Params))
	{
		Goal = Hit.Location;
	}
	Chase = FMath::VInterpTo(Chase, Goal, DT, 13.0f);
	Out.Location = Chase;
	Out.Rotation = (Middle + FVector(0, 0, 25) - Chase).Rotation();
	Out.FOV = 82.0f + FMath::Min(14.0f, static_cast<float>(Velocity.Size()) * 0.004f);
}

// ---------------------------------------------------------------- Metro

/** Nobody has to press anything: whoever walks into the door is behind it */
void ABKDoorway::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const ABKDirector* Director = ABKDirector::Get(this);
	if (!HasAuthority() || !Director || Now < OpenAt)
	{
		return;
	}
	const FVector Door = GetUsePoint();
	const FVector In = GetActorForwardVector() * (bDown ? -1.0f : 1.0f);
	for (ABKHero* It : Director->GetHeroes())
	{
		if (!IsValid(It) || !It->IsUp() || It->IsFlying() || It->GetCar())
		{
			continue;
		}
		const FVector Away = It->GetActorLocation() - Door;
		if (Away.Size2D() < (bDown ? 190.0f : 130.0f) && FMath::Abs(Away.Z) < 220.0f && FVector::DotProduct(It->GetVelocity().GetSafeNormal2D(), In) > 0.35f && It->GetVelocity().Size2D() > 90.0f)
		{
			OpenAt = Now + 1.2;
			Use(It);
			return;
		}
	}
}

ABKDoorway::ABKDoorway()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	RootComponent = Shape;
	Shape->SetCollisionProfileName(FName("BlockAll"));
}

FString ABKDoorway::GetPrompt(const ABKHero* Hero) const
{
	return bDown ? FString::Printf(TEXT("[E] Спуститься в метро: %s"), *BKStory::Place(Station)) : FString(TEXT("[E] Подняться на улицу"));
}

void ABKDoorway::Use(ABKHero* Hero)
{
	if (Hero)
	{
		Hero->WalkTo(To, ToYaw);
	}
}

ABKMetro::ABKMetro()
{
	PrimaryActorTick.bCanEverTick = false;
	Gate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gate"));
	RootComponent = Gate;
	Gate->SetCollisionProfileName(FName("BlockAll"));
}

FVector ABKMetro::GetUsePoint() const
{
	return GetActorTransform().TransformPosition(FVector(260.0f, 0.0f, 100.0f));
}

FString ABKMetro::GetPrompt(const ABKHero* Hero) const
{
	return FString::Printf(TEXT("[E] Поехать на метро. Станция «%s»"), *BKStory::Place(Station));
}

bool ABKMetro::UseHere(ABKHero* Hero)
{
	if (Hero)
	{
		Hero->OpenMetro(this);
	}
	return true;
}

struct FBKPlan
{
	const TCHAR* Name;
	float X, Y;
	int32 Line;
};

static const FBKPlan BKPlan[] = {
	{ TEXT("Buyuk ipak yoʻli"), 8.00f, 2.00f, 0 },
	{ TEXT("Pushkin"), 6.70f, 1.35f, 0 },
	{ TEXT("Hamid Olimjon"), 5.40f, 0.70f, 0 },
	{ TEXT("Amir Temur xiyoboni"), 4.00f, 0.00f, 0 },
	{ TEXT("Mustaqillik maydoni"), 2.00f, 0.00f, 0 },
	{ TEXT("Paxtakor"), 0.00f, 0.00f, 0 },
	{ TEXT("Xalqlar doʻstligi"), -2.00f, 0.00f, 0 },
	{ TEXT("Milliy bogʻ"), -3.00f, -1.00f, 0 },
	{ TEXT("Novza"), -4.00f, -2.00f, 0 },
	{ TEXT("Mirzo Ulugʻbek"), -5.00f, -3.00f, 0 },
	{ TEXT("Chilonzor"), -6.00f, -4.00f, 0 },
	{ TEXT("Olmazor"), -7.00f, -5.00f, 0 },
	{ TEXT("Beruniy"), -4.00f, 4.70f, 1 },
	{ TEXT("Tinchlik"), -3.00f, 3.70f, 1 },
	{ TEXT("Chorsu"), -2.00f, 2.70f, 1 },
	{ TEXT("Gʻafur Gʻulom"), -1.00f, 1.70f, 1 },
	{ TEXT("Alisher Navoiy"), 0.00f, 0.70f, 1 },
	{ TEXT("Oʻzbekiston"), 0.00f, -1.20f, 1 },
	{ TEXT("Kosmonavtlar"), 1.00f, -2.20f, 1 },
	{ TEXT("Oybek"), 2.30f, -3.20f, 1 },
	{ TEXT("Toshkent"), 3.70f, -3.90f, 1 },
	{ TEXT("Mashinasozlar"), 5.10f, -4.60f, 1 },
	{ TEXT("Doʻstlik"), 6.50f, -5.30f, 1 },
	{ TEXT("Turkiston"), 4.00f, 6.10f, 2 },
	{ TEXT("Yunusobod"), 4.00f, 5.20f, 2 },
	{ TEXT("Shahriston"), 4.00f, 4.30f, 2 },
	{ TEXT("Bodomzor"), 4.00f, 3.40f, 2 },
	{ TEXT("Minor"), 4.00f, 2.50f, 2 },
	{ TEXT("Abdulla Qodiriy"), 4.00f, 1.60f, 2 },
	{ TEXT("Yunus Rajabiy"), 4.00f, 0.70f, 2 },
	{ TEXT("Mingoʻrik"), 2.30f, -2.50f, 2 },
};

bool ABKMetro::OnPlan(const FString& Station, FVector2f& At, int32& OutLine)
{
	for (const FBKPlan& It : BKPlan)
	{
		if (Station == It.Name)
		{
			At = FVector2f(It.X, It.Y);
			OutLine = It.Line;
			return true;
		}
	}
	return false;
}

TArray<FVector2f> ABKMetro::PlanOf(int32 InLine)
{
	TArray<FVector2f> Out;
	for (const FBKPlan& It : BKPlan)
	{
		if (It.Line == InLine)
		{
			Out.Emplace(It.X, It.Y);
			if (FCString::Strcmp(It.Name, TEXT("Yunus Rajabiy")) == 0)
			{
				Out.Emplace(4.0f, -0.35f);
				Out.Emplace(3.2f, -1.6f);
			}
		}
	}
	return Out;
}

TArray<ABKMetro*> ABKMetro::All(const UObject* World)
{
	TArray<ABKMetro*> Out;
	if (const UWorld* In = World ? World->GetWorld() : nullptr)
	{
		for (TActorIterator<ABKMetro> It(In); It; ++It)
		{
			Out.Add(*It);
		}
	}
	Out.Sort([](const ABKMetro& A, const ABKMetro& B) { return BKStory::Place(A.Station) < BKStory::Place(B.Station); });
	return Out;
}
