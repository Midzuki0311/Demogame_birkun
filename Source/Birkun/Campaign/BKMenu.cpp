// Bir kun: menu, prologue, notes of the doctor, ending and settings

#include "BKCampaign.h"

#include "Components/PointLightComponent.h"

#include "AudioDevice.h"
#include "BKLife.h"
#include "BKNet.h"
#include "BKTale.h"
#include "BKRide.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"

static TAutoConsoleVariable<int32> CVarMenu(TEXT("bk.Menu"), 1, TEXT("1: the game begins with the menu"));

namespace
{
	/** What to do after the level is loaded again */
	enum class EStart : uint8 { Menu, New, Continue, Tour, Net };
	EStart GStart = EStart::Menu;

	const FLinearColor Paper(0.95f, 0.95f, 0.92f), Dim(0.60f, 0.61f, 0.60f), Blood(0.78f, 0.06f, 0.04f), Warm(1.0f, 0.80f, 0.45f);

	/** Notes of the doctor: "title | text" in the file of the story */
	FString PageTitle(int32 Page, bool bTitle)
	{
		const TArray<FString>& All = BKStory::Part(TEXT("Листы"));
		FString Title, Text;
		if (!All.IsValidIndex(Page) || !All[Page].Split(TEXT("|"), &Title, &Text))
		{
			return FString();
		}
		return (bTitle ? Title : Text).TrimStartAndEnd();
	}
	int32 PageCount()
	{
		return FMath::Clamp(BKStory::Part(TEXT("Листы")).Num(), 1, 30);
	}

	/** Where the saved game stands */
	FString Where(const UBKSave* Save)
	{
		const TArray<FBKTask>& All = FBKTask::All();
		const int32 Id = Save->Step > 0 ? Save->Step : Save->Mall > 0 ? FMath::Clamp(Save->Mall, 1, 7) - 1 : 0;
		return All.IsValidIndex(Id) ? FString::Printf(TEXT("Глава %d.%d  %s"), All[Id].Chapter, All[Id].Number, *All[Id].Title) : FString(TEXT("Сити Молл"));
	}

	const TCHAR* const Levels[4] = { TEXT("Низко"), TEXT("Средне"), TEXT("Высоко"), TEXT("Кино") };
}

UBKSave* UBKSave::Read()
{
	UBKSave* Save = Cast<UBKSave>(UGameplayStatics::LoadGameFromSlot(TEXT("BirKun"), 0));
	return Save ? Save : Cast<UBKSave>(UGameplayStatics::CreateSaveGameObject(UBKSave::StaticClass()));
}

void UBKSave::Write()
{
	UGameplayStatics::SaveGameToSlot(this, TEXT("BirKun"), 0);
}

// ---------------------------------------------------------------- Note

ABKNote::ABKNote()
{
	Sheet = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sheet"));
	RootComponent = Sheet;
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// a faint light, so that the page is not lost among the litter
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Sheet);
	Glow->SetUsingAbsoluteScale(true);
	Glow->SetUsingAbsoluteRotation(true);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(3.5f);
	Glow->SetAttenuationRadius(320.0f);
	Glow->SetLightColor(FLinearColor(1.0f, 0.86f, 0.62f));
	Glow->SetCastShadows(false);
}

void ABKNote::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Glow->SetWorldLocation(GetActorLocation() + FVector(0, 0, 55));
	if (!Sheet->GetStaticMesh())
	{
		Sheet->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Sheet->SetRelativeScale3D(FVector(0.21f, 0.297f, 0.002f));
		if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Fx/M_NotePaper.M_NotePaper"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			Sheet->SetMaterial(0, Skin);
		}
	}
}

FString ABKNote::GetPrompt(const ABKHero* Hero) const
{
	return TEXT("[E] Прочитать записку");
}

bool ABKNote::UseHere(ABKHero* Hero)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->ReadNote(FMath::Clamp(Page, 0, PageCount() - 1));
	}
	return true;
}

// ---------------------------------------------------------------- Director: screens

