// Bir kun: names over doors. The words can be changed in story.txt, part "Места"

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BKSign.generated.h"

class UFont;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

USTRUCT(BlueprintType)
struct FBKSign
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FString Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FVector At = FVector::ZeroVector;

	/** Where the letters look */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	float Yaw = 0.0f;

	/** Height of the letters, cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	float Height = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	float Glow = 5.0f;
};

UCLASS()
class BIRKUN_API ABKSigns : public AActor
{
	GENERATED_BODY()

public:

	ABKSigns();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sign")
	TArray<FBKSign> Signs;

	virtual void Tick(float DeltaSeconds) override;

protected:

	bool Draw(int32 Index);

	UPROPERTY()
	TArray<UStaticMeshComponent*> Boards;

	UPROPERTY()
	TArray<UTextureRenderTarget2D*> Papers;

	UPROPERTY()
	UFont* Font = nullptr;

	int32 Turn = 0;
};
