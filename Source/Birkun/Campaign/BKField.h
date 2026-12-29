// Bir kun: what is under the feet all over the city, the grass and litter round the player and the far crowd of the dead

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BKField.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class ABKHero;

namespace BKGround
{
	enum EKind : uint8 { Bare, Road, Pave, House, Water, Ariq, Grass, Ramp, Rail, Pitch, Farm, Works, Yard, Wood };

	/** Kind of the ground, 2 m cells. World centimetres */
	uint8 At(double X, double Y);

	/** Open ground where somebody can walk */
	bool Walk(double X, double Y);
}

/** One of the far dead: only a place, a step and a model baked with its walk */
struct FBKFar
{
	FVector2D At = FVector2D::ZeroVector;
	float Yaw = 0.0f;
	float Aim = 0.0f;
	float Speed = 0.0f;
	float Clock = 0.0f;
	float Size = 1.0f;
	float Think = 0.0f;
	float Fall = -1.0f;			// seconds since the shot
	float FallYaw = 0.0f;
	uint8 Model = 0;
	bool bRun = false;
};

UCLASS(NotPlaceable, Transient)
class BIRKUN_API ABKField : public AActor
{
	GENERATED_BODY()

public:

	ABKField();

	static ABKField* Get(const UObject* World);

	virtual void Tick(float DeltaSeconds) override;

	/** A bullet flies through the far crowd. Returns how far it went before it met somebody, or a negative number */
	float Shot(const FVector& From, const FVector& To, bool& bHead, int32& Who) const;
	void Kill(int32 Who, const FVector& Way);

	/** A blast or a loud shot */
	void Blast(const FVector& At, float Radius);
	void Noise(const FVector& At, float Radius);

	int32 Count() const;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	struct FKind
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		int32 Each = 0;			// places in one cell
		float Small = 1.0f, Big = 1.0f;
		uint8 Sort = 0;			// 0 grass, 1 weeds, 2 litter, 3 stones
	};

	void Plant();
	void Cell(int32 Slot, const FIntPoint& Where);
	void Crowd(float DeltaSeconds);
	bool Birth(FBKFar& Out, const FVector& Eye, const FVector& Look, bool bFirst) const;

	UPROPERTY(Transient)
	TArray<UInstancedStaticMeshComponent*> Meshes;

	UPROPERTY(Transient)
	TArray<UInstancedStaticMeshComponent*> Dead;

	TArray<FKind> Kinds;
	TArray<FIntPoint> Cells;
	TArray<FBKFar> Far;
	TArray<TArray<FTransform>> Before;
	TArray<float> Walks, Runs;		// speed of the baked clips
	TArray<int32> Seeds;			// who they are when they come close
	double NextCall = 0.0;
	bool bStarted = false;
};