void ABKDirector::ApplySettings()
{
	if (!Save || !GEngine)
	{
		return;
	}
	static const int32 Main[4] = { 1, 2, 2, 3 };
	static const int32 Rest[4] = { 1, 2, 3, 3 };
	// What costs memory rather than frame time stays high even on "low": sharp textures, far view, trees
	static const int32 Far[4] = { 2, 3, 3, 3 };
	static const int32 Scale[4] = { 56, 62, 70, 85 };
	const int32 Q = FMath::Clamp(Save->Quality, 0, 3);
	for (const TCHAR* Name : { TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.EffectsQuality") })
	{
		GEngine->Exec(GetWorld(), *FString::Printf(TEXT("%s %d"), Name, Main[Q]));
	}
	for (const TCHAR* Name : { TEXT("sg.PostProcessQuality"), TEXT("sg.AntiAliasingQuality"), TEXT("sg.ShadingQuality") })
	{
		GEngine->Exec(GetWorld(), *FString::Printf(TEXT("%s %d"), Name, Rest[Q]));
	}
	for (const TCHAR* Name : { TEXT("sg.TextureQuality"), TEXT("sg.ViewDistanceQuality"), TEXT("sg.FoliageQuality") })
	{
		GEngine->Exec(GetWorld(), *FString::Printf(TEXT("%s %d"), Name, Far[Q]));
	}
	GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.ScreenPercentage %d"), Scale[Q]));
	// The NVIDIA plugin is optional: without it, or on another card, the engine keeps its own upscaler
	if (IConsoleVariable* Dlss = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable")))
	{
		Dlss->Set(Save->bDlss ? 1 : 0, ECVF_SetByGameSetting);
	}
	if (FAudioDevice* Audio = GetWorld()->GetAudioDeviceRaw())
	{
		Audio->SetTransientPrimaryVolume(FMath::Clamp(Save->Volume, 0, 10) * 0.1f);
	}
	if (!GIsEditor)
	{
		if (UGameUserSettings* User = GEngine->GetGameUserSettings())
		{
			const EWindowMode::Type Want = Save->bWindow ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen;
			if (User->GetFullscreenMode() != Want)
			{
				User->SetFullscreenMode(Want);
				User->SetScreenResolution(Save->bWindow ? FIntPoint(1600, 900) : User->GetDesktopResolution());
				User->ApplyResolutionSettings(false);
			}
		}
	}
}

void ABKDirector::ShowCursor(bool bShow) const
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = bShow;
		if (bShow)
		{
			FInputModeGameAndUI Mode;
			Mode.SetHideCursorDuringCapture(false);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
		}
		else
		{
			PC->SetInputMode(FInputModeGameOnly());
		}
	}
}

void ABKDirector::Open(EBKScreen New)
{
	const bool bFreeze = !IsShared() && (New == EBKScreen::Pause || New == EBKScreen::Note || ((New == EBKScreen::Settings || New == EBKScreen::Help) && Back == EBKScreen::Pause));
	Screen = New;
	Typing = 0;
	if (New != EBKScreen::Net)
	{
		BKLan::Stop();
	}
	Pick = 0;
	Slide = 0;
	ScreenAt = GetWorld()->GetRealTimeSeconds();
	if (!IsShared())
	{
		UGameplayStatics::SetGamePaused(this, bFreeze);
	}
	ShowCursor(New == EBKScreen::Main || New == EBKScreen::Pause || New == EBKScreen::Settings || New == EBKScreen::Help || New == EBKScreen::Net || New == EBKScreen::Wait || New == EBKScreen::Chapters);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (New == EBKScreen::Main || New == EBKScreen::Net || New == EBKScreen::Wait)
	{
		if (!Eye)
		{
			Eye = GetWorld()->SpawnActor<ACameraActor>(MenuView.GetLocation(), MenuView.Rotator());
			Eye->GetCameraComponent()->SetFieldOfView(62.0f);
			Eye->GetCameraComponent()->SetConstraintAspectRatio(false);
		}
		if (PC)
		{
			PC->SetViewTarget(Eye);
		}
		if (!Music)
		{
			if (USoundBase* Theme = LoadObject<USoundBase>(nullptr, TEXT("/Game/Birkun/Sound/S_Theme.S_Theme"), nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				Music = UGameplayStatics::SpawnSound2D(this, Theme, 0.8f, 1.0f, 0.0f, nullptr, false, false);
			}
		}
	}
	else if (New == EBKScreen::None)
	{
		if (PC && Hero.IsValid() && PC->GetViewTarget() == Eye)
		{
			PC->SetViewTarget(Hero.Get());
		}
		if (Music)
		{
			Music->FadeOut(2.5f, 0.0f);
			Music = nullptr;
		}
	}
}

void ABKDirector::Boot()
{
	Save = UBKSave::Read();
	if (Save->Nick.IsEmpty() || Save->Nick == BKLan::CleanName(FPlatformProcess::UserName(false)))
	{
		Save->Nick = TEXT("Player");
	}
	if (Save->Step == 0 && (Save->Mall >= 99 || Save->Place > 1))
	{
		Save->Step = FBKTask::Mall;		// a game of the older version: from the exit of the mall
	}
	Save->Best = FMath::Max(Save->Best, Save->Step);
	ApplySettings();
	if (GetNetMode() == NM_Client)
	{
		// came to a friend: the story first, everybody can skip it
		GStart = EStart::Net;		// when the connection is lost, this screen tells why
		Open(EBKScreen::Intro);
		return;
	}
	const EStart How = CVarMenu.GetValueOnGameThread() > 0 ? GStart : EStart::Continue;
	GStart = EStart::Menu;
	switch (How)
	{
	case EStart::Menu: Open(EBKScreen::Main); break;
	case EStart::New: Begin(false); break;
	case EStart::Continue: Open(EBKScreen::None); Resume(); break;
	case EStart::Tour: Open(EBKScreen::None); bTour = true; break;
	case EStart::Net: Open(EBKScreen::Net); break;
	}
}

/** The game from the very beginning */
void ABKDirector::Begin(bool bSkip)
{
	Save->Place = 1;
	Save->Pages = 0;
	Save->Mall = 0;
	Save->Step = 0;
	Save->Write();
	Open(bSkip ? EBKScreen::None : EBKScreen::Intro);
}

/** From the last shelter */
void ABKDirector::Resume()
{
	NextCheckpoint = FMath::Clamp(Save->Place, 1, FMath::Max(1, Checkpoints.Num() - 1));
	if (NextCheckpoint > 1 && HasAuthority())
	{
		for (ABKHero* It : Heroes)
		{
			if (IsValid(It) && It->GetPerson() >= 0)
			{
				It->Place(Checkpoints[NextCheckpoint - 1] + FVector(0, 0, 110), It->GetActorRotation().Yaw);
			}
		}
	}
}

/** Opens the city for friends */
void ABKDirector::Host(bool bFromShelter)
{
	Save->Write();
	BKLan::Trouble.Reset();
	GStart = bFromShelter ? EStart::Continue : EStart::New;
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, FString::Printf(TEXT("listen?Nick=%s"), *BKLan::CleanName(Save->Nick)));
}

void ABKDirector::Join(const FString& Address)
{
	const FString Clean = Address.TrimStartAndEnd();
	if (Clean.IsEmpty())
	{
		BKLan::Trouble = TEXT("Напишите адрес друга");
		return;
	}
	Save->Address = Clean;
	Save->Write();
	BKLan::Trouble.Reset();
	Open(EBKScreen::Wait);
	GStart = EStart::Net;		// when it does not work, the same screen comes back
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->ClientTravel(FString::Printf(TEXT("%s?Nick=%s"), *Clean, *BKLan::CleanName(Save->Nick)), TRAVEL_Absolute);
	}
}

