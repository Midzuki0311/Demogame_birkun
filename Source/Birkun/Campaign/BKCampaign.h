// Bir kun: campaign gameplay (infected, friends, hero abilities, director, HUD)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "BKGuns.h"
#include "Fonts/SlateFontInfo.h"
#include "ShooterCharacter.h"
#include "BKCampaign.generated.h"

class ABKDirector;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundBase;
class UFont;
class USpotLightComponent;
class ABKCar;
class ABKMetro;
class UStaticMesh;
class ACameraActor;
class UAudioComponent;
struct FMinimalViewInfo;

namespace BK
{
	void Dress(USkeletalMeshComponent* Mesh, const TCHAR* ModelPath, const TCHAR* PaintPath);
	bool WearFace(AActor* Owner, USkeletalMeshComponent* Body, const TCHAR* ModelPath, const TCHAR* Name);
	bool Usable(const AActor* Actor);

	/** The model of a random infected citizen */
	FString Citizen();

	/** Walks straight to the target where there is no navigation mesh, going around walls */
	void Steer(ACharacter* Who, const FVector& Target, float Stop, float Side);
}

UENUM(BlueprintType)
enum class EBKInfectedType : uint8
{
	Common,
	Runner,
	Strong
};

UENUM(BlueprintType, meta=(ScriptName="BKFriendKind"))
enum class EBKFriend : uint8
{
	Skripach,
	Aiti,
	Amirbek,
	Kamronbek
};

/** Progress and settings */
UCLASS()
class BIRKUN_API UBKSave : public USaveGame
{
	GENERATED_BODY()

public:

	/** The next shelter on the route */
	UPROPERTY()
	int32 Place = 1;

	/** Found notes of the doctor, one bit each */
	UPROPERTY()
	int32 Pages = 0;

	UPROPERTY()
	int32 Quality = 2;

	UPROPERTY()
	int32 Volume = 9;

	UPROPERTY()
	int32 Mouse = 10;

	UPROPERTY()
	bool bWindow = false;

	static UBKSave* Read();
	void Write();
};

enum class EBKScreen : uint8 { None, Main, Pause, Settings, Help, Intro, Ending, Note };

struct FBKLine
{
	FString Who;
	FString Text;
};

/** A sheet from the notebook of the doctor */
UCLASS()
class BIRKUN_API ABKNote : public ABKUse
{
	GENERATED_BODY()

public:

	ABKNote();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Note")
	int32 Page = 0;

	UPROPERTY(VisibleAnywhere, Category="Note")
	UStaticMeshComponent* Sheet;

	UPROPERTY(VisibleAnywhere, Category="Note")
	UPointLightComponent* Glow;

	virtual float GetUseRange() const override { return 260.0f; }

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual void OnConstruction(const FTransform& Transform) override;
};

/** An infected citizen: runs at the closest target and hits at close range */
UCLASS()
class BIRKUN_API ABKInfected : public ACharacter
{
	GENERATED_BODY()

public:

	ABKInfected();

	/** Must be called right after spawning */
	void Setup(EBKInfectedType InType, bool bInHunting);

	/** Freezes the infected for a while */
	void Stun(float Seconds);

	/** Throws the infected back and stuns it */
	void Knock(const FVector& Velocity, float Seconds, float Damage, AActor* Causer);

	/** A bullet: the place matters */
	void Wound(float Damage, const FVector& Way, bool bHead, AActor* Causer);

	/** Makes the infected start chasing */
	void Alert() { bHunting = true; }

	bool IsDead() const { return bDead; }
	EBKInfectedType GetInfectedType() const { return Type; }

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	virtual void BeginPlay() override;

	void Think();
	void Strike();
	void Die(const FVector& Impulse);

	UPROPERTY(VisibleAnywhere, Category="Infected")
	EBKInfectedType Type = EBKInfectedType::Common;

	UPROPERTY()
	TWeakObjectPtr<AActor> Target;

	float HP = 60.0f;
	float HitDamage = 14.0f;
	float AttackRange = 135.0f;
	float SightRange = 2800.0f;
	bool bHunting = false;
	bool bDead = false;
	double StunUntil = 0.0;
	double NextThink = 0.0;
	double NextAttack = 0.0;
	double StrikeAt = -1.0;
	double NextGrowl = 0.0;
	double PoolAt = 0.0;
	bool bPool = false;
	bool bOffRoad = false;
	bool bHeadless = false;
	float Way = 1.0f;
	FVector LastPush = FVector::ZeroVector;
};

/** A friend of the hero: follows, shoots and helps in his own way */
UCLASS()
class BIRKUN_API ABKFriend : public ACharacter
{
	GENERATED_BODY()

public:

	ABKFriend();

