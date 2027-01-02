// Bir kun: campaign gameplay (infected, friends, hero abilities, director, HUD)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "BKGuns.h"
#include "Fonts/SlateFontInfo.h"
#include "BKBreak.h"
#include "BKCampaign.generated.h"

class ABKDirector;
class UInstancedStaticMeshComponent;
class ABKHero;
class ABKInfected;
class ABKCivil;
class USkeletalMeshComponent;
class UTexture2D;
class UStaticMeshComponent;
class UPointLightComponent;
class USoundBase;
class UFont;
class USpotLightComponent;
class ABKCar;
class ABKMetro;
class UStaticMesh;
class ACameraActor;
class UCameraComponent;
class UBKAnim;
class APlayerController;
class UAudioComponent;
struct FMinimalViewInfo;

namespace BK
{
	void Dress(USkeletalMeshComponent* Mesh, const TCHAR* ModelPath, const TCHAR* PaintPath);
	bool WearFace(AActor* Owner, USkeletalMeshComponent* Body, const TCHAR* ModelPath, const TCHAR* Name);
	bool Usable(const AActor* Actor);

	/** The model of a random infected citizen */
	FString Citizen();

	/** The nearest one of the players who can still fight */
	ABKHero* Closest(const UObject* World, const FVector& To, bool bOnlyUp = true);

	/** There is a navigation mesh under this place */
	bool OnNav(const UWorld* World, const FVector& At);

	/** Walks straight to the target where there is no navigation mesh, going around walls */
	void Steer(ACharacter* Who, const FVector& Target, float Stop, float Side);

	/** Far ones slide along the navigation mesh without feeling the walls: many times cheaper */
	void Glide(ACharacter* Who, bool bWant);

	/** Only the direction of the next step, zero when it is close enough */
	FVector Around(const ACharacter* Who, const FVector& Target, float Stop, float Side);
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

/** What everybody has to know about a new infected: the look grows from one number */
USTRUCT()
struct FBKBirth
{
	GENERATED_BODY()

	UPROPERTY()
	EBKInfectedType Type = EBKInfectedType::Common;

	UPROPERTY()
	int32 Seed = 0;

	/** 0 drags the feet, 1 jogs, 2 runs as fast as he can */
	UPROPERTY()
	uint8 Gait = 0;

	/** Lies like a dead body until somebody comes near: 0 stands, 1..3 how he gets up */
	UPROPERTY()
	uint8 Lies = 0;
};

USTRUCT()
struct FBKEnd
{
	GENERATED_BODY()

	UPROPERTY()
	bool bDead = false;

	UPROPERTY()
	bool bHead = false;

	UPROPERTY()
	FVector_NetQuantize Impulse = FVector::ZeroVector;
};

/** One bullet in one body */
USTRUCT()
struct FBKHit
{
	GENERATED_BODY()

	UPROPERTY()
	ABKInfected* Who = nullptr;

	UPROPERTY()
	float Damage = 0.0f;

	UPROPERTY()
	FVector_NetQuantizeNormal Way = FVector::ForwardVector;

	UPROPERTY()
	bool bHead = false;
};

/** A bullet on its way. Lives on the machine of the one who fired */
struct FBKBullet
{
	FVector At = FVector::ZeroVector;
	FVector Speed = FVector::ZeroVector;
	float Power = 0.0f;
	float Gone = 0.0f;
	float Age = 0.0f;
	int32 Left = 1;			// bodies
	int32 Walls = 2;		// thin walls
	int32 Turns = 2;		// ricochets
	uint8 Gun = 0;
	bool bGlowing = false;
	TArray<TWeakObjectPtr<ABKInfected>, TInlineAllocator<4>> Past;
};

UENUM()
enum class EBKLife : uint8 { Up, Down, Dead };

/** What other players see on a hero */
USTRUCT()
struct FBKShow
{
	GENERATED_BODY()

	/** 0..5 guns, 6 grenade, 7 medkit, 255 nothing */
	UPROPERTY()
	uint8 Item = 255;

