// Bir kun: own rules of the game, playing together, the texts of the story

#include "BKNet.h"

#include "BKCampaign.h"
#include "Camera/PlayerCameraManager.h"
#include "Common/UdpSocketBuilder.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

// ---------------------------------------------------------------- Rules

ABKGame::ABKGame()
{
	DefaultPawnClass = ABKHero::StaticClass();
	PlayerControllerClass = ABKPlayer::StaticClass();
	HUDClass = ABKHUD::StaticClass();
	bUseSeamlessTravel = false;
}

void ABKGame::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (GameSession)
	{
		GameSession->MaxPlayers = MaxTeam;
	}
}

FString ABKGame::InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const FString Out = Super::InitNewPlayer(NewPlayer, UniqueId, Options, Portal);
	const FString Name = BKLan::CleanName(UGameplayStatics::ParseOption(Options, TEXT("Nick")));
	if (NewPlayer && NewPlayer->PlayerState && !Name.IsEmpty())
	{
		NewPlayer->PlayerState->SetPlayerName(Name);
	}
	return Out;
}

AActor* ABKGame::ChoosePlayerStart_Implementation(AController* Player)
{
	// the first free place
	APlayerStart* Any = nullptr;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Any = *It;
		bool bBusy = false;
		for (TActorIterator<ABKHero> Hero(GetWorld()); Hero; ++Hero)
		{
			bBusy |= FVector::Dist(Hero->GetActorLocation(), It->GetActorLocation()) < 90.0f;
		}
		if (!bBusy)
		{
			return *It;
		}
	}
	return Any;
}

void ABKGame::Logout(AController* Exiting)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->Farewell(Exiting ? Cast<ABKHero>(Exiting->GetPawn()) : nullptr);
	}
	Super::Logout(Exiting);
}

void ABKPlayer::ClientReturnToMainMenuWithTextReason_Implementation(const FText& ReturnReason)
{
	BKLan::Trouble = TEXT("Друг закрыл игру");
	Super::ClientReturnToMainMenuWithTextReason_Implementation(ReturnReason);
}

void ABKPlayer::BeginPlay()
{
	Super::BeginPlay();
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -80.0f;
		PlayerCameraManager->ViewPitchMax = 82.0f;
	}
}

// ---------------------------------------------------------------- Local network

namespace BKLan
{
	FString Trouble;

	static FSocket* Mouth = nullptr;
	static FSocket* Ear = nullptr;
	static double NextShout = 0.0;
	static double NextTry = 0.0;
	static TArray<FBKFound> Games;
	static const TCHAR* const Sign = TEXT("BIRKUN2");

	static ISocketSubsystem* Net()
	{
		return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	}

	static TArray<TSharedPtr<FInternetAddr>> Adapters()
	{
		TArray<TSharedPtr<FInternetAddr>> Out;
		if (ISocketSubsystem* System = Net())
		{
			System->GetLocalAdapterAddresses(Out);
		}
		return Out;
	}

	TArray<FString> Mine()
	{
		static TArray<FString> Known;
		static double NextLook = 0.0;
		const double Now = FPlatformTime::Seconds();
		if (Now < NextLook)
		{
			return Known;
		}
		NextLook = Now + 5.0;
		Known.Reset();
		for (const TSharedPtr<FInternetAddr>& It : Adapters())
		{
			uint32 Ip = 0;
			It->GetIp(Ip);
			const FString Text = It->ToString(false);
			if (Text.Contains(TEXT(":")) || (Ip >> 24) == 127 || (Ip >> 16) == 0xA9FE)
			{
				continue;
			}
			Known.Add(Text + ((Ip >> 24) == 26 ? TEXT("   (Radmin VPN)") : TEXT("")));
		}
		return Known;
	}

	FString CleanName(const FString& Name)
	{
		FString Out;
		for (const TCHAR C : Name)
		{
			if (FChar::IsAlnum(C) || C == TEXT('_') || C == TEXT('-') || C == TEXT(' '))
			{
				Out.AppendChar(C == TEXT(' ') ? TEXT('_') : C);
			}
		}
		return Out.IsEmpty() ? FString(TEXT("Player")) : Out.Left(16);
	}