	void Setup(EBKFriend InWho);
	void ScaleHealth(float Scale) { MaxHP *= Scale; HP = MaxHP; }

	bool IsDown() const { return bDown; }
	float GetHPPercent() const { return FMath::Clamp(HP / MaxHP, 0.0f, 1.0f); }
	float GetRevivePercent() const { return FMath::Clamp(ReviveProgress / 3.0f, 0.0f, 1.0f); }
	FString GetFriendName() const;
	FLinearColor GetFriendColor() const;
	void Heal(float Amount);

	/** Sits in a car and gets out of it */
	void Ride(AActor* Car, USceneComponent* Seat, const FVector& At);
	void GetOff(const FVector& Where, float Yaw);
	bool IsRiding() const { return bRiding; }

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	virtual void BeginPlay() override;

	void Think();
	void Shoot();
	void UseSkill();
	void SetDown(bool bNewDown);

	UPROPERTY(VisibleAnywhere, Category="Friend")
	UStaticMeshComponent* Gun;

	UPROPERTY(VisibleAnywhere, Category="Friend")
	UPointLightComponent* Flash;

	UPROPERTY()
	USoundBase* ShotSound;

	UPROPERTY()
	TWeakObjectPtr<ABKInfected> Enemy;

	EBKFriend Who = EBKFriend::Skripach;
	float MaxHP = 300.0f;
	float HP = 300.0f;
	float ShotDamage = 9.0f;
	float ShotInterval = 0.32f;
	float ShotRange = 2600.0f;
	float Accuracy = 0.6f;
	float ReviveProgress = 0.0f;
	bool bDown = false;
	bool bFaceOn = false;
	bool bRiding = false;
	bool bOffRoad = false;
	int32 GunId = 2;
	int32 Mag = 30;
	double ReloadUntil = 0.0;
	double LastShot = -10.0;
	double NextStep = 0.0;
	double NextThink = 0.0;
	double NextShot = 0.0;
	double NextSkill = 0.0;
	double FlashOff = 0.0;
};

/** A ringing phone: the infected go to the noise */
UCLASS()
class BIRKUN_API ABKEcho : public AActor
{
	GENERATED_BODY()

public:

	ABKEcho();

	void Throw(const FVector& Velocity);

	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY(VisibleAnywhere, Category="Phone")
	UStaticMeshComponent* Body;

	UPROPERTY(VisibleAnywhere, Category="Phone")
	UPointLightComponent* Glow;

	FVector Speed = FVector::ZeroVector;
	bool bLies = false;
	double NextRing = 0.0;
};

/** Mirfayz: movement, guns, abilities, cars and metro */
UCLASS(abstract)
class BIRKUN_API ABKHero : public AShooterCharacter
{
	GENERATED_BODY()

public:

	ABKHero();

	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void DoMove(float Right, float Forward) override;
	virtual void DoAim(float Yaw, float Pitch) override;

	/** Flies through walls over the whole map, nobody can hurt him */
	void SetFly(bool bOn);
	bool IsFlying() const { return bFly; }
	float GetFlySpeed() const { return FlySpeed; }
	bool IsBusy() const;
	virtual void DoJumpStart() override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	float GetHPPercent() const { return MaxHP > 0.0f ? FMath::Clamp(CurrentHP / MaxHP, 0.0f, 1.0f) : 0.0f; }
	void Heal(float Amount);

	/** 0..1, where 1 is ready */
	float GetAbilityReady(int32 Index) const;

	void UseSlide();
	void UseEcho();
	void UseSlow();

	/** Takes a thing from the ground. True when it is gone */
	bool TakeItem(ABKPickup* From);
	void Shake(float Force);
	void Tell(const FString& InText);

	void Board(ABKCar* InCar);
	void Alight(const FVector& Where, float Yaw);
	ABKCar* GetCar() const { return Car.Get(); }

	void OpenMetro(ABKMetro* From);
	bool IsInMetro() const { return Metro.IsValid(); }

	/** For the screen */
	const FBKGun* GetGun() const;
	FString GetHeldName() const;
	int32 GetHeld() const { return Held; }
	int32 GetGunIn(int32 Slot) const { return Guns[Slot].Id; }
	int32 GetMag() const;
	int32 GetReserve() const;
	int32 GetGrenades() const { return Grenades; }
	int32 GetMedkits() const { return Medkits; }

	UPROPERTY()
	TArray<ABKMetro*> Stations;

	TWeakObjectPtr<ABKUse> Near;
	int32 Choice = 0;
	float Stamina = 1.0f;
	float AimAlpha = 0.0f;
	float Bloom = 0.0f;
	float HitMark = 0.0f;
	bool bHitHead = false;
	bool bHitKill = false;
	float Hurt = 0.0f;
	FVector HurtFrom = FVector::ZeroVector;
	float Dark = 0.0f;
	bool bScoped = false;
	FString Note;
	double NoteUntil = 0.0;

protected:

