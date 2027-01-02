// Bir kun: the way from the mall to the train. Six chapters, ten tasks in each, the army, the helicopter and the navigator

#pragma once

#include "CoreMinimal.h"
#include "BKCampaign.h"
#include "BKGuns.h"
#include "GameFramework/Actor.h"
#include "BKTale.generated.h"

class ABKCar;
class ABKCivil;
class UAudioComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** What has to be done */
enum class EBKTask : uint8
{
	Mall,		// the first chapter leads itself
	Go,			// come to the place
	Phone,		// take the phone out
	Arm,		// take a gun
	Call,		// call somebody
	Answer,		// somebody calls
	Talk,		// speak with a man
	Take,		// collect things
	Use,		// work on things for some seconds
	Kill,		// clean the place
	Hold,		// stay there until the time is over
	Ride,		// by train to another station
	Drive,		// by car
	Lead,		// bring people
	Convoy,		// walk with the armoured car
	Plant,		// explosives, then away
	Boss,
	Board		// the last train
};

/** One task from the file */
struct FBKTask
{
	struct FSpot
	{
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
		float Seconds = 0.0f;
		FString Model;
		FString Text;
	};
	struct FPack
	{
		int32 Count = 0;
		FVector At = FVector::ZeroVector;
		float Wide = 500.0f;
		bool bHunting = false;
		uint8 Type = 0;
	};
	struct FMan
	{
		/** 0 rifle, 1 shield, 2 captain, 3 doctor, 4 marksman */
		uint8 Kind = 0;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
		/** 0 stays on his post, 1 goes with the players, 2 goes with the armoured car */
		uint8 Mode = 0;
	};
	struct FPerson
	{
		FString Name;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
		/** 2 sits, 3 stands, 4 wounded, 5 goes after the players */
		uint8 Mood = 3;
		int32 Seed = 0;
	};
	struct FWheels
	{
		int32 Body = 2;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
	};

	int32 Chapter = 1;
	int32 Number = 1;
	EBKTask Kind = EBKTask::Go;
	FString Title;
	FString Goal;
	FString Who;
	FVector At = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;
	float HomeYaw = 0.0f;
	float Near = 700.0f;
	int32 Need = 1;
	float Seconds = 0.0f;
	/** Seconds between the waves, and how many come in one */
	float Wave = 0.0f;
	int32 Crowd = 6;
	bool bCalm = false;
	bool bFlight = false;		// a helicopter comes at the end
	bool bGuns = false;			// a helicopter helps with its gun

	TArray<FSpot> Spots;
	TArray<FSpot> Decor;		// things that only stand there
	TArray<FPack> Packs;
	TArray<FMan> Men;
	TArray<FPerson> People;
	TArray<FWheels> Cars;
	TArray<FVector> Road;

	/** Every machine reads the same file */
	static const TArray<FBKTask>& All();
	static FString Chapter_(int32 Number);
	static constexpr int32 Mall = 10;		// so many tasks are in the mall
};

/** A thing of a task: taken, switched on, repaired */
UCLASS(NotPlaceable)
class BIRKUN_API ABKSpot : public ABKUse
{
	GENERATED_BODY()

public:

	ABKSpot();

	void Setup(const FString& InText, const FString& InModel, float InSeconds, bool bInTake);
	/** Only stands here */
	void Still() { bDone = true; }
	const FString& GetModel() const { return Model; }

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual bool CanUse(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual float GetUseRange() const override { return 260.0f; }
	virtual FVector GetUsePoint() const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	bool IsDone() const { return bDone; }
	float GetProgress() const { return Progress; }
	const FString& GetText() const { return Text; }

	/** A man stands here, the thing itself is not seen */
	bool bMan = false;
	int32 Index = 0;
	/** The place from the file, the real one can be a little aside */
	FVector Meant = FVector::ZeroVector;

protected:

	UFUNCTION()
	void OnRep_Model();

	UFUNCTION()
	void OnRep_Done();

	UPROPERTY(VisibleAnywhere, Category="Spot")
	UStaticMeshComponent* Shape;

	UPROPERTY(Replicated)
	FString Text;

	UPROPERTY(ReplicatedUsing=OnRep_Model)
	FString Model;

	UPROPERTY(Replicated)
	float Seconds = 0.0f;

	UPROPERTY(Replicated)
	float Progress = 0.0f;

	UPROPERTY(Replicated)
	bool bTake = false;

	UPROPERTY(ReplicatedUsing=OnRep_Done)
	bool bDone = false;

	TWeakObjectPtr<ABKHero> Worker;
	double NextTick_ = 0.0;
};

/** A man of the army: helmet, vest, rifle or a big shield */
UCLASS(NotPlaceable)
class BIRKUN_API ABKSoldier : public ABKFriend
{
	GENERATED_BODY()

public:

	ABKSoldier();

	void Enlist_(uint8 InKind, uint8 InMode, const FVector& InPost, float InYaw, int32 InSeed);
	void Order(uint8 InMode, const FVector& InPost) { Mode = InMode; Post = InPost; }

	uint8 GetKind() const { return Kind; }
	uint8 GetMode() const { return Mode; }
	FString GetRank() const;

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	TWeakObjectPtr<AActor> Wagon;
	FVector Place_ = FVector::ZeroVector;
	int32 Step = 0;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;
	virtual void Suit() override;
	virtual void Think() override;
	virtual bool Lead(FVector& Out, float& Stop, float& Aside) const override;

	UFUNCTION()
	void OnRep_Kind();

	UPROPERTY(ReplicatedUsing=OnRep_Kind)
	uint8 Kind = 255;

	UPROPERTY(Replicated)
	int32 Seed = 1;

	UPROPERTY()
	UStaticMeshComponent* Shield = nullptr;

	uint8 Mode = 0;
	FVector Post = FVector::ZeroVector;
	float PostYaw = 0.0f;
	double DownAt = 0.0;
	double NextBash = 0.0;
};

/** An armoured car that rolls along the street with soldiers round it */
UCLASS(NotPlaceable)
class BIRKUN_API ABKWagon : public AActor
{
	GENERATED_BODY()

public:

	ABKWagon();
	void Go(const TArray<FVector>& InRoad);
	float GetPart() const { return Length > 0.0f ? FMath::Clamp(Along / Length, 0.0f, 1.0f) : 0.0f; }
	bool IsMoving() const { return Pace > 20.0f; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	UPROPERTY(VisibleAnywhere, Category="Wagon")
	UStaticMeshComponent* Body;

	UPROPERTY(VisibleAnywhere, Category="Wagon")
	UStaticMeshComponent* Wheels[4];

	UPROPERTY(VisibleAnywhere, Category="Wagon")
	USpotLightComponent* Lamp;

	UPROPERTY(VisibleAnywhere, Category="Wagon")
	UAudioComponent* Engine;

	UPROPERTY(Replicated)
	float Along = 0.0f;

	UPROPERTY(Replicated)
	TArray<FVector_NetQuantize> Road;

	float Seen = 0.0f;
	float Length = 0.0f;
	float Pace = 0.0f;
	float Roll = 0.0f;
	double NextLook = 0.0;
	double NextShot = 0.0;
	bool bWait = false;
};

/** Flies over the city. Every machine counts the way by the clock of the host */
UCLASS(NotPlaceable)
class BIRKUN_API ABKHeli : public AActor
{
	GENERATED_BODY()

public:

	ABKHeli();

	/** 0 flies by, 1 stops over the place and leaves something, 2 goes round and shoots */
	void Go(uint8 InMode, const FVector& InOver, float InSeconds);
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	double Clock() const;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBurst(FVector_NetQuantize At);

	UPROPERTY(VisibleAnywhere, Category="Heli")
	UStaticMeshComponent* Body;

	UPROPERTY(VisibleAnywhere, Category="Heli")
	UStaticMeshComponent* Rotor;

	UPROPERTY(VisibleAnywhere, Category="Heli")
	UStaticMeshComponent* Tail;