	UPROPERTY()
	bool bAim = false;

	UPROPERTY()
	bool bTorch = false;

	UPROPERTY()
	bool bFly = false;

	/** Reads a note, looks at the menu */
	UPROPERTY()
	bool bAway = false;

	UPROPERTY()
	uint16 Pace = 430;

	bool operator==(const FBKShow& B) const
	{
		return Item == B.Item && bAim == B.bAim && bTorch == B.bTorch && bFly == B.bFly && bAway == B.bAway && Pace == B.Pace;
	}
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

	/** The task of the story, 0..59. The first ten are in the mall */
	UPROPERTY()
	int32 Step = 0;

	/** The farthest task that was reached */
	UPROPERTY()
	int32 Best = 0;

	/** The first chapter in the mall: 0 the evening has not begun, 99 over */
	UPROPERTY()
	int32 Mall = 0;

	UPROPERTY()
	int32 Quality = 2;

	UPROPERTY()
	int32 Volume = 9;

	UPROPERTY()
	int32 Mouse = 10;

	UPROPERTY()
	bool bWindow = false;

	/** NVIDIA upscaling, used when the plugin and the card are there */
	UPROPERTY()
	bool bDlss = true;

	/** How others see the player in a common game, and where the last game was */
	UPROPERTY()
	FString Nick;

	UPROPERTY()
	FString Address;

	static UBKSave* Read();
	void Write();
};

enum class EBKScreen : uint8 { None, Main, Pause, Settings, Help, Intro, Ending, Note, Net, Wait, Chapters };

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
	virtual bool UseHere(ABKHero* Hero) override;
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
	void Alert();

	/** The one who is hard to kill. Right after spawning, on the host */
	void Giant() { HP *= 9.0f; HitDamage *= 1.5f; HuntSpeed *= 1.08f; }

	/** Heard something: goes to look */
	void Hear(const FVector& At);

	bool IsHunting() const { return bHunting; }
	bool IsLying() const { return Birth.Lies && !bRisen; }
	/** Where he goes when nobody is around */
	bool Going(FVector& Out) const { Out = Goal; return bGoal && !bHunting; }
	/** Lies among the bodies. Right after Setup */
	/** A bitten person stands up with the same face */
	void Turned(int32 Seed);

	/** One of the far crowd came near: the same clothes */
	void Born(int32 Seed, uint8 Gait);

	void LieDown() { Birth.Lies = static_cast<uint8>(FMath::RandRange(1, 3)); bHunting = false; }