void ABKDirector::ToMenu()
{
	GStart = EStart::Menu;
	UGameplayStatics::SetGamePaused(this, false);
	const FName Level(*UGameplayStatics::GetCurrentLevelName(this));
	UGameplayStatics::OpenLevel(this, Level, true, TEXT("closed"));
}

void ABKDirector::ReadNote(int32 Page)
{
	Save->Pages |= 1 << Page;
	Save->Write();
	NotePage = Page;
	Open(EBKScreen::Note);
}

int32 ABKDirector::CountPages() const
{
	return Save ? FMath::CountBits64(static_cast<uint64>(Save->Pages)) : 0;
}

/** Talks live in the file of the story, every line is "who: what" */
void ABKDirector::TalkAt(int32 Place)
{
	const int32 Last = Checkpoints.Num() - 1;
	Speak(Place >= 100 ? FString::Printf(TEXT("Разговор ворота %d"), Place - 99) : Place >= Last ? FString(TEXT("Разговор метро")) : FString::Printf(TEXT("Разговор %d"), FMath::Max(0, Place)));
}

void ABKDirector::Speak(const FString& Name)
{
	for (const FString& Line : BKStory::Part(Name))
	{
		FString Who, Text;
		if (Line.Split(TEXT(":"), &Who, &Text))
		{
			MulticastTalk(Who.TrimStartAndEnd(), Text.TrimStartAndEnd());
		}
	}
}

void ABKDirector::Act(int32 Item)
{
	BKAsset::Play2D(this, TEXT("Dry"), 0.5f, 1.2f);
	if (Screen == EBKScreen::Main)
	{
		switch (Item)
		{
		case 0: Open(EBKScreen::None); Resume(); break;
		case 1: Begin(false); break;
		case 2: Open(EBKScreen::Chapters); break;
		case 3: Open(EBKScreen::Net); break;
		case 4: Back = EBKScreen::Main; Open(EBKScreen::Settings); break;
		case 5: Back = EBKScreen::Main; Open(EBKScreen::Help); break;
		default: UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false); break;
		}
		return;
	}
	if (Screen == EBKScreen::Pause)
	{
		switch (Item)
		{
		case 0: Open(EBKScreen::None); break;
		case 1:
			Open(EBKScreen::None);
			if (HasAuthority())
			{
				TeamReturn();
			}
			else if (Hero.IsValid())
			{
				Hero->Tell(TEXT("Вернуть всех может только тот, кто создал игру"));
			}
			break;
		case 2: Back = EBKScreen::Pause; Open(EBKScreen::Settings); break;
		case 3: Back = EBKScreen::Pause; Open(EBKScreen::Help); break;
		case 4: ToMenu(); break;
		default: UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false); break;
		}
	}
}

// ---------------------------------------------------------------- HUD: screens

float ABKHUD::Block(const FString& InText, float X, float Y, float Width, int32 Size, const FLinearColor& Color, bool bCenter)
{
	TArray<FString> Words;
	InText.ParseIntoArrayWS(Words);
	FString Line;
	const float Row = Canvas->SizeY / 1080.0f * Size * 1.62f;
	for (int32 i = 0; i <= Words.Num(); ++i)
	{
		const FString Next = i < Words.Num() ? (Line.IsEmpty() ? Words[i] : Line + TEXT(" ") + Words[i]) : FString();
		if (i == Words.Num() || WidthOf(Next, Size) > Width)
		{
			Text(Line, X, Y, Size, Color, bCenter, false);
			Y += Row;
			Line = i < Words.Num() ? Words[i] : FString();
		}
		else
		{
			Line = Next;
		}
	}
	return Y;
}