	void Shout(const FString& Name, int32 Players, int32 Port)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now < NextShout)
		{
			return;
		}
		NextShout = Now + 1.5;
		if (!Mouth)
		{
			Mouth = FUdpSocketBuilder(TEXT("BKShout")).AsReusable().WithBroadcast();
		}
		ISocketSubsystem* System = Net();
		if (!Mouth || !System)
		{
			return;
		}
		const FTCHARToUTF8 Text(*FString::Printf(TEXT("%s|%s|%d|%d"), Sign, *Name, Players, Port));
		auto Send = [&](uint32 Ip)
		{
			const TSharedRef<FInternetAddr> To = System->CreateInternetAddr();
			To->SetIp(Ip);
			To->SetPort(CallPort);
			int32 Sent = 0;
			Mouth->SendTo(reinterpret_cast<const uint8*>(Text.Get()), Text.Length(), Sent, *To);
		};
		Send(0xFFFFFFFF);
		for (const TSharedPtr<FInternetAddr>& It : Adapters())
		{
			uint32 Ip = 0;
			It->GetIp(Ip);
			if (Ip != 0 && (Ip >> 24) != 127)
			{
				Send((Ip >> 24) == 26 ? 0x1AFFFFFF : (Ip | 0xFF));
			}
		}
	}

	void Listen()
	{
		const double Now = FPlatformTime::Seconds();
		if (!Ear && Now > NextTry)
		{
			NextTry = Now + 3.0;
			Ear = FUdpSocketBuilder(TEXT("BKListen")).AsNonBlocking().AsReusable().BoundToPort(CallPort);
		}
		if (!Ear || !Net())
		{
			return;
		}
		uint32 Waits = 0;
		while (Ear->HasPendingData(Waits))
		{
			uint8 Data[512];
			int32 Read = 0;
			const TSharedRef<FInternetAddr> From = Net()->CreateInternetAddr();
			if (!Ear->RecvFrom(Data, sizeof(Data) - 1, Read, *From) || Read <= 0)
			{
				break;
			}
			Data[Read] = 0;
			TArray<FString> Parts;
			FString(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Data))).ParseIntoArray(Parts, TEXT("|"), false);
			if (Parts.Num() < 4 || Parts[0] != Sign)
			{
				continue;
			}
			const FString Address = FString::Printf(TEXT("%s:%d"), *From->ToString(false), FCString::Atoi(*Parts[3]));
			const FString Name = CleanName(Parts[1]);
			FBKFound* Known = Games.FindByPredicate([&](const FBKFound& It) { return It.Address == Address || It.Name == Name; });
			if (!Known)
			{
				Known = &Games.AddDefaulted_GetRef();
				Known->Address = Address;
			}
			Known->Name = Name;
			Known->Players = FCString::Atoi(*Parts[2]);
			Known->Seen = Now;
		}
		Games.RemoveAll([Now](const FBKFound& It) { return Now - It.Seen > 6.0; });
		if (Games.Num() > 6)
		{
			Games.SetNum(6);
		}
	}

	void Stop()
	{
		for (FSocket** It : { &Mouth, &Ear })
		{
			if (*It && Net())
			{
				(*It)->Close();
				Net()->DestroySocket(*It);
			}
			*It = nullptr;
		}
		Games.Reset();
	}

	const TArray<FBKFound>& Found()
	{
		return Games;
	}

	void Watch()
	{
		static bool bWatching = false;
		if (bWatching || !GEngine)
		{
			return;
		}
		bWatching = true;
		GEngine->OnNetworkFailure().AddLambda([](UWorld*, UNetDriver*, ENetworkFailure::Type Why, const FString& Text)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: network failure %s: %s"), ENetworkFailure::ToString(Why), *Text);
			switch (Why)
			{
			case ENetworkFailure::ConnectionLost:
			case ENetworkFailure::FailureReceived: Trouble = TEXT("Связь с игрой друга потеряна"); break;
			case ENetworkFailure::ConnectionTimeout: Trouble = TEXT("Друг не отвечает. Проверьте адрес и брандмауэр Windows"); break;
			case ENetworkFailure::PendingConnectionFailure: Trouble = Text.Contains(TEXT("full")) ? TEXT("В игре друга нет свободных мест") : TEXT("Не удалось войти. Проверьте адрес и что у всех одна версия игры"); break;
			case ENetworkFailure::OutdatedClient:
			case ENetworkFailure::OutdatedServer: Trouble = TEXT("У вас и у друга разные версии игры"); break;
			case ENetworkFailure::NetDriverListenFailure: Trouble = TEXT("Не удалось создать игру: порт 7777 занят"); break;
			default: Trouble = TEXT("Сбой сети. Попробуйте ещё раз"); break;
			}
		});
		GEngine->OnTravelFailure().AddLambda([](UWorld*, ETravelFailure::Type Why, const FString& Text)
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: travel failure %s: %s"), ETravelFailure::ToString(Why), *Text);
			Trouble = TEXT("Не удалось войти. Проверьте адрес");
		});
	}
}

// ---------------------------------------------------------------- Texts

namespace BKStory
{
	static TMap<FString, TArray<FString>> Parts;
	static bool bRead = false;

	void Reload()
	{
		bRead = true;
		Parts.Reset();
		TArray<FString> Lines;
		const FString File = FPaths::ProjectContentDir() / TEXT("Text/story.txt");
		if (!FFileHelper::LoadFileToStringArray(Lines, *File))
		{
			UE_LOG(LogTemp, Warning, TEXT("BirKun: no story in %s"), *File);
			return;
		}
		FString Now;
		for (const FString& Raw : Lines)
		{
			const FString Line = Raw.TrimStartAndEnd();
			if (Line.IsEmpty() || Line.StartsWith(TEXT("#")))
			{
				continue;
			}
			if (Line.StartsWith(TEXT("[")) && Line.EndsWith(TEXT("]")))
			{
				Now = Line.Mid(1, Line.Len() - 2).TrimStartAndEnd();
				Parts.FindOrAdd(Now);
				continue;
			}
			Parts.FindOrAdd(Now).Add(Line);
		}
	}

	const TArray<FString>& Part(const FString& Name)
	{
		if (!bRead)
		{
			Reload();
		}
		static const TArray<FString> Nothing;
		const TArray<FString>* Found = Parts.Find(Name);
		return Found ? *Found : Nothing;
	}

	static const TMap<FString, FString>& Pairs(const TCHAR* Name)
	{
		static TMap<FString, TMap<FString, FString>> All;
		if (const TMap<FString, FString>* Known = All.Find(Name))
		{
			return *Known;
		}
		TMap<FString, FString> New;
		for (const FString& Line : Part(Name))
		{
			FString Key, Value;
			if (Line.Split(TEXT("="), &Key, &Value))
			{
				New.Add(Key.TrimStartAndEnd(), Value.TrimStartAndEnd());
			}
		}
		return All.Add(Name, MoveTemp(New));
	}

	FString Place(const FString& Known)
	{
		const FString* Found = Pairs(TEXT("Места")).Find(Known);
		return Found && !Found->IsEmpty() ? *Found : Known;
	}

	FString Word(const FString& Key, const FString& Otherwise)
	{
		const FString* Found = Pairs(TEXT("Слова")).Find(Key);
		return Found && !Found->IsEmpty() ? *Found : Otherwise;
	}
}
