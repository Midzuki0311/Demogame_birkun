// Bir kun: menu, prologue, notes of the doctor, ending and settings

#include "BKCampaign.h"

#include "Components/PointLightComponent.h"

#include "AudioDevice.h"
#include "BKRide.h"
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
	enum class EStart : uint8 { Menu, New, Continue, Tour };
	EStart GStart = EStart::Menu;

	const FLinearColor Paper(0.95f, 0.95f, 0.92f), Dim(0.60f, 0.61f, 0.60f), Blood(0.78f, 0.06f, 0.04f), Warm(1.0f, 0.80f, 0.45f);

	const TCHAR* const Prologue[] =
	{
		TEXT("Далеко отсюда закрыли одну лабораторию. В ту же ночь из неё исчез учёный. Вместе с ним исчезли две ампулы."),
		TEXT("Доктор Рейн прилетел в Ташкент по чужому паспорту. Он хотел продать образец и начать жизнь заново."),
		TEXT("Встречу назначили в кофейне Tashkent City. Доктор достал ампулу, кто-то толкнул его под локоть, и стекло треснуло. Три капли упали в чужой стакан."),
		TEXT("Парень за соседним столиком допил свой кофе и ушёл в кино."),
		TEXT("Через сорок минут он укусил контролёра. Через два часа город перестал отвечать на звонки."),
		TEXT("В тот вечер мы с друзьями собрались в Сити. Просто посидеть, как всегда.")
	};

	struct FPage { const TCHAR* Title; const TCHAR* Text; };
	const FPage Pages[] =
	{
		{ TEXT("Лист 1. Аэропорт"), TEXT("Меня зовут Виктор Рейн. Я ушёл из лаборатории ночью и унёс то, что не должно было оттуда выйти. В паспорте другое имя. В кармане две ампулы. Одна убивает, другая лечит. Главное не перепутать.") },
		{ TEXT("Лист 2. Образец"), TEXT("Мы искали лекарство, которое не даёт клеткам умирать. Клетки и правда не умирали. Умирало всё остальное: память, речь, жалость. Оставался только голод.") },
		{ TEXT("Лист 3. Кофейня"), TEXT("Покупатель опаздывал. Я достал ампулу, чтобы проверить пломбу. Меня толкнули под локоть. Три капли упали в чужой стакан. Парень улыбнулся мне и выпил. Я ничего не сказал.") },
		{ TEXT("Лист 4. Сорок минут"), TEXT("Сначала жар. Потом он перестал узнавать друзей. Потом укусил. Через укус это попадает в кровь за минуту. Я стоял и считал секунды, как в лаборатории. Простите меня.") },
		{ TEXT("Лист 5. Вода"), TEXT("Один из них упал в фонтан. Вода разошлась по всем этажам. Теперь дело не только в укусах. Пейте только из закрытых бутылок.") },
		{ TEXT("Лист 6. Вторая ампула"), TEXT("Сыворотка работает только в первый час после укуса. Потом поздно. Я спускаюсь в метро, там тихо и холодно. Если вы читаете это, значит, я не дошёл.") }
	};
	constexpr int32 PageNum = UE_ARRAY_COUNT(Pages);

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