float ABKHUD::WidthOf(const FString& InText, int32 Size)
{
	Text(FString(), -100.0f, -100.0f, Size, FLinearColor::Transparent);	// loads the font
	return Font ? FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, FontOf(Size, false)).X : 0.0f;
}

int32 ABKHUD::Menu(ABKDirector* Director, const TArray<FString>& Items, float X, float Y, float Step, int32 Size, int32 Skip)
{
	APlayerController* PC = GetOwningPlayerController();
	const float S = Canvas->SizeY / 1080.0f;
	auto Move = [&](int32 Way)
	{
		do
		{
			Director->Pick = (Director->Pick + Way + Items.Num()) % Items.Num();
		}
		while (Director->Pick == Skip);
	};
	if (Director->Pick == Skip)
	{
		Move(1);
	}
	if (PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::S)) { Move(1); }
	if (PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::W)) { Move(-1); }
	float MX = 0.0f, MY = 0.0f;
	const bool bMouse = PC->GetMousePosition(MX, MY);
	int32 Over = INDEX_NONE;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const float Row = Y + i * Step * S;
		if (bMouse && i != Skip && MX > X - 30 * S && MX < X + 620 * S && MY > Row - 8 * S && MY < Row + (Step - 10) * S)
		{
			Over = i;
			if (FVector2D::DistSquared(FVector2D(MX, MY), LastMouse) > 1.0f)
			{
				Director->Pick = i;
			}
		}
		const bool bNow = Director->Pick == i;
		if (bNow)
		{
			DrawRect(Blood, X - 26 * S, Row + 2 * S, 5 * S, Size * 1.4f * S);
		}
		Text(Items[i], X + (bNow ? 8 * S : 0.0f), Row, Size, i == Skip ? FLinearColor(0.35f, 0.35f, 0.35f) : bNow ? Paper : Dim, false, bNow);
	}
	LastMouse = FVector2D(MX, MY);
	if (GetWorld()->GetRealTimeSeconds() - Director->ScreenAt < 0.25f)
	{
		return INDEX_NONE;
	}
	if (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::E))
	{
		return Director->Pick;
	}
	return Over != INDEX_NONE && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) ? Over : INDEX_NONE;
}