	bool IsDead() const { return End.bDead; }
	EBKInfectedType GetInfectedType() const { return Birth.Type; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	void Think();
	void Roam(double Now);
	void Care();
	void Lay();
	FVector Sideways(const AActor* Prey, float Distance) const;
	void Strike();
	void Die(const FVector& Impulse);
	void Fall();

	UFUNCTION()
	void OnRep_Birth();

	UFUNCTION()
	void OnRep_End();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBlow(uint8 Which);

	/** 0: a lying one gets up, 1..3: falls and gets up */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRise(uint8 Which);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFlinch(FVector_NetQuantizeNormal InWay, uint8 Force, bool bHead, bool bWet);

	UPROPERTY(ReplicatedUsing=OnRep_Birth)
	FBKBirth Birth;

	UPROPERTY(ReplicatedUsing=OnRep_End)
	FBKEnd End;

	/** The victim is near: hands go forward */
	UPROPERTY(Replicated)
	bool bReach = false;

	UPROPERTY()
	TWeakObjectPtr<AActor> Target;

	bool bFallen = false;

	float HP = 60.0f;
	float HitDamage = 14.0f;
	float AttackRange = 135.0f;
	float SightRange = 2800.0f;
	bool bHunting = false;
	double StunUntil = 0.0;
	double NextThink = 0.0;
	double NextAttack = 0.0;
	double StrikeAt = -1.0;
	double NextGlass = 0.0;
	double NextGrowl = 0.0;
	double PoolAt = 0.0;
	bool bPool = false;
	bool bCarried = false;		// lies in a moving train
	bool bOffRoad = false;
	bool bLastHead = false;
	bool bSplash = false;
	float Way = 1.0f;
	FVector LastPush = FVector::ZeroVector;

	// movement: the direction is chosen some times a second, the step is made every frame
	FVector Step = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	FVector Face = FVector::ZeroVector;
	bool bGoal = false;
	bool bCurious = false;
	bool bFlank = false;
	UPROPERTY(Replicated)
	bool bRisen = false;
	bool bFine = false;
	bool bCheap = false;
	float HuntSpeed = 420.0f;
	float StrollSpeed = 70.0f;
	float Slot = 0.0f;
	double NextStep = 0.0;
	double NextGoal = 0.0;
	double NextPath = 0.0;
	double NextCare = 0.0;
	double StuckAt = 0.0;
	double SeenAt = 0.0;
	double NextJump = 0.0;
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
	void Raise() { if (bDown) { SetDown(false); } HP = MaxHP; }

	/** Sits in a car and gets out of it */
	void Ride(AActor* Car, USceneComponent* Seat, const FVector& At);
	void Sit(const FTransform& Chair);
	void GetOff(const FVector& Where, float Yaw);
	bool IsRiding() const { return bRiding; }

	/** 254 his own gun, 255 bare hands, otherwise a thing to hit with */
	void Arm(uint8 What);
	bool HasGun() const { return Blade == 254; }
	EBKFriend GetWho() const { return Who; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	virtual void BeginPlay() override;

	virtual void Think();
	void Shoot();
	void SetDown(bool bNewDown);
	virtual void Suit();

	/** Whom or what he keeps to when there is no way for the navigation */
	virtual bool Lead(FVector& Out, float& Stop, float& Aside) const;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	UFUNCTION()
	void OnRep_Who();

	UFUNCTION()
	void OnRep_Down();

	UFUNCTION()
	void OnRep_Riding();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShot(FVector_NetQuantize At, bool bHit, bool bReload);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFlinch(FVector_NetQuantizeNormal InWay, uint8 Force);

	UPROPERTY(VisibleAnywhere, Category="Friend")
	UStaticMeshComponent* Gun;

	UPROPERTY(VisibleAnywhere, Category="Friend")
	UPointLightComponent* Flash;

	UPROPERTY()
	USoundBase* ShotSound;

	UPROPERTY(Replicated)
	ABKInfected* Enemy = nullptr;

	UPROPERTY(ReplicatedUsing=OnRep_Who)
	EBKFriend Who = EBKFriend::Skripach;

	UPROPERTY(Replicated)
	float MaxHP = 300.0f;

	UPROPERTY(Replicated)
	float HP = 300.0f;

	float ShotDamage = 9.0f;
	float ShotInterval = 0.32f;
	float ShotRange = 2600.0f;
	float Accuracy = 0.6f;

	UPROPERTY(Replicated)
	float ReviveProgress = 0.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Down)
	bool bDown = false;

	UPROPERTY(ReplicatedUsing=OnRep_Riding)
	bool bRiding = false;

	UPROPERTY(ReplicatedUsing=OnRep_Blade)
	uint8 Blade = 254;

	UFUNCTION()
	void OnRep_Blade();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSwing(bool bHit);

	void Strike();

	bool bFaceOn = false;
	bool bSuited = false;
	double ApartAt = 0.0;		// since when the player is on another floor
	FVector HeldSpot = FVector::ZeroVector;	// where he could not go further
	double HeldAt = 0.0;
	int32 Held = 0;
	TWeakObjectPtr<AActor> Chased;		// whom he goes to now
	double ChasedAt = 0.0;
	float ChasedNear = 0.0f;
	void Chase(AActor* Whom, float Near);
	bool bOffRoad = false;
	int32 GunId = 2;
	int32 Mag = 30;
	double ReloadUntil = 0.0;
	double LastShot = -10.0;
	double NextStep = 0.0;
	double NextThink = 0.0;
	double NextShot = 0.0;
	double HurtAt = -100.0;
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

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY(Replicated)
	FVector_NetQuantize First = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category="Phone")
	UStaticMeshComponent* Body;