	enum class EDo : uint8 { Nothing, Equip, Reload, Shove, Throw, Heal };

	struct FSlot
	{
		int32 Id = -1;
		int32 Mag = 0;
		int32 Reserve = 0;
	};

	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	void Keys(const APlayerController* PC, float DeltaSeconds);
	void MetroKeys(const APlayerController* PC);
	void Ride(ABKMetro* To);
	void Pace(float DeltaSeconds);
	void Hands(float DeltaSeconds);
	void Slide(double Now);
	void Hold(int32 Slot);
	void ShowHeld();
	void Cycle(int32 Way);
	void Drop();
	void Reload();
	void Shove();
	void ShoveHit();
	void Trigger(bool bPressed);
	void Fire(const FBKGun& Gun);
	void FireRay(const FVector& Eye, const FVector& Muzzle, const FVector& Way, const FBKGun& Gun, bool bTracer);
	void Begin(EDo What, float Seconds);
	ABKPickup* PutDown(EBKItem Item, int32 Mag, int32 Reserve, bool bFar);

	void EndSlow();
	double RealTime() const;

	UPROPERTY(EditAnywhere, Category="Abilities")
	float Cooldowns[3] = { 6.0f, 18.0f, 28.0f };

	UPROPERTY(VisibleAnywhere, Category="Guns")
	UStaticMeshComponent* HandModel;

	UPROPERTY(VisibleAnywhere, Category="Guns")
	UStaticMeshComponent* BodyModel;

	UPROPERTY(VisibleAnywhere, Category="Guns")
	UStaticMeshComponent* Spark;

	UPROPERTY(VisibleAnywhere, Category="Guns")
	UPointLightComponent* SparkLight;

	UPROPERTY(VisibleAnywhere, Category="Guns")
	USpotLightComponent* Torch;

	TWeakObjectPtr<ABKCar> Car;
	TWeakObjectPtr<ABKMetro> Metro;

	FSlot Guns[2];
	int32 Grenades = 0;
	int32 Medkits = 0;
	int32 Held = 0;
	int32 LastHeld = 1;

	EDo Doing = EDo::Nothing;
	float DoTime = 0.0f;
	float DoLength = 0.0f;
	bool bDoHalf = false;
	double NextShot = 0.0;
	double NextLook = 0.0;
	float SparkLeft = 0.0f;

	bool bWantSprint = false;
	bool bWantCrouch = false;
	bool bWantAim = false;
	bool bSprinting = false;
	float WishForward = 0.0f;
	float SprintAlpha = 0.0f;
	float EyeHeight = 160.0f;
	float Walked = 0.0f;
	float BobAlpha = 0.0f;
	float FallSpeed = 0.0f;
	float Dip = 0.0f;
	float DipSpeed = 0.0f;
	float LeanView = 0.0f;
	float Trauma = 0.0f;
	FRotator LastLook = FRotator::ZeroRotator;
	FVector2D Sway = FVector2D::ZeroVector;
	FVector Recoil = FVector::ZeroVector;
	FVector RecoilSpeed = FVector::ZeroVector;
	FVector RecoilAngle = FVector::ZeroVector;
	FVector RecoilTurn = FVector::ZeroVector;

	double ReadyAt[3] = { 0.0, 0.0, 0.0 };

	bool bFly = false;
	float FlySpeed = 1800.0f;
	FVector FlyFrom = FVector::ZeroVector;
	int32 FlyPlace = -1;
	void Fly(const APlayerController* PC, float DeltaSeconds);
	bool bDressed = false;
	double SlideUntil = 0.0;
	double SlowUntil = 0.0;
	bool bSlow = false;
	bool bSliding = false;
	float SavedFriction = 8.0f;
	float SavedBraking = 2048.0f;

	UPROPERTY()
	TArray<ABKInfected*> SlideHits;
};

/** Runs the campaign: checkpoints, wandering infected, hordes, special infected and the final stand */
UCLASS()
class BIRKUN_API ABKDirector : public AActor
{
	GENERATED_BODY()

public:

	ABKDirector();

	static ABKDirector* Get(const UObject* WorldContext);

	/** Safe rooms in the order of the route. The first one is the start */
	UPROPERTY(EditAnywhere, Category="Campaign")
	TArray<FVector> Checkpoints;

	UPROPERTY(EditAnywhere, Category="Campaign")
	int32 MaxAlive = 20;

	UPROPERTY(EditAnywhere, Category="Campaign")
	int32 HordeSize = 14;