bool ABKHUD::DrawScreen(ABKDirector* Director)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return false;
	}
	const float W = Canvas->SizeX, H = Canvas->SizeY, S = H / 1080.0f;
	const float Age = static_cast<float>(GetWorld()->GetRealTimeSeconds() - Director->ScreenAt);
	const bool bBackKey = PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::P);
	const bool bOld = Age > 0.25f;

	switch (Director->Screen)
	{
	case EBKScreen::None:
		if (bBackKey && !Director->bVictory && !(Director->GetHero() && Director->GetHero()->IsInMetro()))
		{
			Director->Open(EBKScreen::Pause);
		}
		return false;

	case EBKScreen::Main:
	{
		// the camera drifts over the empty street
		if (Director->Eye)
		{
			const FVector Side = Director->MenuView.GetRotation().GetRightVector();
			Director->Eye->SetActorLocation(Director->MenuView.GetLocation() + Side * FMath::Sin(Age * 0.045f) * 420.0f + FVector(0, 0, FMath::Sin(Age * 0.11f) * 14.0f));
		}
		for (int32 i = 0; i < 24; ++i)
		{
			DrawRect(FLinearColor(0, 0, 0, 0.055f), 0, 0, W * (0.24f + i * 0.018f), H);
		}
		Text(BKStory::Word(TEXT("Название"), TEXT("БИР КУН")), 110 * S, 150 * S, 76, Paper);
		DrawRect(Blood, 114 * S, 286 * S, 330 * S, 4 * S);
		Text(BKStory::Word(TEXT("Подпись"), TEXT("Один день, который всё изменил")), 114 * S, 302 * S, 15, Dim, false, false);
		const bool bSaved = Director->Save && (Director->Save->Step > 0 || Director->Save->Mall > 0);
		const int32 Done = Menu(Director, { TEXT("Продолжить"), TEXT("Новая игра"), TEXT("Главы"), TEXT("Играть с друзьями"), TEXT("Настройки"), TEXT("Управление"), TEXT("Выход") }, 122 * S, 420 * S, 62, 25, bSaved ? -1 : 0);
		if (bSaved)
		{
			Text(FString::Printf(TEXT("%s.  Записи доктора: %d из %d"), *Where(Director->Save), Director->CountPages(), PageCount()), 122 * S, 386 * S, 12, Warm, false, false);
		}
		Text(TEXT("Версия 0.6.  План города: © OpenStreetMap contributors (ODbL).  Car Concept: © Darmstadt Graphics Group (CC BY 4.0).  Звуки: thanvannispen, creativeheroes, jwoo4life, ripple182 (CC BY 3.0)"), 114 * S, H - 60 * S, 11, Dim, false, false);
		if (!BKLan::Trouble.IsEmpty())
		{
			Text(BKLan::Trouble, 122 * S, H - 120 * S, 16, FLinearColor(1.0f, 0.4f, 0.3f), false, false);
		}
		if (Done != INDEX_NONE)
		{
			Director->Act(Done);
		}
		return true;
	}

	case EBKScreen::Net:
		DrawNet(Director, bBackKey && bOld);
		return true;

	case EBKScreen::Wait:
		DrawRect(FLinearColor(0, 0, 0, 0.75f), 0, 0, W, H);
		Text(TEXT("Подключаюсь к игре друга"), W * 0.5f, H * 0.44f, 28, Paper, true);
		Text(TEXT("Город загружается, это может занять минуту.  Esc: отмена"), W * 0.5f, H * 0.44f + 54 * S, 14, Dim, true, false);
		if ((bBackKey && bOld) || Age > 90.0f || !BKLan::Trouble.IsEmpty())
		{
			if (Age > 90.0f && BKLan::Trouble.IsEmpty())
			{
				BKLan::Trouble = TEXT("Друг не отвечает. Проверьте адрес и брандмауэр Windows");
			}
			GEngine->CancelAllPending();
			Director->Open(EBKScreen::Net);
		}
		return true;

	case EBKScreen::Pause:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.62f), 0, 0, W, H);
		Text(Director->IsShared() ? TEXT("МЕНЮ (игра идёт)") : TEXT("ПАУЗА"), 110 * S, 170 * S, 46, Paper);
		const int32 Done = Menu(Director, { TEXT("Продолжить"), TEXT("Задание сначала"), TEXT("Настройки"), TEXT("Управление"), TEXT("В главное меню"), TEXT("Выход из игры") }, 122 * S, 320 * S, 66, 25, -1);
		if (bBackKey && bOld)
		{
			Director->Open(EBKScreen::None);
		}
		else if (Done != INDEX_NONE)
		{
			Director->Act(Done);
		}
		return true;
	}

	case EBKScreen::Chapters:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.72f), 0, 0, W, H);
		const TArray<FBKTask>& All = FBKTask::All();
		const int32 Far = BKOwner::MayFly() ? All.Num() - 1 : FMath::Min(Director->Save->Best, All.Num() - 1);
		if (Director->Slide == 0)
		{
			Text(TEXT("ГЛАВЫ"), 110 * S, 130 * S, 46, Paper);
			TArray<FString> Items;
			for (int32 i = 1; i <= 6; ++i)
			{
				Items.Add((i - 1) * 10 <= Far ? FString::Printf(TEXT("%d.  %s"), i, *FBKTask::Chapter_(i)) : FString::Printf(TEXT("%d.  (ещё закрыта)"), i));
			}
			Items.Add(TEXT("Назад"));
			const int32 Done = Menu(Director, Items, 122 * S, 270 * S, 68, 26, -1);
			if ((bBackKey && bOld) || Done == 6)
			{
				Director->Open(EBKScreen::Main);
			}
			else if (Done != INDEX_NONE && Done * 10 <= Far)
			{
				Director->Slide = Done + 1;
				Director->Pick = 0;
				Director->ScreenAt = GetWorld()->GetRealTimeSeconds();
			}
		}
		else
		{
			const int32 First = (Director->Slide - 1) * 10;
			Text(FString::Printf(TEXT("ГЛАВА %d"), Director->Slide), 110 * S, 90 * S, 42, Paper);
			Text(FBKTask::Chapter_(Director->Slide), 114 * S, 164 * S, 18, Warm, false, false);
			TArray<FString> Items;
			for (int32 i = 0; i < 10 && All.IsValidIndex(First + i); ++i)
			{
				Items.Add(First + i <= Far ? FString::Printf(TEXT("%d.%d  %s"), Director->Slide, i + 1, *All[First + i].Title) : FString::Printf(TEXT("%d.%d  ..."), Director->Slide, i + 1));
			}
			Items.Add(TEXT("Назад"));
			const int32 Done = Menu(Director, Items, 122 * S, 230 * S, 58, 21, -1);
			if ((bBackKey && bOld) || Done == Items.Num() - 1)
			{
				Director->Slide = 0;
				Director->Pick = First / 10;
				Director->ScreenAt = GetWorld()->GetRealTimeSeconds();
			}
			else if (Done != INDEX_NONE && First + Done <= Far)
			{
				UBKSave* Save = Director->Save;
				Save->Place = 1;
				Save->Step = First > 0 ? First + Done : 0;
				Save->Mall = First > 0 ? 99 : Done < 4 ? 0 : FMath::Min(Done + 1, 7);
				Save->Write();
				Director->Open(EBKScreen::None);
				Director->Resume();
			}
		}
		return true;
	}

	case EBKScreen::Settings:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.72f), 0, 0, W, H);
		Text(TEXT("НАСТРОЙКИ"), 110 * S, 170 * S, 46, Paper);
		UBKSave* Save = Director->Save;
		const int32 Done = Menu(Director, {
			FString::Printf(TEXT("Графика:  < %s >"), Levels[FMath::Clamp(Save->Quality, 0, 3)]),
			FString::Printf(TEXT("Громкость:  < %d >"), Save->Volume),
			FString::Printf(TEXT("Скорость мыши:  < %d >"), Save->Mouse),
			FString::Printf(TEXT("Экран:  < %s >"), Save->bWindow ? TEXT("Окно") : TEXT("Во весь экран")),
			FString::Printf(TEXT("NVIDIA DLSS:  < %s >"), !IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable")) ? TEXT("нет в этой сборке") : Save->bDlss ? TEXT("Да") : TEXT("Нет")),
			TEXT("Назад") }, 122 * S, 330 * S, 70, 25, -1);
		int32 Way = PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::D) ? 1 : PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::A) ? -1 : 0;
		const int32 Row = Director->Pick;
		if (Way == 0 && Done != INDEX_NONE && Done < 5)
		{
			Way = 1;
		}
		if (Way != 0 && Row < 5)
		{
			switch (Row)
			{
			case 0: Save->Quality = (Save->Quality + Way + 4) % 4; break;
			case 1: Save->Volume = (Save->Volume + Way + 11) % 11; break;
			case 2: Save->Mouse = (Save->Mouse + Way - 1 + 20) % 20 + 1; break;
			case 3: Save->bWindow = !Save->bWindow; break;
			default: Save->bDlss = !Save->bDlss; break;
			}
			Save->Write();
			Director->ApplySettings();
			BKAsset::Play2D(this, TEXT("Dry"), 0.4f, 1.3f);
		}
		Text(TEXT("Стрелки или мышь. На ноутбуке лучше «Средне» или «Высоко»."), 122 * S, 780 * S, 13, Dim, false, false);
		if ((bBackKey && bOld) || Done == 5)
		{
			Director->Open(Director->Back);
		}
		return true;
	}

	case EBKScreen::Help:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.78f), 0, 0, W, H);
		Text(TEXT("УПРАВЛЕНИЕ"), 110 * S, 120 * S, 46, Paper);
		static const TCHAR* const Keys[][2] =
		{
			{ TEXT("W A S D, Shift, Ctrl, Пробел"), TEXT("ходить, бежать, присесть, прыгнуть") },
			{ TEXT("Левая и правая кнопки мыши"), TEXT("стрелять, целиться") },
			{ TEXT("R, V, G"), TEXT("перезарядить, толкнуть, выбросить оружие") },
			{ TEXT("1 2 3 4, Q, колесо"), TEXT("выбрать оружие, гранату, аптечку") },
			{ TEXT("E"), TEXT("взять, сесть в машину, войти в метро, прочитать записку") },
			{ TEXT("Tab"), TEXT("телефон: карта с маршрутом, звонки, сообщения, задания") },
			{ TEXT("T, M"), TEXT("фонарь, карта города") },
			{ TEXT("X"), TEXT("бросить телефон: шум отвлекает заражённых") },
			{ TEXT("Esc или P"), TEXT("пауза") }
		};
		float Y = 240 * S;
		for (const auto& Row : Keys)
		{
			Text(Row[0], 122 * S, Y, 17, Warm, false, false);
			Text(Row[1], 660 * S, Y, 17, Paper, false, false);
			Y += 54 * S;
		}
		const int32 Done = Menu(Director, { TEXT("Назад") }, 122 * S, Y + 40 * S, 66, 25, -1);
		if ((bBackKey && bOld) || Done == 0)
		{
			Director->Open(Director->Back);
		}
		return true;
	}

	case EBKScreen::Intro:
	case EBKScreen::Ending:
	{
		TArray<FString> Slides;
		if (Director->Screen == EBKScreen::Intro)
		{
			Slides = BKStory::Part(TEXT("Пролог"));
		}
		else
		{
			// the end depends on the found notes
			Slides = BKStory::Part(Director->CountPages() >= PageCount() - 1 ? TEXT("Концовка с записями") : TEXT("Концовка без записей"));
		}
		if (Slides.IsEmpty())
		{
			Slides.Add(TEXT("..."));
		}
		DrawRect(FLinearColor(0, 0, 0, 1), 0, 0, W, H);
		const int32 Now = FMath::Min(Director->Slide, Slides.Num() - 1);
		const float Long = 2.6f + Slides[Now].Len() * 0.055f;
		const float Fade = FMath::Clamp(FMath::Min(Age / 0.9f, (Long - Age) / 0.7f), 0.0f, 1.0f);
		const FLinearColor Ink(Paper.R * Fade, Paper.G * Fade, Paper.B * Fade, Fade);
		Block(Slides[Now], W * 0.5f, H * 0.42f, W * 0.62f, 25, Ink, true);
		Text(TEXT("Пробел: дальше      Esc: пропустить"), W * 0.5f, H - 80 * S, 11, FLinearColor(0.35f, 0.35f, 0.35f), true, false);
		const bool bSkip = PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
		if (Age > Long || (bSkip && bOld) || (bBackKey && bOld))
		{
			++Director->Slide;
			if (Director->Slide >= Slides.Num() || bBackKey)
			{
				if (Director->Screen == EBKScreen::Intro)
				{
					Director->Open(EBKScreen::None);
				}
				else
				{
					Director->ToMenu();
				}
			}
			else
			{
				Director->ScreenAt = GetWorld()->GetRealTimeSeconds();
			}
		}
		return true;
	}

	case EBKScreen::Note:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.6f), 0, 0, W, H);
		const float Wide = 760 * S, Tall = 860 * S, X = (W - Wide) * 0.5f, Y = (H - Tall) * 0.5f;
		DrawRect(FLinearColor(0.60f, 0.55f, 0.44f, 1.0f), X, Y, Wide, Tall);
		DrawRect(FLinearColor(0.72f, 0.67f, 0.55f, 1.0f), X + 8 * S, Y + 6 * S, Wide - 18 * S, Tall - 16 * S);
		for (int32 i = 0; i < 17; ++i)
		{
			DrawRect(FLinearColor(0.25f, 0.33f, 0.45f, 0.20f), X + 40 * S, Y + (190 + i * 38) * S, Wide - 80 * S, 1.5f);
		}
		const FLinearColor Ink(0.03f, 0.04f, 0.10f);
		bInk = true;
		Text(PageTitle(Director->NotePage, true), X + 70 * S, Y + 80 * S, 27, Ink, false, false);
		Block(PageTitle(Director->NotePage, false), X + 70 * S, Y + 190 * S, Wide - 150 * S, 21, Ink, false);
		bInk = false;
		Text(FString::Printf(TEXT("Записи доктора: %d из %d       E: закрыть"), Director->CountPages(), PageCount()), W * 0.5f, Y + Tall + 18 * S, 13, Warm, true, false);
		if (bOld && (bBackKey || PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)))
		{
			Director->Open(EBKScreen::None);
		}
		return true;
	}
	}
	return false;
}