void ABKNote::Use(ABKHero* Hero)
{
	if (ABKDirector* Director = ABKDirector::Get(this))
	{
		Director->ReadNote(FMath::Clamp(Page, 0, PageNum - 1));
	}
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
	static const int32 Scale[4] = { 50, 59, 67, 80 };
	const int32 Q = FMath::Clamp(Save->Quality, 0, 3);
	for (const TCHAR* Name : { TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.EffectsQuality") })
	{
		GEngine->Exec(GetWorld(), *FString::Printf(TEXT("%s %d"), Name, Main[Q]));
	}
	for (const TCHAR* Name : { TEXT("sg.TextureQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.AntiAliasingQuality"), TEXT("sg.ViewDistanceQuality"), TEXT("sg.FoliageQuality"), TEXT("sg.ShadingQuality") })
	{
		GEngine->Exec(GetWorld(), *FString::Printf(TEXT("%s %d"), Name, Rest[Q]));
	}
	GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.ScreenPercentage %d"), Scale[Q]));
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
	const bool bFreeze = New == EBKScreen::Pause || New == EBKScreen::Note || ((New == EBKScreen::Settings || New == EBKScreen::Help) && Back == EBKScreen::Pause);
	Screen = New;
	Pick = 0;
	Slide = 0;
	ScreenAt = GetWorld()->GetRealTimeSeconds();
	UGameplayStatics::SetGamePaused(this, bFreeze);
	ShowCursor(New == EBKScreen::Main || New == EBKScreen::Pause || New == EBKScreen::Settings || New == EBKScreen::Help);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (New == EBKScreen::Main)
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
	ApplySettings();
	const EStart How = CVarMenu.GetValueOnGameThread() > 0 ? GStart : EStart::Continue;
	GStart = EStart::Menu;
	switch (How)
	{
	case EStart::Menu: Open(EBKScreen::Main); break;
	case EStart::New: Begin(false); break;
	case EStart::Continue: Open(EBKScreen::None); Resume(); break;
	case EStart::Tour: Open(EBKScreen::None); bTour = true; break;
	}
}

/** The game from the very beginning */
void ABKDirector::Begin(bool bSkip)
{
	Save->Place = 1;
	Save->Pages = 0;
	Save->Write();
	Open(bSkip ? EBKScreen::None : EBKScreen::Intro);
}

/** From the last shelter */
void ABKDirector::Resume()
{
	NextCheckpoint = FMath::Clamp(Save->Place, 1, FMath::Max(1, Checkpoints.Num() - 1));
	bMoveHero = NextCheckpoint > 1;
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
	return Save ? FMath::CountBits(static_cast<uint64>(Save->Pages)) : 0;
}

void ABKDirector::Talk(const TCHAR* Who, const TCHAR* Text)
{
	Lines.Add({ FString(Who), FString(Text) });
}

void ABKDirector::TalkAt(int32 Place)
{
	const TCHAR* const Mir = TEXT("Мирфайз");
	const TCHAR* const Kam = TEXT("Камронбек");
	const TCHAR* const Amir = TEXT("Амирбек");
	const TCHAR* const It = TEXT("Асадбек «Айти»");
	const TCHAR* const Vio = TEXT("Асадбек «Скрипач»");
	const int32 Last = Checkpoints.Num() - 1;
	if (Place <= 0)
	{
		Talk(Kam, TEXT("Телефоны молчат. Вообще ни у кого нет связи."));
		Talk(It, TEXT("Последнее сообщение в чате: не пейте воду и кофе. Больше ничего не успели написать."));
		Talk(Mir, TEXT("Держимся вместе. Идём к метро, под землёй безопаснее."));
	}
	else if (Place >= Last)
	{
		Talk(Kam, TEXT("Ворота закрыты! Дайте мне две минуты, я запущу привод вручную!"));
		Talk(Vio, TEXT("Они услышали нас. Прикрывайте Камрона!"));
	}
	else if (Place == 1)
	{
		Talk(Amir, TEXT("Час назад эти люди просто гуляли здесь с детьми."));
		Talk(Vio, TEXT("Я видел, как один укусил охранника. Через минуту охранник встал, но это был уже не он."));
		Talk(Mir, TEXT("Значит, не даём себя укусить. Проверьте патроны."));
	}
	else if (Place == 2)
	{
		Talk(It, TEXT("Я поднял запись с камер кофейни. Мужчина в сером пальто разбил ампулу над чужим стаканом."));
		Talk(Kam, TEXT("То есть всё это началось с одного стакана кофе?"));
		Talk(It, TEXT("Он что-то писал в тетради и вырывал листы. Если найдём их, поймём, как это остановить."));
	}
	else
	{
		Talk(Amir, TEXT("Мужчина в сером пальто шёл туда же, куда и мы. К метро."));
		Talk(Mir, TEXT("Осталось немного. Не останавливаемся."));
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
		case 2: Open(EBKScreen::None); bTour = true; break;
		case 3: Back = EBKScreen::Main; Open(EBKScreen::Settings); break;
		case 4: Back = EBKScreen::Main; Open(EBKScreen::Help); break;
		default: UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false); break;
		}
		return;
	}
	if (Screen == EBKScreen::Pause)
	{
		const FName Level(*UGameplayStatics::GetCurrentLevelName(this));
		switch (Item)
		{
		case 0: Open(EBKScreen::None); break;
		case 1: Open(EBKScreen::None); if (Hero.IsValid()) { Hero->SetFly(!Hero->IsFlying()); } break;
		case 2: GStart = EStart::Continue; UGameplayStatics::SetGamePaused(this, false); UGameplayStatics::OpenLevel(this, Level); break;
		case 3: Back = EBKScreen::Pause; Open(EBKScreen::Settings); break;
		case 4: Back = EBKScreen::Pause; Open(EBKScreen::Help); break;
		case 5: GStart = EStart::Menu; UGameplayStatics::SetGamePaused(this, false); UGameplayStatics::OpenLevel(this, Level); break;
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
		Text(TEXT("БИР КУН"), 110 * S, 150 * S, 76, Paper);
		DrawRect(Blood, 114 * S, 286 * S, 330 * S, 4 * S);
		Text(TEXT("Ташкент. Один день, который всё изменил"), 114 * S, 302 * S, 15, Dim, false, false);
		const bool bSaved = Director->Save && Director->Save->Place > 1;
		const int32 Done = Menu(Director, { TEXT("Продолжить"), TEXT("Новая игра"), TEXT("Осмотреть город (ноклип)"), TEXT("Настройки"), TEXT("Управление"), TEXT("Выход") }, 122 * S, 420 * S, 66, 25, bSaved ? -1 : 0);
		if (bSaved)
		{
			Text(FString::Printf(TEXT("Убежище %d.  Записи доктора: %d из %d"), Director->Save->Place - 1, Director->CountPages(), PageNum), 122 * S, 386 * S, 12, Warm, false, false);
		}
		Text(TEXT("Тестовая версия.  План города: © OpenStreetMap contributors (ODbL)"), 114 * S, H - 60 * S, 11, Dim, false, false);
		if (Done != INDEX_NONE)
		{
			Director->Act(Done);
		}
		return true;
	}

	case EBKScreen::Pause:
	{
		DrawRect(FLinearColor(0, 0, 0, 0.62f), 0, 0, W, H);
		Text(TEXT("ПАУЗА"), 110 * S, 170 * S, 46, Paper);
		const bool bFly = Director->GetHero() && Director->GetHero()->IsFlying();
		const int32 Done = Menu(Director, { TEXT("Продолжить"), bFly ? TEXT("Выключить ноклип") : TEXT("Включить ноклип (осмотр карты)"), TEXT("С последнего убежища"), TEXT("Настройки"), TEXT("Управление"), TEXT("В главное меню"), TEXT("Выход из игры") }, 122 * S, 320 * S, 66, 25, -1);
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
			TEXT("Назад") }, 122 * S, 330 * S, 70, 25, -1);
		int32 Way = PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::D) ? 1 : PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::A) ? -1 : 0;
		const int32 Row = Director->Pick;
		if (Way == 0 && Done != INDEX_NONE && Done < 4)
		{
			Way = 1;
		}
		if (Way != 0 && Row < 4)
		{
			switch (Row)
			{
			case 0: Save->Quality = (Save->Quality + Way + 4) % 4; break;
			case 1: Save->Volume = (Save->Volume + Way + 11) % 11; break;
			case 2: Save->Mouse = (Save->Mouse + Way - 1 + 20) % 20 + 1; break;
			default: Save->bWindow = !Save->bWindow; break;
			}
			Save->Write();
			Director->ApplySettings();
			BKAsset::Play2D(this, TEXT("Dry"), 0.4f, 1.3f);
		}
		Text(TEXT("Стрелки или мышь. На ноутбуке лучше «Средне» или «Высоко»."), 122 * S, 760 * S, 13, Dim, false, false);
		if ((bBackKey && bOld) || Done == 4)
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
			{ TEXT("T"), TEXT("фонарь") },
			{ TEXT("Z, X, C"), TEXT("рывок, бросить телефон-приманку, адреналин") },
			{ TEXT("N"), TEXT("ноклип: летать сквозь стены по всей карте") },
			{ TEXT("В ноклипе: Tab, колесо, Shift"), TEXT("следующее место, скорость, быстрее") },
			{ TEXT("Esc или P"), TEXT("пауза") }
		};
		float Y = 260 * S;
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
			for (const TCHAR* It : Prologue)
			{
				Slides.Add(It);
			}
		}
		else
		{
			Slides.Add(TEXT("Ворота закрылись за нашей спиной. Поезд тронулся в темноту."));
			Slides.Add(TEXT("У стены вагона сидел человек в сером пальто. Доктор Рейн. Он уже не дышал, но крепко сжимал в руке вторую ампулу."));
			Slides.Add(Director->CountPages() >= PageNum - 1
				? TEXT("У нас были его записи. Мы знали, что это сыворотка и как она работает. Впервые за этот день кто-то засмеялся.")
				: TEXT("На ампуле не было ни слова. Его записи остались где-то в городе. Мы не знали, лекарство это или новая беда."));
			Slides.Add(TEXT("Амирбек молчал всю дорогу и прятал руку в рукаве. Под рукавом был укус."));
			Slides.Add(TEXT("До конца первого часа оставалось одиннадцать минут."));
			Slides.Add(TEXT("ПРОДОЛЖЕНИЕ СЛЕДУЕТ"));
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
					GStart = EStart::Menu;
					UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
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
		const FPage& Page = Pages[Director->NotePage];
		const FLinearColor Ink(0.03f, 0.04f, 0.10f);
		bInk = true;
		Text(Page.Title, X + 70 * S, Y + 80 * S, 27, Ink, false, false);
		Block(Page.Text, X + 70 * S, Y + 190 * S, Wide - 150 * S, 21, Ink, false);
		bInk = false;
		Text(FString::Printf(TEXT("Записи доктора: %d из %d       E: закрыть"), Director->CountPages(), PageNum), W * 0.5f, Y + Tall + 18 * S, 13, Warm, true, false);
		if (bOld && (bBackKey || PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)))
		{
			Director->Open(EBKScreen::None);
		}
		return true;
	}
	}
	return false;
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
