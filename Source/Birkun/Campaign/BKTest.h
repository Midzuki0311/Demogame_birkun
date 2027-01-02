// Bir kun: walks through the game by a list of commands and takes pictures. Works only with -bktest=file

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BKTest.generated.h"

class ACameraActor;

UCLASS(NotPlaceable, Transient)
class BIRKUN_API ABKTest : public AActor
{
	GENERATED_BODY()

public:

	ABKTest();

	/** Starts the walk when the command line asks for it */
	static void Start(UWorld* World);

	virtual void Tick(float DeltaSeconds) override;

protected:

	bool Do(const TArray<FString>& W);

	double WaitUntil = 0.0;

	struct FHeldKey
	{
		FKey Key;
		double Until = 0.0;
	};
	TArray<FHeldKey> Pressed;

	UPROPERTY()
	ACameraActor* Camera = nullptr;

	/** Goes through the tasks by itself */
	void Auto();
	bool bAuto = false;
	double NextAuto = 0.0;
	double CalledAt = 0.0;

	bool bGod = false;
	double FpsFrom = 0.0;
	uint64 FpsFrame = 0;
};
