// Bir kun: the underground railway. Lines, a train that really goes through the tunnels, lamps

#pragma once

#include "CoreMinimal.h"
#include "BKGuns.h"
#include "GameFramework/Actor.h"
#include "BKRail.generated.h"

class UAudioComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** One line: points of its middle every Step cm, both tracks lie on the sides of it */
USTRUCT(BlueprintType)
struct FBKTrackLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	FLinearColor Color = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	float Step = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	TArray<FVector> Path;

	/** Distance from the middle to a track in every point */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	TArray<float> Side;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	TArray<FString> Stops;

	/** Where the stops are, cm from the beginning */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	TArray<float> At;

	/** Which train goes here: the first letters of its meshes. TR is the metro */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	FString Style = TEXT("TR");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	int32 Count = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	float CarLong = 1956.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	float HeadLong = 1956.0f;

	/** The fastest, cm per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	float Top = 1950.0f;

	/** How far the leaves of the doors go */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	float Slide = 60.0f;

	/** The first and the last carriage are locomotives */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	bool bLoco = false;

	/** Goes under the sky */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	bool bOpenAir = false;
};

UCLASS()
class BIRKUN_API ABKRail : public AActor
{
	GENERATED_BODY()

public:

	ABKRail();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	TArray<FBKTrackLine> Lines;

	static ABKRail* Get(const UObject* World);

	/** A point of a track. Way 1 goes to the last stop, -1 to the first. The train keeps to the right */
	FVector Track(int32 Line, float Along, int32 Way) const;

	/** Somewhere in the tunnels not far from here. False when we are not in the tunnels */
	bool Lurk(const FVector& From, float MinDistance, float MaxDistance, FVector& Out) const;

	/** Change of lines: the station next to this one */
	static FString Change(const FString& Station);
};

USTRUCT(BlueprintType)
struct FBKLampSpot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	FVector At = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	FLinearColor Color = FLinearColor::White;

	/** Candelas */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	float Power = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	float Range = 1000.0f;
};

/** Thousands of lamps, but only the nearest ones really shine */
UCLASS()
class BIRKUN_API ABKLamps : public AActor
{
	GENERATED_BODY()

public:

	ABKLamps();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	TArray<FBKLampSpot> Spots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	int32 Pool = 72;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	float Reach = 6500.0f;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	TMap<FIntVector, TArray<int32>> Cells;

	UPROPERTY()
	TArray<UPointLightComponent*> Lights;
	TArray<int32> Owner_;
	TArray<float> Bright;
	double NextSort = 0.0;
};

/** What everybody has to know to see the same train in the same place */
USTRUCT()
struct FBKTrip
{
	GENERATED_BODY()

	UPROPERTY()
	uint8 Line = 0;

	UPROPERTY()
	int8 Way = 1;

	/** Number of the stop the train goes to */
	UPROPERTY()
	uint8 Goal = 0;

	/** Where it started, cm along the line */
	UPROPERTY()
	float From = 0.0f;

	/** It comes out of the tunnel already moving */
	UPROPERTY()
	bool bComing = false;

	/** After the last stop it goes away empty */
	UPROPERTY()
	bool bLeaving = false;

	/** Time of the server when the wheels began to turn */
	UPROPERTY()
	double Began = 0.0;
};

UCLASS()
class BIRKUN_API ABKTrain : public AActor
{
	GENERATED_BODY()

public:

	ABKTrain();

	static constexpr int32 MaxCars = 9;

	void Come(int32 Line, int32 Way, int32 Stop);
	const FBKTrip& GetTrip() const { return Trip; }
	bool HasInside(const FVector& At) const;
	bool IsOpen() const { return Open > 0.4f; }
	float GetHeard() const { return Heard; }
	/** The carriage under these feet, if there is one */
	static USceneComponent* FloorOf(const UObject* World, const FVector& At);

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Seconds the doors stay open */
	static constexpr float Stand = 16.0f;

protected:

	double Clock() const;
	const FBKTrackLine* Mine() const;
	/** Length of this carriage and where its middle is, counted from the middle of the train to the head */
	float Long(int32 Car) const;
	float Place(int32 Car) const;
	void Dress();
	/** Way made since the start, and the speed. Total is the whole time of the trip */
	float Passed(float Time, float& Speed, float& Total) const;
	void Put(float Along);
	void Doors(float Open);
	void Gather();
	void Say(const FString& Words);
	void Shove(float Speed);
	double Now() const;
	float Heard = 1.0f;
	int32 Cars = 4;
	FString Shown;
	bool bHorn = false;
	double NextNeed = 0.0;
	int32 Lonely = 0;

	UFUNCTION()
	void OnRep_Trip();

	UPROPERTY(ReplicatedUsing=OnRep_Trip)
	FBKTrip Trip;

	UPROPERTY(VisibleAnywhere, Category="Train")
	USceneComponent* Base;

	UPROPERTY()
	TArray<UStaticMeshComponent*> Body;

	UPROPERTY()
	TArray<UStaticMeshComponent*> Glass;

	/** Four sets of leaves for every car */
	UPROPERTY()
	TArray<UStaticMeshComponent*> Leaves;

	UPROPERTY()
	TArray<UPointLightComponent*> Lamps;

	UPROPERTY()
	USpotLightComponent* Head;

	UPROPERTY()
	UAudioComponent* Noise;

	float Open = 0.0f;
	bool bChimed = false;
	bool bTold = false;
	bool bGathered = false;
	float LastAlong = 0.0f;
};

/** A post on the platform: calls the train */
UCLASS()
class BIRKUN_API ABKCall : public ABKUse
{
	GENERATED_BODY()

public:

	ABKCall();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	int32 Line = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	int32 Stop = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rail")
	int32 Way = 1;

	UPROPERTY(VisibleAnywhere, Category="Rail")
	UStaticMeshComponent* Shape;

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual bool CanUse(const ABKHero* Hero) const override;
	virtual float GetUseRange() const override { return 280.0f; }
	virtual FVector GetUsePoint() const override { return GetActorLocation() + FVector(0, 0, 120); }
};