	UPROPERTY(VisibleAnywhere, Category="Phone")
	UPointLightComponent* Glow;

	FVector Speed = FVector::ZeroVector;
	bool bLies = false;
	double NextRing = 0.0;
};

/** One of the friends in the hands of a player: movement, guns, abilities, cars and metro.
	The own player decides where he stands and what he hits, the host decides about health, things and the infected */
UCLASS()
class BIRKUN_API ABKHero : public ACharacter
{
	GENERATED_BODY()

public:

	ABKHero(const FObjectInitializer& Init);

	USkeletalMeshComponent* GetFirstPersonMesh() const { return ArmsMesh; }
	UCameraComponent* GetFirstPersonCameraComponent() const { return Camera; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Flies through walls over the whole map, nobody can hurt him */
	void SetFly(bool bOn);

	/** The train has thrown him off the rails */
	void ThrowOff(const FVector& To, float Speed);
	UFUNCTION(Server, Reliable)
	void ServerBump(float Force);

	/** Under the lip: a short time of strength, then a short weakness */
	void Naswai();
	float GetHigh() const;
	bool IsFlying() const { return bFly || Show.bFly; }
	/** The map of the city: 0 put away, 1 streets around, 2 the whole city */
	int32 Chart = 0;
	float GetFlySpeed() const { return FlySpeed; }

	/** Looks at the menu or reads: hands do nothing, the infected do not notice him */
	bool IsBusy() const;

	float GetHPPercent() const { return FMath::Clamp(CurrentHP / MaxHP, 0.0f, 1.0f); }
	float GetBleed() const { return Bleed; }
	float GetHelp() const { return FMath::Clamp(Help / 3.0f, 0.0f, 1.0f); }
	bool IsDead() const { return Life == EBKLife::Dead; }
	bool IsDown() const { return Life == EBKLife::Down; }
	bool IsUp() const { return Life == EBKLife::Up; }
	void Heal(float Amount);

	/** Host only: stands up in this place */
	void Return(const FVector& At, float Yaw, float Part);
	void Place(const FVector& At, float Yaw);

	/** On the host: through a door, together with the friends who are near */
	void WalkTo(const FVector& To, float Yaw);
	void Push(const FVector& Velocity);
	double DeadAt = 0.0;

	/** Who it is: 0 Mirfayz, 1..4 friends */
	void SetPerson(int32 Who);
	int32 GetPerson() const { return Person; }
	FString GetNick() const;
	FLinearColor GetColor() const;

	/** 0..1, where 1 is ready */
	float GetAbilityReady(int32 Index) const;

	void UseEcho();

	/** Can the thing be taken at all? Says why not */
	bool Wants(const ABKPickup* From);
	void Shake(float Force);
	void Tell(const FString& InText);

	/** Every machine calls these two when the crew of a car changes */
	void Board(ABKCar* InCar, int32 InSeat);
	void Alight();
	ABKCar* GetCar() const { return Car.Get(); }
	int32 GetSeat() const { return Seat; }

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
	const FBKBlade* GetBlade() const { return Blade.Id >= 0 ? &FBKBlade::Get(Blade.Id) : nullptr; }
	int32 GetBladeUses() const { return Blade.Mag; }
	bool HoldsThing() const { return Show.Item != 255 && Show.Item != 102; }
	int32 GetShown() const { return Show.Item; }

	// ---- the phone
	bool IsPhoneOut() const { return bPhone; }
	void TakePhone(bool bOut);
	/** 0 desktop, 1 map, 2 calls, 3 messages, 4 tasks, 5 notes */
	int32 PhonePage = 0;
	int32 PhonePick = 0;
	int32 PhoneScroll = 0;
	float PhoneAlpha = 0.0f;
	/** Who is called, and when it began. Real time */
	FString PhoneName;
	double PhoneAt = 0.0;
	bool bPhoneTalks = false;
	bool bPhoneFar = false;
	int32 PhoneRows = 6;

	UPROPERTY(Transient)
	class UTextureRenderTarget2D* Glass = nullptr;
	bool IsArmed() const { return Blade.Id >= 0 || Guns[0].Id >= 0 || Guns[1].Id >= 0; }

	/** Nothing in the pockets: an ordinary evening */
	void Strip();
	int32 GetMedkits() const { return Medkits; }

	UFUNCTION(Client, Reliable)
	void ClientGot(EBKItem Item, int32 Mag, int32 Reserve);

	UFUNCTION(Client, Reliable)
	void ClientArrive(const FString& Station);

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

	enum class EDo : uint8 { Nothing, Equip, Reload, Shove, Throw, Heal, Swing, Toss, Spray };

	struct FSlot
	{
		int32 Id = -1;
		int32 Mag = 0;
		int32 Reserve = 0;
	};

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	// ---- what the host is asked for
	UFUNCTION(Server, Reliable)
	void ServerShow(const FBKShow& New);
	UFUNCTION(Server, Reliable)
	void ServerHits(const TArray<FBKHit>& Hits);
	UFUNCTION(Server, Reliable)
	void ServerStrikes(const TArray<FBKStrike>& Strikes);
	UFUNCTION(Server, Unreliable)
	void ServerShot(uint8 Gun, FVector_NetQuantize To);
	UFUNCTION(Server, Reliable)
	void ServerAct(uint8 What);
	UFUNCTION(Server, Reliable)
	void ServerShove(FVector_NetQuantizeNormal Look);
	UFUNCTION(Server, Reliable)
	void ServerBomb(FVector_NetQuantize At, FVector_NetQuantize Velocity, bool bContact);
	UFUNCTION(Server, Reliable)
	void ServerPhone(FVector_NetQuantize At, FVector_NetQuantize Velocity);
	UFUNCTION(Server, Reliable)
	void ServerDrop(EBKItem Item, int32 Mag, int32 Reserve, FVector_NetQuantize At, FVector_NetQuantize Velocity);
	UFUNCTION(Server, Reliable)
	void ServerSwing(const TArray<FBKHit>& Hits, uint8 BladeId);
	UFUNCTION(Server, Reliable)
	void ServerFoam(FVector_NetQuantizeNormal Look);
	UFUNCTION(Server, Reliable)
	void ServerToss(uint8 BladeId, int32 Uses, FVector_NetQuantize At, FVector_NetQuantize Velocity);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFoam(FVector_NetQuantizeNormal Look);
	UFUNCTION(Server, Reliable)
	void ServerUse(ABKUse* Thing);
	UFUNCTION(Server, Reliable)
	void ServerLeave();
	UFUNCTION(Server, Reliable)
	void ServerCall(const FString& Name);
	UFUNCTION(Server, Reliable)
	void ServerAnswer();
	UFUNCTION(Server, Reliable)
	void ServerPhoneOut();
	UFUNCTION(Server, Reliable)
	void ServerMetro(ABKMetro* To);
	UFUNCTION(Server, Reliable)
	void ServerHeal();
	UFUNCTION(Server, Unreliable)
	void ServerFly(FVector_NetQuantize At);
	UFUNCTION(Server, Reliable)
	void ServerStand(FVector_NetQuantize At);

	// ---- what the host tells
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShot(uint8 Gun, FVector_NetQuantize To);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastAct(uint8 What);
	UFUNCTION(Client, Reliable)
	void ClientDoor();
	UFUNCTION(Client, Reliable)
	void ClientPlace(FVector_NetQuantize At, float Yaw);
	UFUNCTION(Client, Reliable)
	void ClientPush(FVector_NetQuantize Velocity);
	UFUNCTION(Client, Unreliable)
	void ClientHurt(float Taken, FVector_NetQuantize From);
	UFUNCTION(Client, Unreliable)
	void ClientKill();

	UFUNCTION()
	void OnRep_Person();
	UFUNCTION()
	void OnRep_Life();
	UFUNCTION()
	void OnRep_Show();

	void Suit();
	void SetLife(EBKLife New);
	void ShowBody(bool bSeen);
	void Others(float DeltaSeconds);
	void Wounded(float DeltaSeconds);
	void TurnHead(APlayerController* PC);

	void Keys(APlayerController* PC, float DeltaSeconds);
	void LookFor(const APlayerController* PC);
	void MetroKeys(const APlayerController* PC);
	void PhoneKeys(const APlayerController* PC);
	bool bPhone = false;
	void Ride(ABKMetro* To);
	void Pace(float DeltaSeconds);
	void Hands(float DeltaSeconds);
	void Hold(int32 Slot);
	void ShowHeld();
	void Cycle(int32 Way);
	void Drop();
	void Reload();
	void Shove();
	void Trigger(bool bPressed);
	void Fire(const FBKGun& Gun);
	FVector Sight(const FVector& Eye, const FVector& Way) const;
	bool FlyBullet(FBKBullet& Bullet, float DeltaSeconds, TArray<FBKHit>& Hits, TArray<FBKStrike>& Strikes);
	void FlyBullets(float DeltaSeconds);
	TArray<FBKBullet> Bullets;
	void Begin(EDo What, float Seconds);
	void PutDown(EBKItem Item, int32 Mag, int32 Reserve, bool bFar);
	void Fly(const APlayerController* PC, float DeltaSeconds);

	void EndSlow();
	double RealTime() const;

	UPROPERTY(VisibleAnywhere, Category="Hero")
	USkeletalMeshComponent* ArmsMesh;

	UPROPERTY(VisibleAnywhere, Category="Hero")
	UCameraComponent* Camera;

	UPROPERTY(EditAnywhere, Category="Abilities")
	double LowUntil = 0.0;
	double NextWet = 0.0;
	float Wet = 0.0f;
	bool bIce = false;
	double NextIce = 0.0;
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

	// ---- known to everybody
	UPROPERTY(ReplicatedUsing=OnRep_Person)
	int32 Person = -1;

	UPROPERTY(Replicated)
	float CurrentHP = 500.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Life)
	EBKLife Life = EBKLife::Up;