	UPROPERTY(VisibleAnywhere, Category="Heli")
	USpotLightComponent* Lamp;

	UPROPERTY(VisibleAnywhere, Category="Heli")
	UAudioComponent* Noise;

	UPROPERTY(Replicated)
	uint8 Mode = 0;

	UPROPERTY(Replicated)
	FVector_NetQuantize Over = FVector::ZeroVector;

	UPROPERTY(Replicated)
	double Began = 0.0;

	UPROPERTY(Replicated)
	float Seconds = 20.0f;

	FVector Last = FVector::ZeroVector;
	FRotator Lean = FRotator::ZeroRotator;
	float Turn = 0.0f;
	double NextShot = 0.0;
	FVector Aim = FVector::ZeroVector;
};

/** Leads the team from task to task */
UCLASS(NotPlaceable)
class BIRKUN_API ABKTale : public AActor
{
	GENERATED_BODY()
	friend class ABKTest;

public:

	ABKTale();

	static ABKTale* Get(const UObject* World);

	/** On the host */
	void Start(int32 InStep, bool bPlace);
	void Work(double Now);
	void Jump(int32 To);

	/** The team lies on the ground: the task begins again */
	FVector Restart();

	const FBKTask* GetTask() const;
	int32 GetStep() const { return Step; }
	bool IsCalm() const;
	bool IsOver() const { return bOver; }
	int32 GetCount() const { return Count; }

	/** Somebody has finished with a thing */
	void OnSpot(ABKSpot* Spot, ABKHero* Who);

	/** The phone of a player */
	void OnCall(ABKHero* Who, const FString& Name);
	void OnAnswer(ABKHero* Who);
	void OnPhone(ABKHero* Who);

	/** Who is calling now, empty when the phone is silent */
	const FString& GetCaller() const { return Caller; }

	void Enlist(ABKSoldier* It) { Troops.AddUnique(It); }
	void Forget(ABKSoldier* It) { Troops.Remove(It); }
	const TArray<ABKSoldier*>& GetTroops() const { return Troops; }

	/** Things of the task for the marks on the screen */
	const TArray<TWeakObjectPtr<ABKSpot>>& GetSpots() const { return Spots; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	void Begin(bool bPlace);
	void Finish();
	void Clean(bool bAll);
	void Spawn();
	void Aim();
	bool Reached(const FVector& At, float Near, float High = 420.0f) const;
	ABKHero* Anyone() const;
	void Waves(double Now);
	void Herd(double Now);
	FVector Ground(const FVector& At) const;
	/** The nearest place where such a thing fits, on the ground */
	FVector Free(const FVector& At, const FVector& Half, float Yaw = 0.0f) const;

	UPROPERTY(Replicated)
	int32 Step = -1;

	UPROPERTY(Replicated)
	int32 Count = 0;

	UPROPERTY(Replicated)
	FString Caller;

	UPROPERTY(Replicated)
	bool bOver = false;

	TArray<TWeakObjectPtr<ABKSpot>> Spots;
	TArray<TWeakObjectPtr<ABKInfected>> Herds;
	TArray<FBKTask::FPack> Wait;
	TArray<TWeakObjectPtr<ABKCivil>> Led;

	UPROPERTY()
	TArray<ABKSoldier*> Troops;

	UPROPERTY()
	TArray<AActor*> Props;

	UPROPERTY()
	ABKWagon* Wagon = nullptr;

	double BeganAt = 0.0;
	double EndAt = 0.0;
	double NextWave = 0.0;
	double NextHerd = 0.0;
	double InsideAt = 0.0;
	double RingAt = 0.0;
	double NextClean = 0.0;
	float Left = 0.0f;
	int32 Killed = 0;
	bool bDone = false;
	bool bFlag = false;
	bool bTold = false;
	bool bGuns = false;
};

/** Ways along the streets */
namespace BKWay
{
	/** Corners of the way in the order from here. False when there is no street near */
	bool Find(const FVector2D& From, const FVector2D& To, TArray<FVector2D>& Out);
}