/** One line that is typed on the keyboard: a name or an address */
void ABKHUD::Type(FString& Line, int32 Most, bool bAddress)
{
	APlayerController* PC = GetOwningPlayerController();
	static const TPair<FKey, TCHAR> Signs[] = {
		{ EKeys::Zero, TEXT('0') }, { EKeys::One, TEXT('1') }, { EKeys::Two, TEXT('2') }, { EKeys::Three, TEXT('3') }, { EKeys::Four, TEXT('4') }, { EKeys::Five, TEXT('5') }, { EKeys::Six, TEXT('6') }, { EKeys::Seven, TEXT('7') }, { EKeys::Eight, TEXT('8') }, { EKeys::Nine, TEXT('9') },
		{ EKeys::NumPadZero, TEXT('0') }, { EKeys::NumPadOne, TEXT('1') }, { EKeys::NumPadTwo, TEXT('2') }, { EKeys::NumPadThree, TEXT('3') }, { EKeys::NumPadFour, TEXT('4') }, { EKeys::NumPadFive, TEXT('5') }, { EKeys::NumPadSix, TEXT('6') }, { EKeys::NumPadSeven, TEXT('7') }, { EKeys::NumPadEight, TEXT('8') }, { EKeys::NumPadNine, TEXT('9') },
		{ EKeys::Period, TEXT('.') }, { EKeys::Decimal, TEXT('.') }, { EKeys::Slash, TEXT('.') }, { EKeys::Comma, TEXT('.') }, { EKeys::Semicolon, TEXT(':') }, { EKeys::Hyphen, TEXT('-') } };
	const bool bCtrl = PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl);
	if (bCtrl && PC->WasInputKeyJustPressed(EKeys::V))
	{
		FString Paste;
		FPlatformApplicationMisc::ClipboardPaste(Paste);
		Line = (Line + Paste.TrimStartAndEnd()).Left(Most);
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::BackSpace))
	{
		Line.LeftChopInline(1);
	}
	if (PC->WasInputKeyJustPressed(EKeys::Delete))
	{
		Line.Reset();
	}
	if (Line.Len() >= Most || bCtrl)
	{
		return;
	}
	for (const auto& It : Signs)
	{
		if (PC->WasInputKeyJustPressed(It.Key))
		{
			Line.AppendChar(It.Value);
		}
	}
	const bool bBig = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	for (TCHAR C = TEXT('A'); C <= TEXT('Z'); ++C)
	{
		if (PC->WasInputKeyJustPressed(FKey(*FString(1, &C))))
		{
			Line.AppendChar(bBig && !bAddress ? C : FChar::ToLower(C));
		}
	}
}