	UPROPERTY(Replicated)
	float Bleed = 1.0f;

	UPROPERTY(Replicated)
	float Help = 0.0f;

	UPROPERTY(ReplicatedUsing=OnRep_Show)
	FBKShow Show;

	static constexpr float MaxHP = 500.0f;

	// ---- of the own machine
	TWeakObjectPtr<ABKCar> Car;
	int32 Seat = 0;
	friend class ABKHUD;
	friend class ABKTest;
	TWeakObjectPtr<ABKMetro> Metro;

	FSlot Guns[2];
	FSlot Blade;			// what he hits with
	int32 Swings = 0;
	double NextFoam = 0.0;
	double NextPuff = 0.0;
	void Blow();
	void HoldAny();
	void Wear(int32 Much);
	bool Has(int32 Slot) const;
	static constexpr int32 Slots = 5;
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
	double NextFlyWord = 0.0;
	double NextStep = 0.0;
	double ShotAt = -10.0;
	float SparkLeft = 0.0f;
	double TailAt = 0.0;
	FString TailOf;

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
	int32 SuitOf = -1;
	bool bInputReady = false;
	bool bBodySeen = false;
	double SlideUntil = 0.0;
	double SlideHitUntil = 0.0;
	double SlowUntil = 0.0;
	bool bSlow = false;
	bool bSlowWorld = false;
	FBKShow Sent;
	bool bSliding = false;
	float SavedFriction = 6.5f;
	float SavedBraking = 1500.0f;

