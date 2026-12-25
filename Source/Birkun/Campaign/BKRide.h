// Bir kun: cars that can be driven and the metro

#pragma once

#include "CoreMinimal.h"
#include "BKGuns.h"
#include "BKRide.generated.h"

class ABKFriend;
class ABKHero;
class UAudioComponent;
class USpotLightComponent;
struct FMinimalViewInfo;

/** Sizes of one body, metres */
struct FBKBody
{
	const TCHAR* Id;
	const TCHAR* Title;
	float Length;
	float Width;
	float Height;
	float Base;			// distance between the axles
	float Track;
	float Wheel;		// radius
	float Mass;			// 1 is a usual saloon
	float Top;			// km/h
	float Pull;			// m/s2
	float Eye;			// eye height of the driver
	float Seat;			// seat from the middle, + is forward

	static const FBKBody& Get(int32 Id);
	static constexpr int32 Num = 11;
};

/** A car that works. Drives on its own simple physics: grip, body roll, four wheels that feel the road */
UCLASS()
class BIRKUN_API ABKCar : public ABKUse
{
	GENERATED_BODY()

public:

	ABKCar();

	/** Which body: 0 small hatch ... 10 electric saloon */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Car", meta=(ClampMin=0, ClampMax=10))
	int32 Body = 2;

	/** 0 white, 1 silver, 2 black, 3 grey, 4 blue, 5 red */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Car")
	int32 Paint = 0;

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual bool CanUse(const ABKHero* Hero) const override { return !Driver.IsValid(); }
	virtual float GetUseRange() const override { return 330.0f; }

	void Leave();
	void GetView(FMinimalViewInfo& Out, const FRotator& Look, float DeltaSeconds);
	float GetKmh() const;
	float GetHealth() const { return Health; }
	bool bInside = false;

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:

	virtual void BeginPlay() override;
	void Build();
	void Steer(float DeltaSeconds);
	void Feel(float DeltaSeconds);
	void RunOver();

	UPROPERTY(VisibleAnywhere, Category="Car")
	UBoxComponent* Box;

	UPROPERTY(VisibleAnywhere, Category="Car")
	USceneComponent* Sprung;

	UPROPERTY(VisibleAnywhere, Category="Car")
	UStaticMeshComponent* Shape;

	UPROPERTY(VisibleAnywhere, Category="Car")
	UStaticMeshComponent* Glass;

	UPROPERTY(VisibleAnywhere, Category="Car")
	UStaticMeshComponent* Wheels[4];

	UPROPERTY(VisibleAnywhere, Category="Car")
	USpotLightComponent* Beams[2];

	UPROPERTY(VisibleAnywhere, Category="Car")
	UAudioComponent* Engine;

	TWeakObjectPtr<ABKHero> Driver;

	UPROPERTY()
	TArray<ABKFriend*> Riders;

	FVector Velocity = FVector::ZeroVector;
	float Turn = 0.0f;
	float Spin = 0.0f;
	float Hang[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float Fall = 0.0f;
	FRotator Tilt = FRotator::ZeroRotator;
	FVector2D Load = FVector2D::ZeroVector;
	float Health = 1.0f;
	FVector Chase = FVector::ZeroVector;
	bool bLights = true;
	double LookedAt = 0.0;
	double NextHorn = 0.0;
	double NextSmoke = 0.0;
	double NextCrash = 0.0;
	double EnteredAt = 0.0;
	float Yaw = 0.0f;
};

/** The way down to the metro. The team rides to any other station */
UCLASS()
class BIRKUN_API ABKMetro : public ABKUse
{
	GENERATED_BODY()

public:

	ABKMetro();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metro")
	FString Station;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Metro")
	FLinearColor Line = FLinearColor(0.8f, 0.05f, 0.03f);

	UPROPERTY(VisibleAnywhere, Category="Metro")
	UStaticMeshComponent* Gate;

	virtual FString GetPrompt(const ABKHero* Hero) const override;
	virtual void Use(ABKHero* Hero) override;
	virtual float GetUseRange() const override { return 420.0f; }
	virtual FVector GetUsePoint() const override;

	/** All stations in alphabetical order */
	static TArray<ABKMetro*> All(const UObject* World);
};
