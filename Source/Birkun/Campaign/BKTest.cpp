// Bir kun: walks through the game by a list of commands and takes pictures

#include "BKTest.h"

#include "AIController.h"
#include "BKTale.h"
#include "BKCampaign.h"
#include "BKNet.h"
#include "BKEvening.h"
#include "BKPeople.h"
#include "BKLife.h"
#include "BKRail.h"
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
#include "NavigationPath.h"
#include "NavigationSystem.h"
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
	if (bAuto && Now > NextAuto)
	{
		NextAuto = Now + 0.5;
		Auto();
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

void ABKTest::Auto()
{
	ABKTale* Tale = ABKTale::Get(this);
	ABKHero* Hero = Cast<ABKHero>(UGameplayStatics::GetPlayerPawn(this, 0));
	ABKDirector* Director = ABKDirector::Get(this);
	const FBKTask* T = Tale ? Tale->GetTask() : nullptr;
	if (!T || !Hero || !Director || Tale->bDone || Tale->bOver)
	{
		return;
	}
	auto To = [Hero](const FVector& At) { Hero->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics); };
	const double Now = GetWorld()->GetTimeSeconds();
	switch (T->Kind)
	{
	case EBKTask::Phone:
		Hero->TakePhone(false);
		Hero->TakePhone(true);
		break;
	case EBKTask::Arm:
	{
		ABKPickup* Thing = GetWorld()->SpawnActorDeferred<ABKPickup>(ABKPickup::StaticClass(), Hero->GetActorTransform());
		Thing->Item = EBKItem::Smg;
		Thing->FinishSpawning(Hero->GetActorTransform());
		if (!Thing->UseHere(Hero))
		{
			Thing->Use(Hero);
		}
		break;
	}
	case EBKTask::Call: Hero->ServerCall(T->Who); break;
	case EBKTask::Answer: Hero->ServerAnswer(); break;
	case EBKTask::Talk: case EBKTask::Take: case EBKTask::Use: case EBKTask::Plant:
		for (const TWeakObjectPtr<ABKSpot>& It : Tale->Spots)
		{
			if (It.IsValid() && !It->IsDone())
			{
				if (FVector::Dist(Hero->GetActorLocation(), It->GetUsePoint()) > 250.0)
				{
					To(Tale->Free(It->GetActorLocation(), FVector(34, 34, 84)) + FVector(0, 0, 100));
				}
				It->Use(Hero);
				break;
			}
		}
		break;
	case EBKTask::Kill: case EBKTask::Boss:
		To(Tale->Ground(T->Packs.Num() ? T->Packs[0].At : T->At) + FVector(0, 0, 100));
		for (const TWeakObjectPtr<ABKInfected>& It : Tale->Herds)
		{
			if (It.IsValid() && !It->IsDead())
			{
				It->Wound(4000.0f, FVector(1, 0, 0), true, Hero);
			}
		}
		break;
	case EBKTask::Hold:
	case EBKTask::Go: case EBKTask::Drive: case EBKTask::Ride:
		To(Tale->Ground(T->At) + FVector(0, 0, 100));
		break;
	case EBKTask::Lead:
	{
		FVector Want = T->At;
		for (const TWeakObjectPtr<ABKCivil>& It : Tale->Led)
		{
			if (It.IsValid() && It->GetMood() == 3)
			{
				Want = It->GetActorLocation();
				break;
			}
		}
		const FVector Way = Want - Hero->GetActorLocation();
		if (Way.Size2D() > 250.0)
		{
			// in steps, so that they can keep up
			To(Tale->Ground(Hero->GetActorLocation() + Way.GetSafeNormal2D() * FMath::Min(Way.Size2D(), 900.0) + FVector(0, 0, 40)) + FVector(0, 0, 100));
			NextAuto = FPlatformTime::Seconds() + 1.2;
		}
		break;
	}
	case EBKTask::Convoy:
		if (IsValid(Tale->Wagon))
		{
			To(Tale->Ground(Tale->Wagon->GetActorLocation() - Tale->Wagon->GetActorRightVector() * 420.0) + FVector(0, 0, 100));
		}
		break;
	case EBKTask::Board:
	{
		for (TActorIterator<ABKTrain> It(GetWorld()); It; ++It)
		{
			if (It->GetTrip().Line == 3 && It->IsOpen() && !It->HasInside(Hero->GetActorLocation() - FVector(0, 0, 90)))
			{
				TInlineComponentArray<UStaticMeshComponent*> All(*It);
				double Best = 1.0e12;
				FVector In = FVector::ZeroVector;
				for (const UStaticMeshComponent* Part : All)
				{
					const double Far = FVector::Dist(Part->Bounds.Origin, T->At);
					if (Part->Bounds.BoxExtent.Size() > 800.0 && Far < Best)
					{
						Best = Far;
						In = Part->Bounds.Origin;
					}
				}
				To(FVector(In.X, In.Y, T->At.Z + 20.0));
				UE_LOG(LogTemp, Display, TEXT("BKAuto: into the train at %s inside %d"), *In.ToCompactString(), It->HasInside(Hero->GetActorLocation() - FVector(0, 0, 90)));
				return;
			}
			if (It->GetTrip().Line == 3)
			{
				return;
			}
		}
		if (Now > CalledAt + 20.0)
		{
			CalledAt = Now;
			To(Tale->Ground(T->At) + FVector(0, 0, 100));
			for (TActorIterator<ABKCall> It(GetWorld()); It; ++It)
			{
				if (It->Line == 3 && FVector::Dist(It->GetActorLocation(), T->At) < 20000.0)
				{
					It->Use(Hero);
					UE_LOG(LogTemp, Display, TEXT("BKAuto: train is called"));
					break;
				}
			}
		}
		break;
	}
	default: break;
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
	if (What == TEXT("orbit") && PC && Director)
	{
		// orbit friend yaw distance height fov: a camera that goes with him
		int32 Left = static_cast<int32>(F(1));
		TArray<ACharacter*> Who;
		if (F(1) >= 100.0f && Hero)
		{
			// 100 and more: those who run away, the nearest first
			Left -= 100;
			for (ABKCivil* It : Director->GetCivils())
			{
				if (IsValid(It))
				{
					Who.Add(It);
				}
			}
			const FVector Me = Hero->GetActorLocation();
			Who.Sort([Me](const ACharacter& A, const ACharacter& B) { return FVector::DistSquared(A.GetActorLocation(), Me) < FVector::DistSquared(B.GetActorLocation(), Me); });
		}
		else
		{
			for (ABKFriend* It : Director->GetFriends())
			{
				Who.Add(It);
			}
		}
		for (ACharacter* It : Who)
		{
			if (IsValid(It) && Left-- == 0)
			{
				if (!Camera)
				{
					Camera = GetWorld()->SpawnActor<ACameraActor>();
				}
				Camera->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
				Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
				Camera->GetCameraComponent()->SetFieldOfView(F(5, 50.0f));
				const FVector Eye = It->GetActorLocation() + FRotator(0.0f, It->GetActorRotation().Yaw + F(2), 0.0f).Vector() * F(3, 200.0f) + FVector(0, 0, F(4, 50.0f));
				Camera->SetActorLocationAndRotation(Eye, (It->GetActorLocation() + FVector(0, 0, 45.0f) - Eye).Rotation());
				Camera->AttachToActor(It, FAttachmentTransformRules::KeepWorldTransform);
				PC->SetViewTarget(Camera);
			}
		}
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
	if (What == TEXT("hands") && Director)
	{
		// where the gun is and where every worn part has the right hand
		for (const ABKFriend* It : Director->GetFriends())
		{
			if (!IsValid(It))
			{
				continue;
			}
			FString Line;
			TInlineComponentArray<UMeshComponent*> All(It);
			for (UMeshComponent* Mesh : All)
			{
				if (USkeletalMeshComponent* Skin = Cast<USkeletalMeshComponent>(Mesh))
				{
					Line += FString::Printf(TEXT(" | %s %s lod %d"), *GetNameSafe(Skin->GetSkeletalMeshAsset()), *(Skin->GetBoneLocation(TEXT("hand_r")) - It->GetActorLocation()).ToCompactString(), Skin->GetPredictedLODLevel());
				}
				else
				{
					Line += FString::Printf(TEXT(" | GUN %s %s on %s"), *GetNameSafe(Mesh->GetAttachParent()), *(Mesh->GetComponentLocation() - It->GetActorLocation()).ToCompactString(), *Mesh->GetAttachSocketName().ToString());
				}
			}
			UE_LOG(LogTemp, Display, TEXT("BKHand %s%s"), *It->GetFriendName(), *Line);
		}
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
				New->Setup(static_cast<EBKInfectedType>(static_cast<int32>(F(3))), F(5) < 0.5f);
				if (F(5) > 1.5f)
				{
					New->LieDown();
				}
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
	if (What == TEXT("part") && Director)
	{
		if (ABKEvening* Evening = ABKEvening::Get(this))
		{
			Evening->Jump(static_cast<int32>(F(1, 1.0f)));
		}
		return true;
	}
	if (What == TEXT("task"))
	{
		if (ABKTale* Tale = ABKTale::Get(this))
		{
			Tale->Jump(static_cast<int32>(F(1, 10.0f)));
		}
		return true;
	}
	if (What == TEXT("auto"))
	{
		bAuto = F(1, 1.0f) > 0.0f;
		bGod = bAuto;
		return true;
	}
	if (What == TEXT("phone") && Hero)
	{
		// phone 1 2: takes it out and opens a page
		Hero->TakePhone(F(1) > 0.0f);
		Hero->PhonePage = static_cast<int32>(F(2));
		Hero->PhonePick = static_cast<int32>(F(3));
		Hero->bPhoneFar = F(4) > 0.0f;
		return true;
	}
	if (What == TEXT("call") && Hero && W.Num() > 1)
	{
		if (W[1] == TEXT("-"))
		{
			Hero->ServerAnswer();
		}
		else
		{
			Hero->ServerCall(W[1]);
		}
		return true;
	}
	if (What == TEXT("spots") && Hero)
	{
		// uses everything that is round him
		for (TActorIterator<ABKSpot> It(GetWorld()); It; ++It)
		{
			if (!It->IsDone())
			{
				Hero->SetActorLocation(It->GetActorLocation() - It->GetActorForwardVector() * 130.0 + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
				It->Use(Hero);
				return true;
			}
		}
		return true;
	}
	if (What == TEXT("tale"))
	{
		const ABKTale* Tale = ABKTale::Get(this);
		const FBKTask* Task = Tale ? Tale->GetTask() : nullptr;
		if (Task && Hero)
		{
			int32 Up = 0;
			for (const ABKSoldier* It : Tale->GetTroops())
			{
				Up += IsValid(It) && !It->IsDown();
			}
			UE_LOG(LogTemp, Display, TEXT("BKTale %d.%d '%s' goal '%s' at %s far %.0f spots %d count %d troops %d/%d infected %d caller '%s' hero %s"), Task->Chapter, Task->Number, *Task->Title, *Director->GetObjective(), *Director->ObjectiveLocation.ToCompactString(), FVector::Dist(Director->ObjectiveLocation, Hero->GetActorLocation()), Tale->GetSpots().Num(), Tale->GetCount(), Up, Tale->GetTroops().Num(), Director->GetInfected().Num(), *Tale->GetCaller(), *Hero->GetActorLocation().ToCompactString());
		}
		return true;
	}
	if (What == TEXT("save") && Director && Director->Save)
	{
		Director->Save->Place = static_cast<int32>(F(1, 1.0f));
		Director->Save->Mall = static_cast<int32>(F(2));
		return true;
	}
	if (What == TEXT("nav") && Hero)
	{
		for (int32 k = 0; k < 4; ++k)
		{
			int32 Good = 0;
			for (int32 i = 0; i < 60; ++i)
			{
				Good += BK::OnNav(GetWorld(), FVector(33300.0 + 40.0 * (i % 8), -24000.0 + 190.0 * i, k * 600.0 + 95.0));
			}
			UE_LOG(LogTemp, Display, TEXT("BKTest: nav on floor %d: %d of 60"), k, Good);
		}
		return false;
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
		for (TActorIterator<ABKTrain> It(GetWorld()); It; ++It)
		{
			UE_LOG(LogTemp, Display, TEXT("BKState   train at %s open %d heard %.2f"), *It->GetActorLocation().ToCompactString(), It->IsOpen(), It->GetHeard());
		}
		for (TActorIterator<ABKLift> It(GetWorld()); It; ++It)
		{
			if (Hero && FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation()) < 2000.0)
			{
				const UPrimitiveComponent* On = Hero->GetMovementBase();
				UE_LOG(LogTemp, Display, TEXT("BKState   lift cabin %s mesh %d coll %d base %s"), *It->Cabin->GetComponentLocation().ToCompactString(), It->Cabin->GetStaticMesh() != nullptr, static_cast<int32>(It->Cabin->GetCollisionEnabled()), On ? *On->GetName() : TEXT("-"));
			}
		}
		int32 Dead = 0, Carried = 0;
		for (TActorIterator<ABKInfected> It(GetWorld()); It; ++It)
		{
			Dead += It->IsDead();
			Carried += It->IsDead() && It->GetAttachParentActor() != nullptr;
		}
		UE_LOG(LogTemp, Display, TEXT("BKState   civils %d bodies %d carried %d high %.2f"), Director->GetCivils().Num(), Dead, Carried, Hero ? Hero->GetHigh() : 0.0f);
		for (const ABKFriend* It : Director->GetFriends())
		{
			if (IsValid(It))
			{
				UE_LOG(LogTemp, Display, TEXT("BKState   friend %s at %s hp %.2f down %d rides %d"), *It->GetFriendName(), *It->GetActorLocation().ToCompactString(), It->GetHPPercent(), It->IsDown(), It->IsRiding());
				const AAIController* AI = Cast<AAIController>(It->GetController());
				const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
				FString Path = TEXT("-");
				if (Nav && Hero)
				{
					UNavigationPath* Way = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), It->GetActorLocation(), Hero->GetActorLocation());
					Path = Way ? FString::Printf(TEXT("valid %d partial %d points %d length %.0f"), Way->IsValid(), Way->IsPartial(), Way->PathPoints.Num(), Way->GetPathLength()) : TEXT("none");
				}
				UE_LOG(LogTemp, Display, TEXT("BKState     mode %d speed %.0f ai %d move %d nav %d hero nav %d path %s"), static_cast<int32>(It->GetCharacterMovement()->MovementMode), It->GetVelocity().Size2D(), AI != nullptr, AI ? static_cast<int32>(AI->GetMoveStatus()) : -1,
					BK::OnNav(GetWorld(), It->GetActorLocation()), Hero && BK::OnNav(GetWorld(), Hero->GetActorLocation()), *Path);
			}
		}
		return false;
	}
	UE_LOG(LogTemp, Warning, TEXT("BKTest: unknown command %s"), *What);
	return false;
}