	UPROPERTY()
	TArray<ABKInfected*> SlideHits;
};

/** Runs the campaign: checkpoints, wandering infected, hordes, special infected and the final stand */
UCLASS()
class BIRKUN_API ABKDirector : public AActor
{
	GENERATED_BODY()
	friend class ABKTale;
	friend class ABKHUD;

public:

	ABKDirector();

	static ABKDirector* Get(const UObject* WorldContext);

	/** Safe rooms in the order of the route. The first one is the start */
	UPROPERTY(EditAnywhere, Category="Campaign")
	TArray<FVector> Checkpoints;

	UPROPERTY(EditAnywhere, Category="Campaign")
	int32 MaxAlive = 46;

	UPROPERTY(EditAnywhere, Category="Campaign")
	int32 HordeSize = 24;

	UPROPERTY(EditAnywhere, Category="Campaign")
	float FinaleSeconds = 120.0f;

	virtual void Tick(float DeltaSeconds) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Everyone the infected may attack */
	const TArray<TWeakObjectPtr<AActor>>& GetTargets() const { return Targets; }
	const TArray<ABKInfected*>& GetInfected() const { return Infected; }

	/** A far one of the crowd becomes a real one. False when there are enough of them */
	bool Rise(const FVector& At, float Yaw, int32 Seed, bool bRun);
	void FarKill() { ++Kills; }
	const TArray<ABKFriend*>& GetFriends() const { return Friends; }

