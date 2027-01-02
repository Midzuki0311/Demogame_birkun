// Bir kun: the first chapter. An evening in the mall, one drop in a cup of coffee, and the way out with bare hands

#pragma once

#include "CoreMinimal.h"
#include "BKGuns.h"
#include "GameFramework/Actor.h"
#include "BKEvening.generated.h"

class ABKCivil;
class ABKDirector;
class ABKHero;
class ABKInfected;
class ACameraActor;
class UAudioComponent;
class UBoxComponent;
class UStaticMeshComponent;

enum class EBKPart : uint8
{
	None,
	Dinner,		// 1 bring the order from the counter
	Drop,		// 2 the scene in the cafe
	Back,		// 3 back to the table
	Scream,		// 4 they are among us, find something to hit with
	Third,		// 5 down from the food court
	Second,		// 6 along the gallery, the near way is blocked
	First,		// 7 to the guard at the western door
	Alarm,		// 8 the gate goes up, it howls
	Door,		// 9 out to the street
	Over
};

/** The guard's box on the wall */
UCLASS()
class BIRKUN_API ABKSwitch : public ABKUse
{
	GENERATED_BODY()

public:

	ABKSwitch();
	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual bool CanUse(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual float GetUseRange() const override { return 230.0f; }

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category="Switch")
	UStaticMeshComponent* Box;
};

UCLASS(NotPlaceable)
class BIRKUN_API ABKEvening : public AActor
{
	GENERATED_BODY()

public:

	ABKEvening();

	static ABKEvening* Get(const UObject* World);

	bool IsActive() const { return Part > 0 && Part < static_cast<uint8>(EBKPart::Over); }
	EBKPart GetPart() const { return static_cast<EBKPart>(Part); }

	/** The number of the task in the first chapter, 1..10 */
	int32 GetSub() const;
	bool IsCalm() const { return IsActive() && GetPart() < EBKPart::Scream; }

	/** Inside the walls of the mall, on any floor */
	bool IsInside(const FVector& At) const;

	/** An open place of the same floor to walk to. Way: only in this direction */
	bool Stroll(const FVector& From, float Least, float Most, FVector& Out, const FVector& Way = FVector::ZeroVector) const;

	/** On the host: from the beginning or from a saved place */
	void Start(int32 Saved);

	/** On the host: one step of the story. The director calls it instead of the street */
	void Work(double Now);

	/** Where the team comes back to */
	FVector Home() const;

	void Press();
	void Jump(int32 To) { Set(static_cast<EBKPart>(FMath::Clamp(To, 1, 10))); }

	/** The scene in the cafe, on every machine by itself */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastScene();
	void EndScene();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	struct FSpot
	{
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
		float Wide = 0.0f;
	};
	struct FThing
	{
		EBKItem Item = EBKItem::Knife;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.0f;
	};

	void Read();
	void Set(EBKPart New);
	void Build();
	void Mood();
	void Scene(float DeltaSeconds);
	void People();
	void Lay();
	void Hunt(double Now, int32 Most, float Part, float Least, float Far);
	ABKInfected* Come(int32 Floor, float Least, float Far, bool bHunting);
	bool Reached(const FVector& Place, float Near, bool bFloor = true) const;
	int32 Floor() const;
	void Gather(const FVector& Around, float Yaw);
	UStaticMeshComponent* Thing(const TCHAR* Path, const FTransform& At, bool bHard);

	UPROPERTY(ReplicatedUsing=OnRep_Part)
	uint8 Part = 0;

	UFUNCTION()
	void OnRep_Part();

	/** The western gate, 0 closed, 1 open */
	UPROPERTY(Replicated)
	float Gate = 0.0f;

	FVector Table = FVector::ZeroVector, Order = FVector::ZeroVector, Cafe = FVector::ZeroVector;
	FVector DownTop = FVector::ZeroVector, DownEnd = FVector::ZeroVector, Blocked = FVector::ZeroVector, OpenTop = FVector::ZeroVector, OpenEnd = FVector::ZeroVector;
	FSpot GuardAt, PanelAt;
	FVector Exit = FVector::ZeroVector;
	FBox2D Bounds;
	TArray<FVector2D> Walls;
	TArray<FVector> Walks[4];
	TArray<FSpot> Seats, Gates, Jams;
	TArray<FThing> Things;
	bool bRead = false;
	bool bSeenJam = false;

	double PartAt = 0.0;
	double NextCome = 0.0;
	double NextTalk = 0.0;
	double NextWave = 0.0;
	int32 Said = 0;
	int32 WaveLeft = 0;
	uint8 Dressed = 0;
	bool bStripped = false;

	UPROPERTY()
	TArray<UStaticMeshComponent*> Shutters;

	/** The barricades stop the living, the others climb over */
	UPROPERTY()
	TArray<UBoxComponent*> JamWalls;

	UPROPERTY()
	TArray<USceneComponent*> Chairs;

	UPROPERTY()
	UAudioComponent* Air = nullptr;

	UPROPERTY()
	UAudioComponent* Siren = nullptr;

	UPROPERTY()
	TArray<AActor*> Hidden;

	UPROPERTY()
	TArray<ABKCivil*> Crowd;

	UPROPERTY()
	ABKCivil* Guard = nullptr;

	// ---- the scene
	double SceneAt = -1.0;
	int32 Shot = -1;

	UPROPERTY()
	ACameraActor* Eye = nullptr;

	UPROPERTY()
	ABKCivil* Doctor = nullptr;

	UPROPERTY()
	ABKCivil* Guest = nullptr;

	UPROPERTY()
	ABKCivil* Passer = nullptr;

	UPROPERTY()
	UStaticMeshComponent* Flask = nullptr;

	UPROPERTY()
	UStaticMeshComponent* Cup = nullptr;

	UPROPERTY()
	UStaticMeshComponent* Drip = nullptr;

	bool bDripped = false;
	bool bFell = false;
};