	UPROPERTY(EditAnywhere, Category="Campaign")
	float FinaleSeconds = 120.0f;

	virtual void Tick(float DeltaSeconds) override;

	/** Everyone the infected may attack */
	const TArray<TWeakObjectPtr<AActor>>& GetTargets() const { return Targets; }
	const TArray<ABKInfected*>& GetInfected() const { return Infected; }
	const TArray<ABKFriend*>& GetFriends() const { return Friends; }
	ABKHero* GetHero() const { return Hero.Get(); }

	void AddEcho(AActor* Echo) { Echoes.Add(Echo); }
	void OnInfectedDied(ABKInfected* Who);
	void AlertAround(const FVector& Location, float Radius);

	/** Removes the infected that stayed too far away */
	void ClearFar(float Distance);

	FString Message;
	double MessageUntil = 0.0;
	FString Objective;
	FVector ObjectiveLocation = FVector::ZeroVector;
	bool bFinale = false;
	bool bVictory = false;
	int32 Kills = 0;

	/** Where the camera of the main menu stands */
	UPROPERTY(EditAnywhere, Category="Campaign")
	FTransform MenuView;

	/** Interesting places for the free look */
	UPROPERTY(EditAnywhere, Category="Campaign")
	TArray<FVector> Places;

	UPROPERTY(EditAnywhere, Category="Campaign")
	TArray<FString> PlaceNames;

	UPROPERTY()
	UBKSave* Save = nullptr;

	UPROPERTY()
	ACameraActor* Eye = nullptr;

	EBKScreen Screen = EBKScreen::Main;
	EBKScreen Back = EBKScreen::Main;
	int32 Pick = 0;
	int32 Slide = 0;
	int32 NotePage = 0;
	double ScreenAt = 0.0;
	TArray<FBKLine> Lines;
	double LineAt = 0.0;

	void Open(EBKScreen New);
	void Act(int32 Item);
	void ApplySettings();
	void ReadNote(int32 Page);
	int32 CountPages() const;

protected:

	virtual void BeginPlay() override;

	void Say(const FString& Text, float Seconds = 5.0f);
	void SpawnFriends();
	bool FindSpawnPoint(float MinDistance, float MaxDistance, FVector& Out) const;
	ABKInfected* SpawnInfected(EBKInfectedType Type, bool bHunting, float MinDistance, float MaxDistance);
	void UpdateProgress();
	void Boot();
	void Begin(bool bSkip);
	void Resume();
	void ShowCursor(bool bShow) const;
	void Talk(const TCHAR* Who, const TCHAR* Text);
	void TalkAt(int32 Place);

	UPROPERTY()
	UAudioComponent* Music = nullptr;

	bool bTour = false;
	bool bMoveHero = false;
	bool bGreeted = false;

	UPROPERTY()
	TWeakObjectPtr<ABKHero> Hero;

	UPROPERTY()
	TArray<ABKInfected*> Infected;

	UPROPERTY()
	TArray<ABKFriend*> Friends;

	TArray<TWeakObjectPtr<AActor>> Targets;
	TArray<TWeakObjectPtr<AActor>> Echoes;
	TArray<TWeakObjectPtr<ABKInfected>> Bodies;

	int32 NextCheckpoint = 1;
	TWeakObjectPtr<ABKHero> LastHero;
	bool bRearmedMap = false;
	void OnHeroReturned();
	int32 HordeLeft = 0;
	int32 Wave = 0;
	double NextHorde = 0.0;
	double NextSpecial = 0.0;
	double NextAmbient = 0.0;
	double FinaleEnd = 0.0;
	double EndingAt = 0.0;
	double NextReport = 0.0;
	uint64 ReportFrame = 0;
};

/** Objective, health of the team and ability cooldowns */
UCLASS()
class BIRKUN_API ABKHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

protected:

	void Text(const FString& InText, float X, float Y, int32 Size, const FLinearColor& Color, bool bCenter = false, bool bBold = true);
	UPROPERTY()
	UFont* Font = nullptr;

	FSlateFontInfo FontOf(int32 Size, bool bBold) const;

	void Bar(float X, float Y, float W, float H, float Percent, const FLinearColor& Color);
	float Block(const FString& InText, float X, float Y, float Width, int32 Size, const FLinearColor& Color, bool bCenter);
	float WidthOf(const FString& InText, int32 Size);
	int32 Menu(ABKDirector* Director, const TArray<FString>& Items, float X, float Y, float Step, int32 Size, int32 Skip);
	bool DrawScreen(ABKDirector* Director);
	void DrawTalk(ABKDirector* Director);
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bInk = false;
	void DrawGuns(const ABKHero* Hero, float W, float H, float S);
	void DrawMetro(const ABKHero* Hero, float W, float H, float S);
};
