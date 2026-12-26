// Bir kun: what bullets do to the city. Windows, holes, things that fall over

#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "BKBreak.generated.h"

class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

enum class EBKStuff : uint8 { Stone, Metal, Wood, Soil, Soft, Glass, Water };

/** One thing of the city that was hit. Force: 0 is a crack, 255 a broken pane, between them the push for a thing */
USTRUCT()
struct FBKStrike
{
	GENERATED_BODY()

	UPROPERTY()
	UInstancedStaticMeshComponent* Comp = nullptr;

	UPROPERTY()
	int32 Index = 0;

	UPROPERTY()
	uint8 Pane = 0;

	UPROPERTY()
	uint8 Force = 0;

	UPROPERTY()
	FVector_NetQuantize At = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantizeNormal Way = FVector::ForwardVector;
};

/** The first pane or loose thing on the way of a bullet */
struct FBKFind
{
	FBKStrike Strike;
	FVector Point = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
	float Time = 2.0f;			// part of the way, more than one means nothing
	bool bPane = false;
	bool bClosed = false;		// nothing real behind the glass
	EBKStuff Stuff = EBKStuff::Glass;
};

UCLASS()
class BIRKUN_API ABKBreak : public AActor
{
	GENERATED_BODY()

public:

	ABKBreak();

	static ABKBreak* Get(const UObject* World);

	int32 Count() const { return Done.Num(); }

	bool Find(const FVector& From, const FVector& To, FBKFind& Out) const;

	/** On the host: a bullet with this force came */
	void Take(FBKStrike Strike);

	/** On the host: an explosion */
	void Burst(const FVector& At, float Radius);

	static EBKStuff Stuff(const FHitResult& Hit);

	/** The wall is only a simple box behind a drawn front */
	static bool Ghost(const FHitResult& Hit) { return Hit.GetComponent() && !Hit.GetComponent()->IsVisible(); }

	/** Hole, dust, chips and sound on this machine */
	void Mark(const FHitResult& Hit, EBKStuff Stuff, const FVector& Way, float Size = 1.0f);

	/** Marks everything a shot of somebody else touches */
	void Seen(const FVector& From, const FVector& To, const AActor* Who);
	void Scorch(const FVector& At, float Size);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	struct FPane { float X0, Z0, X1, Z1, Y; };

	struct FKind
	{
		TArray<FPane> Panes;
		FBox Box = FBox(ForceInit);
		int32 What = 0;			// 0 panes, 1 falls over, 2 lamp, 3 screen
	};

	struct FSource
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Comp;
		int32 Kind = 0;
		bool bClosed = false;
		int32 GlassSlot = 0;
	};

	struct FHole
	{
		FTransform Place;
		uint32 Broken = 0;
		TMap<int32, int32> Panes;				// loose pane -> instance
		TArray<TPair<int32, int32>> Cracks;		// pane, instance
		bool bGone = false;
	};

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnRep_Done();

	void Learn();
	void Apply(const FBKStrike& Strike, bool bFresh);
	void ApplyPane(const FBKStrike& Strike, const FSource& From, FHole& Hole, bool bFresh);
	void ApplyThing(const FBKStrike& Strike, const FSource& From, FHole& Hole, bool bFresh);
	void Litter(const FVector& At, const FVector& Side, float Width, int32 Count);
	void Crack(USceneComponent* On, const FVector& At, const FVector& Normal, float Size);

	UInstancedStaticMeshComponent* Set(const FString& Name, UStaticMesh* Mesh, const UInstancedStaticMeshComponent* Like, UMaterialInterface* Paint);
	static uint64 Key(int32 Source, int32 Index) { return (uint64(uint32(Source)) << 32) | uint32(Index); }
	static FIntVector Cell(const FVector& At) { return FIntVector(FMath::FloorToInt(At.X / 800.0), FMath::FloorToInt(At.Y / 800.0), FMath::FloorToInt(At.Z / 800.0)); }
	static FTransform PaneAt(const FTransform& Place, const FPane& Pane);

	UPROPERTY(ReplicatedUsing=OnRep_Done)
	TArray<FBKStrike> Done;

	UPROPERTY()
	TMap<FString, UInstancedStaticMeshComponent*> Sets;

	UPROPERTY()
	TArray<UDecalComponent*> Marks;

	UPROPERTY()
	TArray<UStaticMeshComponent*> CarCracks;

	TArray<FKind> Kinds;
	TArray<FSource> Sources;
	TMap<TWeakObjectPtr<UInstancedStaticMeshComponent>, int32> Known;
	TMap<FIntVector, TArray<uint64>> Grid;
	TMap<uint64, FHole> Holes;
	TMap<uint64, float> Hurt;
	int32 Seen_ = 0;
	int32 NextMark = 0;
	int32 NextCrack = 0;
	bool bFirst = true;
};
