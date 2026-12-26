// Bir kun: walks through the game by a list of commands and takes pictures

#include "BKTest.h"

#include "BKCampaign.h"
#include "BKNet.h"
#include "BKPeople.h"
#include "BKRide.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HighResScreenshot.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	TArray<FString> GSteps;
	int32 GStep = -1;		// goes on after the level is opened again
}

ABKTest::ABKTest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ABKTest::Start(UWorld* World)
{
#if !UE_BUILD_SHIPPING
	FString File;
	if (World && World->IsGameWorld() && FParse::Value(FCommandLine::Get(), TEXT("bktest="), File))
	{
		if (GStep < 0)
		{
			FFileHelper::LoadFileToStringArray(GSteps, *File);
			GStep = 0;
		}
		World->SpawnActor<ABKTest>();
	}
#endif
}

void ABKTest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = FPlatformTime::Seconds();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	for (int32 i = Pressed.Num() - 1; i >= 0; --i)
	{
		if (Now >= Pressed[i].Until && PC)
		{
			PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Pressed[i].Key, IE_Released, 0));
			Pressed.RemoveAt(i);
		}
	}
	if (bGod)
	{
		// On the host this keeps everybody alive, on a client only the own hero listens
		for (TActorIterator<ABKHero> It(GetWorld()); It; ++It)
		{
			It->Heal(1000.0f);
		}
	}
	while (GSteps.IsValidIndex(GStep) && FPlatformTime::Seconds() >= WaitUntil)
	{
		const FString Line = GSteps[GStep++].TrimStartAndEnd();
		TArray<FString> W;
		Line.ParseIntoArrayWS(W);
		if (W.Num() == 0 || W[0].StartsWith(TEXT("#")))
		{
			continue;
		}
		UE_LOG(LogTemp, Display, TEXT("BKTest: %s"), *Line);
		if (Do(W))
		{
			break;
		}
	}
}

