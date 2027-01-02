// Bir kun: living people of the city, lifts and the owner's key

#pragma once

#include "CoreMinimal.h"
#include "BKCampaign.h"
#include "GameFramework/Character.h"
#include "BKLife.generated.h"

class UStaticMeshComponent;

namespace BKOwner
{
	/** The free flight belongs to the author of the game: his computer has a key file. Everybody else does not even see it */
	bool MayFly();
}

/** Somebody who has not been bitten yet: runs away, hides, screams. When he is caught, he stands up as one of them */
UCLASS()
class BIRKUN_API ABKCivil : public ACharacter
{
	GENERATED_BODY()

public:

	ABKCivil();

	void Setup(int32 InSeed = 0);

	/** An ordinary evening: 1 walks, 2 sits, 3 stands, 4 the wounded guard, 0 runs for his life */
	void Settle(uint8 InMood);
	uint8 GetMood() const { return Mood; }
	int32 GetSeed() const { return Seed; }

	/** Falls and soon gets up as one of them */
	void Doom(float Seconds);

	/** An actor of the scene: looks are ready, he does nothing by himself */
	bool bPuppet = false;

	/** Belongs to the story: nobody bites him and he does not go away */
	bool bKept = false;
	bool IsDead() const { return bDead; }

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;

	void Think();
	void Follow();
	void Run(const FVector& From);
	void Fall();

	UFUNCTION()
	void OnRep_Seed();

	UFUNCTION()
	void OnRep_Dead();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastScream();

	/** The person grows from this number, the same on every machine */
	UPROPERTY(ReplicatedUsing=OnRep_Seed)
	int32 Seed = 0;

	UPROPERTY(ReplicatedUsing=OnRep_Dead)
	bool bDead = false;

	UPROPERTY(ReplicatedUsing=OnRep_Mood)
	uint8 Mood = 0;

	UFUNCTION()
	void OnRep_Mood();

	double RestUntil = 0.0;

	/** Sits in a corner and shakes */
	UPROPERTY(Replicated)
	bool bHides = false;

	float HP = 50.0f;
	bool bWoman = false;
	bool bFell = false;
	bool bOffRoad = false;
	bool bCheap = false;
	FVector Goal = FVector::ZeroVector;
	FVector Step = FVector::ZeroVector;
	float Pace = 470.0f;
	float Side = 1.0f;
	double NextThink = 0.0;
	double NextStep = 0.0;
	double NextFoot = 0.0;
	double NextScream = 0.0;
	double Calm = 0.0;
	double RiseAt = 0.0;
	double StillAt = 0.0;
};

/** The canals along the streets: the nearest one is heard */
UCLASS()
class BIRKUN_API ABKStream : public AActor
{
	GENERATED_BODY()

public:

	ABKStream();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stream")
	TArray<FVector> Spots;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;

	UPROPERTY()
	class UAudioComponent* Voice[2];

	TMap<FIntPoint, TArray<int32>> Grid;
	FVector Aim[2];
	float Loud[2] = { 0.0f, 0.0f };
	double Next = 0.0;
};

/** A lift: a cabin that really goes up and down with everybody inside */
UCLASS()
class BIRKUN_API ABKLift : public ABKUse
{
	GENERATED_BODY()

public:

	ABKLift();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lift")
	UStaticMeshComponent* Cabin;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lift")
	UStaticMeshComponent* DoorA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lift")
	UStaticMeshComponent* DoorB;

	/** Heights of the floors over the place of the actor, cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lift")
	TArray<float> Floors;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lift")
	TArray<FString> Names;

	/** cm per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lift")
	float Fast = 700.0f;

	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetUsePoint() const override;
	virtual float GetUseRange() const override { return 330.0f; }
	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual bool CanUse(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	virtual void BeginPlay() override;
	bool Has(const FVector& At) const;
	int32 FloorNear(const FVector& At) const;

	UPROPERTY(Replicated)
	int32 Goal = 0;

	float High = 0.0f;
	float Speed = 0.0f;
	float Open = 0.0f;
	bool bCame = true;

	/** Two leaves on every floor, so that nobody falls into the shaft */
	UPROPERTY()
	TArray<UStaticMeshComponent*> Gates;
};