	/** The hero of this computer */
	ABKHero* GetHero() const { return Hero.Get(); }

	/** All players of the common game */
	const TArray<ABKHero*>& GetHeroes() const { return Heroes; }
	int32 GetHumans() const { return Heroes.Num(); }

	/** Only on this computer */
	void Whisper(const FString& Text, float Seconds = 5.0f);

	/** Everybody who appears in the world tells about himself */
	void Enlist(ABKInfected* It) { Infected.AddUnique(It); }
	void Enlist(ABKFriend* It) { Friends.AddUnique(It); }
	void Enlist(ABKHero* It) { Heroes.AddUnique(It); }
	const TArray<class ABKCivil*>& GetCivils() const { return Civils; }
	void Forget(AActor* It);

	/** A player leaves: the friend goes on by himself */
	void Farewell(ABKHero* Who);
	bool IsShared() const;

	void AddEcho(AActor* Echo) { Echoes.Add(Echo); }
	void OnInfectedDied(ABKInfected* Who);
	void AlertAround(const FVector& Location, float Radius);

	/** A noise that nobody is seen at: they go to look */
	void Lure(const FVector& Location, float Radius);

	/** One of them exactly here */
	ABKInfected* Put(EBKInfectedType Type, bool bHunting, const FVector& Floor);
	void Enlist(ABKCivil* It);
	void LayGuns(const FVector& Door);
	int32 GetMaxAlive() const { return MaxAlive; }

	/** Talks by the name of the part in the file of the story */
	void Speak(const FString& Part);
	void Announce(const FString& Text, float Seconds = 5.0f) { Say(Text, Seconds); }

	/** The first chapter is over: the street */
	void StartStreet(const FVector& Door);

	/** A scene with its own camera goes on */
	bool bScene = false;

	/** Removes the infected that stayed too far away */
	void ClearFar(float Distance);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSay(const FString& Text, float Seconds);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastTalk(const FString& Who, const FString& Text);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBlast(FVector_NetQuantize At);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSound(const FString& Name, FVector_NetQuantize At, float Volume, float Pitch, float Range);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastEnding();

	FString Message;
	double MessageUntil = 0.0;

	/** What to do now, without the distance */
	UPROPERTY(Replicated)
	FString Objective;

	UPROPERTY(Replicated)
	FVector ObjectiveLocation = FVector::ZeroVector;

	/** Seconds until the gate is open, -1 when there is no gate yet */
	UPROPERTY(Replicated)
	int32 Countdown = -1;

	UPROPERTY(Replicated)
	bool bFinale = false;

	UPROPERTY(Replicated)
	bool bVictory = false;

	UPROPERTY(Replicated)
	int32 Kills = 0;

	FString GetObjective() const;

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
	/** 0 nothing, 1 the name, 2 the address */
	int32 Typing = 0;
	TArray<FBKLine> Lines;
	double LineAt = 0.0;

	void Open(EBKScreen New);
	void Act(int32 Item);

	/** The common game */
	void Host(bool bFromShelter);
	void Join(const FString& Address);
	void ToMenu();
	void ApplySettings();
	void ReadNote(int32 Page);
	int32 CountPages() const;

protected:

	virtual void BeginPlay() override;

	void Say(const FString& Text, float Seconds = 5.0f);
	void SpawnFriends();
	void Welcome();
	void TeamReturn();
	bool TeamStands() const;
	bool FindSpawnPoint(float MinDistance, float MaxDistance, FVector& Out) const;
	ABKInfected* SpawnInfected(EBKInfectedType Type, bool bHunting, float MinDistance, float MaxDistance);
	void UpdateProgress();
	void Boot();
	void Begin(bool bSkip);
	void Resume();
	void ShowCursor(bool bShow) const;
	void TalkAt(int32 Place);

	UPROPERTY()
	UAudioComponent* Music = nullptr;

	bool bTour = false;
	bool bFriendsCame = false;
	double WipedAt = 0.0;
	bool bGreeted = false;
	bool bEveningAsked = false;

	UPROPERTY()
	TWeakObjectPtr<ABKHero> Hero;

	UPROPERTY()
	TArray<ABKInfected*> Infected;

	UPROPERTY()
	TArray<ABKFriend*> Friends;

	UPROPERTY()
	TArray<ABKHero*> Heroes;

	UPROPERTY()
	TArray<ABKCivil*> Civils;
	double NextCivil = 0.0;
	void Citizens(double Now);

	virtual void EndPlay(const EEndPlayReason::Type Why) override;
	TArray<TWeakObjectPtr<AActor>> Targets;
	TArray<TWeakObjectPtr<AActor>> Echoes;

	/** A store of the city: things and the dead appear in it when the players come near */
	struct FShop
	{
		struct FThing
		{
			EBKItem Item = EBKItem::Medkit;
			FVector At = FVector::ZeroVector;
			float Yaw = 0.0f;
		};
		FVector At = FVector::ZeroVector;
		TArray<FThing> Things;
		TArray<FVector> Dead;
		bool bFull = false;
	};
	TArray<FShop> Shops;
	double NextShop = 0.0;
	void Stock(double Now);
	TArray<TWeakObjectPtr<ABKInfected>> Bodies;

	int32 NextCheckpoint = 1;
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

	bool bOwnFont = false;
	void DrawCompass(const ABKDirector* Director, float W, float S);
	void DrawMap(const ABKDirector* Director, const ABKHero* Me, float W, float H, float S);
	void LoadChart();

	struct FMark
	{
		FVector2D At;
		FString Name;
		bool bMetro = false;
	};
	TArray<FMark> Marks;

	UPROPERTY(Transient)
	UTexture2D* Chart = nullptr;


	FSlateFontInfo FontOf(int32 Size, bool bBold) const;

	void Bar(float X, float Y, float W, float H, float Percent, const FLinearColor& Color);
	float Block(const FString& InText, float X, float Y, float Width, int32 Size, const FLinearColor& Color, bool bCenter);
	float WidthOf(const FString& InText, int32 Size);
	int32 Menu(ABKDirector* Director, const TArray<FString>& Items, float X, float Y, float Step, int32 Size, int32 Skip);
	bool DrawScreen(ABKDirector* Director);
	void DrawNet(ABKDirector* Director, bool bBackKey);
	void Type(FString& Line, int32 Most, bool bAddress);
	void DrawTalk(ABKDirector* Director);
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bInk = false;
	void DrawGuns(const ABKHero* Hero, float W, float H, float S);
	void DrawTale(const ABKDirector* Director, float W, float H, float S);
	void DrawPhone(ABKHero* Hero, const ABKDirector* Director);
	void DrawChart(const ABKDirector* Director, const ABKHero* Me, float X, float Y, float Wide, float High, double View, bool bAll);
	void Route(const ABKDirector* Director, const ABKHero* Me);
	TArray<FVector2D> Trail;
	FVector WayTo = FVector::ZeroVector;
	double WayAt = 0.0;
	double WayLong = 0.0;
	void DrawMetro(const ABKHero* Hero, float W, float H, float S);
};
