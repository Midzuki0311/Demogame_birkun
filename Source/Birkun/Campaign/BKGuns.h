// Bir kun: guns, things to pick up, effects

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BKGuns.generated.h"

class ABKHero;
enum class EBKStuff : uint8;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/** What can lie on the ground */
UENUM(BlueprintType, meta=(ScriptName="BKItemKind"))
enum class EBKItem : uint8
{
	Pistol,
	Smg,
	Carbine,
	Shotgun,
	Rifle,
	Launcher,
	Assault,
	Quiet,
	Grenade,
	Medkit,
	Ammo,
	Naswai,
	Knife,
	Cleaver,
	Pan,
	Pin,
	Bat,
	Stick,
	Extinguisher,
	Bottle,
	Axe,
	Crowbar,
	Sledge,
	Wrench,
	Spade
};

/** A thing to hit with: from a kitchen, from a shop, from a wall */
struct FBKBlade
{
	const TCHAR* Name;
	const TCHAR* Model;
	float Damage;
	float Reach;			// cm
	float Time;				// seconds of one blow
	int32 Uses;				// how many bodies it stands
	float Force;			// throws back, cm per second
	int32 Many;				// bodies in one blow
	uint8 Kind;				// 0 cuts, 1 blunt, 2 metal, 3 glass
	float Lean;				// how the long side looks forward, degrees

	FString Path() const { return FString(TEXT("/Game/Birkun/Hands/SM_HND_")) + Model; }
	static constexpr int32 Num = 13;
	static const FBKBlade& Get(int32 Id);
	static bool Is(EBKItem Item) { return Item >= EBKItem::Knife; }
	static int32 Of(EBKItem Item) { return static_cast<int32>(Item) - static_cast<int32>(EBKItem::Knife); }
	static EBKItem Item(int32 Id) { return static_cast<EBKItem>(static_cast<int32>(EBKItem::Knife) + Id); }
};

/** Numbers of one gun. Lengths are in centimetres along the model: Y is forward, Z is up */
struct FBKGun
{
	const TCHAR* Name;
	const TCHAR* Model;
	const TCHAR* Sound;
	int32 Slot;
	int32 Mag;
	int32 Reserve;			// -1 never ends
	float Rate;				// seconds between shots
	bool bAuto;
	int32 Pellets;
	float Damage;
	float Spread;			// degrees from the hip
	float AimSpread;
	float Kick;				// degrees of the view
	float Reload;
	float Zoom;				// field of view while aiming
	int32 Pierce;			// how many bodies one bullet passes
	FVector Guard;			// middle of the handguard
	FVector RearSight;
	FVector FrontSight;
	FVector Muzzle;
	FVector Magazine;

	/** How far the infected hear a shot, cm */
	float Loud() const { return FCString::Strcmp(Sound, TEXT("Quiet")) == 0 ? 450.0f : 2600.0f; }
	/** Muzzle velocity, cm per second */
	float Speed() const
	{
		return IsPistol() ? 37000.0f : Pellets > 1 ? 40000.0f : Zoom < 30.0f ? 85000.0f : FCString::Strcmp(Sound, TEXT("Quiet")) == 0 ? 29500.0f : FCString::Strcmp(Sound, TEXT("Smg")) == 0 ? 39000.0f : FCString::Strcmp(Sound, TEXT("Assault")) == 0 ? 90000.0f : 71500.0f;
	}
	/** Goes through a thin wall */
	float Pass() const { return Zoom < 30.0f ? 2.2f : IsPistol() || Pellets > 1 ? 0.55f : 1.0f; }
	bool IsPistol() const { return Slot == 1; }
	/** Loaded by hand, one after another, without a magazine */
	bool Shells() const { return Pellets > 1 || Mag == 1; }
	FString Path() const { return Model[0] == TEXT('/') ? FString(Model) : FString(TEXT("/Game/Birkun/Weapons/")) + Model; }
	/** Models of the Epic pack begin at the top of the grip, our own ones in the middle of the palm */
	FVector Base() const;
	/** Put a model into the hand it is attached to. No gun: the thing lies in the palm as it is */
	static void Seat(USceneComponent* Thing, const FBKGun* Gun);
	/** From the palm to the end of the stock */
	float Butt() const;
	/** Tells the body how to hold this gun. Nothing: empty hands */
	static void Fit(class UBKAnim* Body, const FBKGun* Gun);
	static const FBKGun& Get(int32 Id);
	static constexpr int32 Num = 8;
};