/** True when the next command has to wait for the next frame */
bool ABKTest::Do(const TArray<FString>& W)
{
	const auto F = [&W](int32 i, float Default = 0.0f) { return W.IsValidIndex(i) ? FCString::Atof(*W[i]) : Default; };
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ABKHero* Hero = Cast<ABKHero>(UGameplayStatics::GetPlayerPawn(this, 0));
	ABKDirector* Director = ABKDirector::Get(this);
	const FString& What = W[0];
	if (What == TEXT("wait"))
	{
		WaitUntil = FPlatformTime::Seconds() + F(1, 1.0f);
		return true;
	}
	if (What == TEXT("quit"))
	{
		FPlatformMisc::RequestExit(false);
		return true;
	}
	if (What == TEXT("fps"))
	{
		// average over some seconds
		if (FpsFrom <= 0.0)
		{
			FpsFrom = FPlatformTime::Seconds();
			FpsFrame = GFrameCounter;
			WaitUntil = FpsFrom + 4.0;
			--GStep;
			return true;
		}
		UE_LOG(LogTemp, Display, TEXT("BKTest: FPS %s = %.1f"), W.IsValidIndex(1) ? *W[1] : TEXT(""), (GFrameCounter - FpsFrame) / (FPlatformTime::Seconds() - FpsFrom));
		FpsFrom = 0.0;
		return true;
	}
	if ((What == TEXT("hide") || What == TEXT("show")) && W.Num() > 1)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
#if WITH_EDITOR
			if (It->GetActorLabel().StartsWith(W[1]) || It->GetClass()->GetName().Contains(W[1]))
#else
			if (It->GetName().StartsWith(W[1]) || It->GetClass()->GetName().Contains(W[1]))
#endif
			{
				It->SetActorHiddenInGame(What == TEXT("hide"));
			}
		}
		return true;
	}
	if (What == TEXT("shot"))
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("D:/Birkun/Tools/v10/shots/%s.png"), W.IsValidIndex(1) ? *W[1] : TEXT("shot")), true, false);
		WaitUntil = FPlatformTime::Seconds() + 0.6;
		return true;
	}
	if (What == TEXT("cmd") && PC)
	{
		FString All;
		for (int32 i = 1; i < W.Num(); ++i)
		{
			All += W[i] + TEXT(" ");
		}
		PC->ConsoleCommand(All, true);
		return false;
	}
	if (What == TEXT("key") && PC && W.Num() > 1)
	{
		const FKey Key(*W[1]);
		PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Key, IE_Pressed, 0));
		Pressed.Add({ Key, FPlatformTime::Seconds() + F(2, 0.12f) });
		return true;
	}
	if (What == TEXT("at") && Hero && PC)
	{
		Hero->SetActorLocation(FVector(F(1), F(2), F(3)), false, nullptr, ETeleportType::TeleportPhysics);
		PC->SetControlRotation(FRotator(F(4), F(5), 0.0f));
		return true;
	}
	if (What == TEXT("look") && PC)
	{
		PC->SetControlRotation(FRotator(F(1), F(2), 0.0f));
		return true;
	}
	if (What == TEXT("cam") && PC)
	{
		if (!Camera)
		{
			Camera = GetWorld()->SpawnActor<ACameraActor>();
		}
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Camera->GetCameraComponent()->SetFieldOfView(F(6, 70.0f));
		Camera->SetActorLocationAndRotation(FVector(F(1), F(2), F(3)), FRotator(F(4), F(5), 0.0f));
		PC->SetViewTarget(Camera);
		return true;
	}
	if (What == TEXT("eyes") && PC && Hero)
	{
		PC->SetViewTarget(Hero);
		return true;
	}
	if (What == TEXT("god"))
	{
		bGod = true;
		return false;
	}
	if (What == TEXT("dilate"))
	{
		UGameplayStatics::SetGlobalTimeDilation(this, F(1, 1.0f));
		return false;
	}
	if (What == TEXT("screen") && Director)
	{
		Director->Open(static_cast<EBKScreen>(static_cast<int32>(F(1))));
		return true;
	}
	if (What == TEXT("act") && Director)
	{
		Director->Act(static_cast<int32>(F(1)));
		return true;
	}
	if (What == TEXT("note") && Director)
	{
		Director->ReadNote(static_cast<int32>(F(1)));
		return true;
	}
	if (What == TEXT("mob") && Hero && Director)
	{
		// a row of the infected in front of the eyes: mob count distance type
		const FRotator Flat(0.0f, Hero->GetControlRotation().Yaw, 0.0f);
		const int32 Num = static_cast<int32>(F(1, 4.0f));
		for (int32 i = 0; i < Num; ++i)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Spot = Hero->GetActorLocation() + Flat.RotateVector(FVector(F(2, 300.0f), (i - (Num - 1) * 0.5f) * 95.0f, 0.0f));
			if (ABKInfected* New = GetWorld()->SpawnActor<ABKInfected>(Spot, FRotator(0.0f, Flat.Yaw + 180.0f, 0.0f), Params))
			{
				New->Setup(static_cast<EBKInfectedType>(static_cast<int32>(F(3))), true);
				New->Stun(F(4, 60.0f));
			}
		}
		return true;
	}
	if (What == TEXT("friends") && Hero && Director)
	{
		const FRotator Flat(0.0f, Hero->GetControlRotation().Yaw, 0.0f);
		int32 i = 0;
		for (ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				It->SetActorLocationAndRotation(Hero->GetActorLocation() + Flat.RotateVector(FVector(F(1, 250.0f), (i++ - 1.5f) * 85.0f, 0.0f)), FRotator(0.0f, Flat.Yaw + 180.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
		return true;
	}
	if (What == TEXT("take") && Hero)
	{
		ABKPickup* Thing = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Hero->GetActorTransform());
		Thing->Item = static_cast<EBKItem>(static_cast<int32>(F(1)));
		Thing->FinishSpawning(Hero->GetActorTransform());
		if (!Thing->UseHere(Hero))
		{
			Thing->Use(Hero);
		}
		return true;
	}
	if (What == TEXT("drop") && Hero)
	{
		const FRotator Flat(0.0f, Hero->GetControlRotation().Yaw, 0.0f);
		const int32 Num = static_cast<int32>(F(1, 10.0f));
		for (int32 i = 0; i < Num; ++i)
		{
			const FTransform Spot(FRotator(0.0f, i * 47.0f, 0.0f), Hero->GetActorLocation() + Flat.RotateVector(FVector(150.0f + 70.0f * (i / 5), (i % 5 - 2) * 75.0f, 10.0f)));
			ABKPickup* Thing = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Spot);
			Thing->Item = static_cast<EBKItem>(i);
			Thing->FinishSpawning(Spot);
		}
		return true;
	}
	if (What == TEXT("die") && Director)
	{
		TArray<ABKInfected*> All;
		for (TActorIterator<ABKInfected> It(GetWorld()); It; ++It)
		{
			All.Add(*It);
		}
		for (ABKInfected* It : All)
		{
			It->Wound(1000.0f, FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f), false, Hero);
		}
		return true;
	}
	if (What == TEXT("hurt") && Hero)
	{
		UGameplayStatics::ApplyDamage(Hero, F(1, 1000.0f), nullptr, nullptr, nullptr);
		return true;
	}
	if ((What == TEXT("near") || What == TEXT("where")) && Hero && PC && W.Num() > 1)
	{
		// near car|note|corpse|metro|pickup [number] [distance]
		int32 Skip = static_cast<int32>(F(2));
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->GetClass()->GetName().Contains(W[1]) && Skip-- == 0)
			{
				const FVector Spot = It->GetActorLocation();
				const FVector From = Spot + FRotator(0.0f, F(4, 200.0f), 0.0f).Vector() * F(3, 250.0f) + FVector(0, 0, 100);
				if (What == TEXT("near"))
				{
					Hero->SetActorLocation(From, false, nullptr, ETeleportType::TeleportPhysics);
					PC->SetControlRotation(UKismetMathLibrary::FindLookAtRotation(From + FVector(0, 0, 64), Spot));
				}
				UE_LOG(LogTemp, Display, TEXT("BKTest: %s at %s"), *It->GetName(), *Spot.ToString());
				break;
			}
		}
		return true;
	}
	if (What == TEXT("goal") && Hero && Director)
	{
		Hero->SetActorLocation(Director->ObjectiveLocation + FVector(F(1), F(2), 110), false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}
	if (What == TEXT("host") && Director)
	{
		Director->Host(F(1) > 0.0f);
		return true;
	}
	if (What == TEXT("join") && Director && W.Num() > 1)
	{
		Director->Join(W[1]);
		return true;
	}
	if (What == TEXT("menu") && Director)
	{
		Director->ToMenu();
		return true;
	}
	if (What == TEXT("state") && Director)
	{
		UE_LOG(LogTemp, Display, TEXT("BKState %s: mode %d screen %d heroes %d friends %d infected %d kills %d goal '%s' finale %d left %d trouble '%s' games %d broken %d"), W.IsValidIndex(1) ? *W[1] : TEXT(""), static_cast<int32>(GetNetMode()), static_cast<int32>(Director->Screen), Director->GetHeroes().Num(), Director->GetFriends().Num(), Director->GetInfected().Num(), Director->Kills, *Director->GetObjective(), Director->bFinale ? 1 : 0, Director->Countdown, *BKLan::Trouble, BKLan::Found().Num(), ABKBreak::Get(this) ? ABKBreak::Get(this)->Count() : -1);
		for (const ABKHero* It : Director->GetHeroes())
		{
			if (IsValid(It))
			{
				UE_LOG(LogTemp, Display, TEXT("BKState   hero %s person %d mine %d at %s hp %.2f up %d down %d dead %d item '%s' car %s seat %d away %d mode %d"), *It->GetNick(), It->GetPerson(), It->IsLocallyControlled() ? 1 : 0, *It->GetActorLocation().ToCompactString(), It->GetHPPercent(), It->IsUp(), It->IsDown(), It->IsDead(), *It->GetHeldName(), It->GetCar() ? *It->GetCar()->GetName() : TEXT("-"), It->GetSeat(), It->IsBusy(), static_cast<int32>(It->GetCharacterMovement()->MovementMode));
			}
		}
		for (const ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				UE_LOG(LogTemp, Display, TEXT("BKState   friend %s at %s hp %.2f down %d rides %d"), *It->GetFriendName(), *It->GetActorLocation().ToCompactString(), It->GetHPPercent(), It->IsDown(), It->IsRiding());
			}
		}
		return false;
	}
	UE_LOG(LogTemp, Warning, TEXT("BKTest: unknown command %s"), *What);
	return false;
}
