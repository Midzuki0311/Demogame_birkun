// Bir kun: own rules of the game, the controller, playing together over the network and the texts of the story

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "BKNet.generated.h"

class FSocket;

/** Up to five friends in one city */
UCLASS()
class BIRKUN_API ABKGame : public AGameModeBase
{
	GENERATED_BODY()

public:

	ABKGame();

	static constexpr int32 MaxTeam = 5;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void Logout(AController* Exiting) override;
};

UCLASS()
class BIRKUN_API ABKPlayer : public APlayerController
{
	GENERATED_BODY()

public:

	virtual void BeginPlay() override;
	virtual void ClientReturnToMainMenuWithTextReason_Implementation(const FText& ReturnReason) override;
};

/** A game that was found in the local network */
struct FBKFound
{
	FString Name;
	FString Address;
	int32 Players = 0;
	double Seen = 0.0;
};

/** Shouts about the game to the local network and listens to others */
namespace BKLan
{
	constexpr int32 GamePort = 7777;
	constexpr int32 CallPort = 7788;

	/** The host calls it every tick, the call itself goes out once in a while */
	void Shout(const FString& Name, int32 Players, int32 Port);

	/** The menu calls it while the list is on the screen */
	void Listen();
	void Stop();
	const TArray<FBKFound>& Found();

	/** Addresses of this computer, the ones of a game VPN are marked */
	TArray<FString> Mine();

	/** Why the last connection has failed. Empty when all is well */
	extern FString Trouble;
	void Watch();

	FString CleanName(const FString& Name);
}

/** All texts of the story and names of places live in one file that is easy to edit: Content/Text/story.txt */
namespace BKStory
{
	/** Lines of a part, like "Пролог" */
	const TArray<FString>& Part(const FString& Name);

	/** The new name of a place or a station. The same name when nothing is written about it */
	FString Place(const FString& Known);

	/** One value by its key from the part "Слова" */
	FString Word(const FString& Key, const FString& Otherwise);

	void Reload();
}