namespace BKAsset
{
	UStaticMesh* Mesh(const FString& Path);
	USoundBase* Sound(const TCHAR* Name);
	class USoundAttenuation* Attenuation(float Range);
	void Play(const UObject* World, const TCHAR* Name, const FVector& At, float Volume = 1.0f, float Pitch = 1.0f, float Range = 4000.0f);
	void Play2D(const UObject* World, const TCHAR* Name, float Volume = 1.0f, float Pitch = 1.0f);
}

/** Smoke, dust, blood, sparks, tracers and shells: one actor with a pool of simple sprites */
UCLASS()
class BIRKUN_API ABKFx : public AActor
{
	GENERATED_BODY()

public:

	ABKFx();

	static ABKFx* Get(const UObject* WorldContext);

	void Puff(const FVector& At, const FLinearColor& Color, float Size, float Grow, float Life, const FVector& Velocity = FVector::ZeroVector, float Glow = 0.0f, float Gravity = 0.0f);
	void Impact(const FVector& At, const FVector& Normal, bool bBlood);

	/** Dust, chips and sparks of a bullet in this stuff */
	void Struck(const FVector& At, const FVector& Normal, EBKStuff Stuff, float Size);
	void Sparks(const FVector& At, const FVector& Way, int32 Count);

	/** Rings on the water, drops and the sound. Force 1 is a bullet, 0.4 a step */
	void Drip(const FVector& At, float Force, bool bSound = true);
	/** The surface of water under this place, if there is any */
	static bool Water(const UWorld* World, const FVector& At, float Down, FVector& Out, const AActor* Ignore = nullptr);
	/** A rink is under the feet */
	static bool Ice(const UWorld* World, const FVector& At, float Down, const AActor* Ignore = nullptr);

	/** Small solid pieces that fly, fall and lie for a while */
	void Chips(const FVector& At, const FVector& Way, int32 Count, const FLinearColor& Color, float Size, bool bGlass, float Speed = 260.0f);

	/** A whole pane, unit size in X and Z, falls out in pieces */
	void Shatter(const FTransform& Pane, const FVector& Way);
	void Tracer(const FVector& From, const FVector& To);
	void Shell(const FVector& At, const FVector& Velocity);
	void Blast(const FVector& At);

	/** Blood on the ground that spreads slowly, or splashes on a wall */
	static void Pool(UWorld* World, const FVector& At, float Size, float Life);
	static void Splash(UWorld* World, const FVector& From, const FVector& Way, const AActor* Ignore);

	virtual void Tick(float DeltaSeconds) override;

protected:

	struct FBit
	{
		FVector Velocity = FVector::ZeroVector;
		float Age = 1.0f;
		float Life = 0.0f;
		float Size = 1.0f;
		float Grow = 0.0f;
		float Gravity = 0.0f;
		float Alpha = 1.0f;
		float Roll = 0.0f;
		int32 Kind = 0;		// 0 sprite, 1 tracer, 2 shell
	};

	int32 Take(int32 Kind);

	UPROPERTY()
	TArray<UStaticMeshComponent*> Parts;

	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> Paints;

	UPROPERTY()
	UPointLightComponent* Flash;

	struct FPiece
	{
		FVector Velocity = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float Floor = 0.0f;
		float Left = 0.0f;
		bool bLies = false;
	};

	int32 TakePiece(bool bGlass);

	UPROPERTY()
	TArray<UStaticMeshComponent*> Solids;

	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> SolidPaints;

	TArray<FPiece> Pieces;
	int32 NextPiece[2] = { 0, 0 };

	struct FRing
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		TWeakObjectPtr<UMaterialInstanceDynamic> Skin;
		float Age = 1.0f;
		float Life = 0.0f;
		float Size = 0.0f;
	};
	TArray<FRing> Rings;

	UPROPERTY()
	TArray<UStaticMeshComponent*> RingKeep;

	TArray<FBit> Bits;
	int32 Next[3] = { 0, 0, 0 };
	float FlashLeft = 0.0f;
};

