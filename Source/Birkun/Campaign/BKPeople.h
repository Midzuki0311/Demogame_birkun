// Bir kun: people put together from scanned heads, hands and clothes

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BKPeople.generated.h"

class USkeletalMeshComponent;
class UMaterialInstanceDynamic;

/** How one person looks */
struct FBKLook
{
	bool bWoman = false;
	int32 Build = 0;			// 0 usual, 1 heavy, 2 thin
	int32 Face = 2;				// 1..6
	FString Top = TEXT("crewneck");
	FString Legs = TEXT("jeans");
	FString Shoes = TEXT("oxfords");
	FLinearColor Shirt = FLinearColor(0.2f, 0.2f, 0.2f);
	FLinearColor Jacket = FLinearColor(0.03f, 0.03f, 0.035f);
	FLinearColor Trousers = FLinearColor(0.03f, 0.03f, 0.035f);
	int32 Hair = 0;				// 0 short cut, then models of hair
	int32 Beard = 0;			// 0 none, 1 stubble, 2 full
	float Dark = 0.85f;			// melanin of the hair
	float Grey = 0.0f;
	FVector2f Skin = FVector2f(0.55f, 0.45f);
	bool bInfected = false;
	bool bDead = false;
	float Seed = 0.5f;

	/** 0 Mirfayz, 1..4 friends */
	static FBKLook Friend(int32 Who);
	static float Tall(int32 Who);
	static FBKLook Random(FRandomStream& Dice, bool bInfected);
};

namespace BKPeople
{
	/** Puts the person on the component. Clothes and the head follow its bones. False when the pack is not in the project */
	bool Dress(USkeletalMeshComponent* Body, const FBKLook& Look, bool bOnlyArms = false);

	/** The dead do not need their own face movement */
	/** Far people: no hair, a still face, no shadow of small parts */
	void Cheap(USkeletalMeshComponent* Body, bool bCheap);
	/** The full scan of clothes and the face for those who stand right in front */
	void Fine(USkeletalMeshComponent* Body, bool bFine);
	void Rest(USkeletalMeshComponent* Body);

	/** Camouflage and everything a soldier wears: a helmet, a vest, a pack. After Dress */
	void Uniform(USkeletalMeshComponent* Body, uint8 Kind, int32 Seed);

	/** Hangs a thing on the right hand, for any of the skeletons */
	void Give(USceneComponent* Thing, USkeletalMeshComponent* Body);
}

/** A body on the street. Exists only while the hero is near */
UCLASS()
class BIRKUN_API ABKCorpse : public AActor
{
	GENERATED_BODY()

public:

	ABKCorpse();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Corpse")
	int32 Seed = 1;

	/** Up to three frames are enough to fall and lie */
	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY(VisibleAnywhere, Category="Corpse")
	USceneComponent* Base;

	UPROPERTY(Transient)
	USkeletalMeshComponent* Body = nullptr;

	double FreezeAt = 0.0;
};
