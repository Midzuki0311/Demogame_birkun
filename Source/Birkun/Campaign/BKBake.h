// Bir kun: writes the walk of the infected point by point, to make the far crowd of it. Works only in the editor

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BKBake.generated.h"

UCLASS()
class BIRKUN_API UBKBake : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category="Birkun")
	static FString BakeCrowd(const FString& File, const TArray<int32>& Seeds, int32 WalkFrames, int32 RunFrames);
};