/** Anything the hero can use with E */
UCLASS(abstract)
class BIRKUN_API ABKUse : public AActor
{
	GENERATED_BODY()

public:

	virtual FString GetPrompt(const ABKHero* Hero) const { return FString(); }

	/** On the machine of the player. True when nothing is left for the host */
	virtual bool UseHere(ABKHero* Hero) { return false; }

	/** On the host */
	virtual void Use(ABKHero* Hero) {}
	virtual FVector GetUsePoint() const { return GetActorLocation(); }
	virtual float GetUseRange() const { return 190.0f; }
	virtual bool CanUse(const ABKHero* Hero) const { return true; }
};

/** A gun or supplies on the ground */
UCLASS()
class BIRKUN_API ABKPickup : public ABKUse
{
	GENERATED_BODY()

public:

	ABKPickup();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing=OnRep_Item, Category="Pickup")
	EBKItem Item = EBKItem::Smg;

	UFUNCTION()
	void OnRep_Item();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool UseHere(ABKHero* Hero) override;

	/** Bullets left in a dropped gun. -1 means full */
	int32 Mag = -1;
	int32 Reserve = -1;

	/** Falls to the ground as a real thing */
	void Throw(const FVector& Velocity);

	/** Somebody has put it here neatly: on a table, on a counter. Before FinishSpawning */
	bool bLies = false;

	/** Lays a thing on the first surface under this place */
	static ABKPickup* Lay(UWorld* World, EBKItem Item, const FVector& From, float Yaw, float Down = 260.0f);

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual bool CanUse(const ABKHero* Hero) const override { return bReady; }

	static const TCHAR* ItemName(EBKItem Item);

protected:

	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	void Show();
	void Settle();
	FTransform Home;
	FTimerHandle Rest;

	UPROPERTY(VisibleAnywhere, Category="Pickup")
	UBoxComponent* Box;

	UPROPERTY(VisibleAnywhere, Category="Pickup")
	UStaticMeshComponent* Model;

	bool bReady = true;
};

/** A thrown grenade */
UCLASS()
class BIRKUN_API ABKGrenade : public AActor
{
	GENERATED_BODY()

public:

	ABKGrenade();

	/** Explodes on contact when shot from the launcher */
	void Launch(const FVector& Velocity, bool bInContact);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void Burst(const FVector& At, float Radius, float Damage);
	static void Explode(UWorld* World, const FVector& At, AActor* Causer, float Radius, float Damage);

protected:

	UPROPERTY(VisibleAnywhere, Category="Grenade")
	UStaticMeshComponent* Model;

	UPROPERTY(Replicated)
	FVector_NetQuantize First = FVector::ZeroVector;

	UPROPERTY(Replicated)
	bool bContact = false;

	FVector Speed = FVector::ZeroVector;
	float Fuse = 2.4f;
	double NextBeep = 0.0;
};

/** A thing thrown by hand: a bottle breaks with a noise, the others fall and lie */
UCLASS()
class BIRKUN_API ABKThrown : public AActor
{
	GENERATED_BODY()

public:

	ABKThrown();
	void Launch(int32 InBlade, int32 InUses, const FVector& Velocity);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	void Land(const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category="Thrown")
	UStaticMeshComponent* Model;

	UPROPERTY(Replicated)
	FVector_NetQuantize First = FVector::ZeroVector;

	UPROPERTY(Replicated)
	uint8 Blade = 0;

	FVector Speed = FVector::ZeroVector;
	int32 Uses = 1;
	float Age = 0.0f;
	bool bOver = false;
};

/** Fire with smoke and a trembling light */
UCLASS()
class BIRKUN_API ABKFire : public AActor
{
	GENERATED_BODY()

public:

	ABKFire();

	/** 1 is a burning car */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fire")
	float Size = 1.0f;

	/** Only the smoke column far away */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fire")
	bool bOnlySmoke = false;

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:

	UPROPERTY(VisibleAnywhere, Category="Fire")
	TArray<UStaticMeshComponent*> Flames;

	UPROPERTY(VisibleAnywhere, Category="Fire")
	UStaticMeshComponent* Smoke;

	UPROPERTY(VisibleAnywhere, Category="Fire")
	UPointLightComponent* Light;

	float Seed = 0.0f;
};