/** Create a game, find the game of a friend or come by an address */
void ABKHUD::DrawNet(ABKDirector* Director, bool bBackKey)
{
	APlayerController* PC = GetOwningPlayerController();
	const float W = Canvas->SizeX, H = Canvas->SizeY, S = H / 1080.0f;
	UBKSave* Save = Director->Save;
	BKLan::Listen();
	DrawRect(FLinearColor(0, 0, 0, 0.72f), 0, 0, W, H);
	Text(TEXT("ИГРАТЬ С ДРУЗЬЯМИ"), 110 * S, 110 * S, 46, Paper);
	Text(TEXT("До пяти человек. Каждый становится одним из друзей, остальными управляет компьютер."), 114 * S, 180 * S, 14, Dim, false, false);

	const TArray<FBKFound> Games = BKLan::Found();
	const bool bCursor = FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 1.0) < 0.55;
	const bool bHas = Save->Step > 0 || Save->Mall > 0;
	TArray<FString> Items = {
		TEXT("Создать игру с начала"),
		bHas ? FString::Printf(TEXT("Продолжить: %s"), *Where(Save)) : FString(TEXT("(сохранения пока нет)")),
		FString::Printf(TEXT("Моё имя:  %s%s"), *Save->Nick, Director->Typing == 1 && bCursor ? TEXT("_") : TEXT("")),
		FString::Printf(TEXT("Адрес друга:  %s%s"), Save->Address.IsEmpty() && Director->Typing != 2 ? TEXT("нажмите и введите") : *Save->Address, Director->Typing == 2 && bCursor ? TEXT("_") : TEXT("")),
		TEXT("Войти по адресу"),
		TEXT("Назад") };
	for (const FBKFound& It : Games)
	{
		Items.Add(FString::Printf(TEXT("Войти к игроку %s   (%d из %d)"), *It.Name, It.Players, ABKGame::MaxTeam));
	}

	int32 Done = INDEX_NONE;
	if (Director->Typing > 0)
	{
		Type(Director->Typing == 1 ? Save->Nick : Save->Address, Director->Typing == 1 ? 16 : 40, Director->Typing == 2);
		const bool bEnd = PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			Text(Items[i], 122 * S, (260 + i * 62) * S, 23, i == Director->Typing + 1 ? Warm : Dim, false, false);
		}
		if (bEnd)
		{
			Save->Nick = BKLan::CleanName(Save->Nick);
			Save->Write();
			Director->Typing = 0;
			Director->ScreenAt = GetWorld()->GetRealTimeSeconds();
		}
		return;
	}
	Done = Menu(Director, Items, 122 * S, 260 * S, 62, 23, bHas ? -1 : 1);

	float Y = 260 * S;
	const float X = W * 0.60f;
	Text(TEXT("Ваш адрес для друзей"), X, Y, 15, Warm, false, false);
	Y += 34 * S;
	for (const FString& It : BKLan::Mine())
	{
		Text(It, X, Y, 17, Paper, false, false);
		Y += 32 * S;
	}
	Y += 16 * S;
	Y = Block(TEXT("Дома, в одной сети Wi-Fi: один создаёт игру, у остальных она сама появится в списке слева."), X, Y, W * 0.36f, 14, Dim, false) + 10 * S;
	Y = Block(TEXT("Через интернет: все ставят бесплатную программу Radmin VPN и входят в одну сеть. После этого игра видна так же, как дома."), X, Y, W * 0.36f, 14, Dim, false) + 10 * S;
	Block(TEXT("Если Windows спросит о доступе к сети, разрешите."), X, Y, W * 0.36f, 14, Dim, false);
	if (Games.IsEmpty())
	{
		Text(TEXT("Ищу игры в сети..."), 122 * S, (260 + Items.Num() * 62 + 6) * S, 14, Dim, false, false);
	}
	if (!BKLan::Trouble.IsEmpty())
	{
		Block(BKLan::Trouble, 122 * S, H - 120 * S, W * 0.8f, 16, FLinearColor(1.0f, 0.4f, 0.3f), false);
	}

	if (bBackKey)
	{
		Director->Open(EBKScreen::Main);
		return;
	}
	switch (Done)
	{
	case INDEX_NONE: break;
	case 0: Director->Host(false); break;
	case 1: Director->Host(true); break;
	case 2: Director->Typing = 1; break;
	case 3: Director->Typing = 2; break;
	case 4: Director->Join(Save->Address); break;
	case 5: Director->Open(EBKScreen::Main); break;
	default:
		if (Games.IsValidIndex(Done - 6))
		{
			Director->Join(Games[Done - 6].Address);
		}
		break;
	}
}

/** What the friends say, one line after another */
void ABKHUD::DrawTalk(ABKDirector* Director)
{
	if (Director->Lines.IsEmpty())
	{
		Director->LineAt = 0.0;
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	const FBKLine Line = Director->Lines[0];
	if (Director->LineAt <= 0.0)
	{
		Director->LineAt = Now;
	}
	const float Age = static_cast<float>(Now - Director->LineAt), Long = 2.2f + Line.Text.Len() * 0.058f;
	const float W = Canvas->SizeX, H = Canvas->SizeY, S = H / 1080.0f;
	Text(Line.Who, W * 0.5f, H * 0.735f, 14, Warm, true, false);
	Block(Line.Text, W * 0.5f, H * 0.735f + 28 * S, W * 0.5f, 18, Paper, true);
	if (Age > Long)
	{
		Director->Lines.RemoveAt(0);
		Director->LineAt = Now;
	}
}
