// Bir kun: the phone in the hand. Its glass is a real picture on the model: map with the way, calls, messages, tasks

#include "BKCampaign.h"

#include "BKEvening.h"
#include "BKNet.h"
#include "BKRide.h"
#include "BKTale.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr int32 GlassWide = 576, GlassHigh = 1216;

	/** Lines of a part that have already come: "step | who | text" */
	TArray<TArray<FString>> Came(const TCHAR* Part, int32 Step)
	{
		TArray<TArray<FString>> Out;
		for (const FString& Line : BKStory::Part(Part))
		{
			TArray<FString> W;
			Line.ParseIntoArray(W, TEXT("|"), false);
			if (W.Num() > 1 && FCString::Atoi(*W[0]) <= Step)
			{
				for (FString& It : W)
				{
					It.TrimStartAndEndInline();
				}
				Out.Add(W);
			}
		}
		return Out;
	}

	int32 StepNow(const ABKDirector* Director)
	{
		if (const ABKTale* Tale = ABKTale::Get(Director))
		{
			return Tale->GetStep();
		}
		const ABKEvening* Evening = ABKEvening::Get(Director);
		return Evening && Evening->IsActive() ? Evening->GetSub() : 0;
	}

	/** Part of a line inside of a box */
	bool Cut(FVector2D& A, FVector2D& B, const FBox2D& Box)
	{
		double T0 = 0.0, T1 = 1.0;
		const FVector2D D = B - A;
		const double P[4] = { -D.X, D.X, -D.Y, D.Y }, Q[4] = { A.X - Box.Min.X, Box.Max.X - A.X, A.Y - Box.Min.Y, Box.Max.Y - A.Y };
		for (int32 i = 0; i < 4; ++i)
		{
			if (FMath::IsNearlyZero(P[i]))
			{
				if (Q[i] < 0.0)
				{
					return false;
				}
				continue;
			}
			const double R = Q[i] / P[i];
			if (P[i] < 0.0)
			{
				T0 = FMath::Max(T0, R);
			}
			else
			{
				T1 = FMath::Min(T1, R);
			}
		}
		if (T0 > T1)
		{
			return false;
		}
		const FVector2D From = A;
		A = From + D * T0;
		B = From + D * T1;
		return true;
	}

	const FLinearColor Paper(0.93f, 0.94f, 0.96f), Grey(0.55f, 0.57f, 0.62f), Green(0.16f, 0.72f, 0.32f), Red(0.86f, 0.14f, 0.12f), Blue(0.10f, 0.42f, 0.95f), Warm(1.0f, 0.78f, 0.36f);
}

// ---------------------------------------------------------------- the hero and his phone

void ABKHero::TakePhone(bool bOut)
{
	if (bOut == bPhone || (bOut && (!IsUp() || Car.IsValid() || Metro.IsValid() || bFly)))
	{
		return;
	}
	bPhone = bOut;
	PhonePage = PhonePick = PhoneScroll = 0;
	PhoneName.Reset();
	bPhoneTalks = false;
	Doing = EDo::Nothing;
	if (bOut)
	{
		if (!Glass)
		{
			Glass = UKismetRenderingLibrary::CreateRenderTarget2D(this, GlassWide, GlassHigh, RTF_RGBA8_SRGB, FLinearColor::Black, false);
		}
		ServerPhoneOut();
	}
	ShowHeld();
	if (!bOut && !HandModel->GetStaticMesh())
	{
		HoldAny();
	}
	Begin(EDo::Equip, 0.35f);
	BKAsset::Play2D(this, TEXT("Equip"), 0.25f, 1.5f);
}

void ABKHero::ServerPhoneOut_Implementation()
{
	if (ABKTale* Tale = ABKTale::Get(this))
	{
		Tale->OnPhone(this);
	}
}

void ABKHero::ServerCall_Implementation(const FString& Name)
{
	if (ABKTale* Tale = ABKTale::Get(this))
	{
		Tale->OnCall(this, Name);
	}
	else if (ABKDirector* Director = ABKDirector::Get(this))
	{
		const FString Part = FString::Printf(TEXT("Звонок %s 1"), *Name);
		Director->Speak(BKStory::Part(Part).Num() ? Part : FString(TEXT("Звонок нет связи")));
	}
}

void ABKHero::ServerAnswer_Implementation()
{
	if (ABKTale* Tale = ABKTale::Get(this))
	{
		Tale->OnAnswer(this);
	}
}

/** While the phone is in the hand, the mouse belongs to it */
void ABKHero::PhoneKeys(const APlayerController* PC)
{
	const double Now = RealTime();
	const ABKTale* Tale = ABKTale::Get(this);
	const ABKDirector* Director = ABKDirector::Get(this);
	const bool bYes = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || PC->WasInputKeyJustPressed(EKeys::Enter);
	const bool bNo = PC->WasInputKeyJustPressed(EKeys::RightMouseButton) || PC->WasInputKeyJustPressed(EKeys::BackSpace);
	int32 Way = (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) || PC->WasInputKeyJustPressed(EKeys::Down) ? 1 : 0) - (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) || PC->WasInputKeyJustPressed(EKeys::Up) ? 1 : 0);
	auto Click = [this]() { BKAsset::Play2D(this, TEXT("Dry"), 0.25f, 1.8f); };

	if (Tale && !Tale->GetCaller().IsEmpty())
	{
		if (bYes)
		{
			Click();
			PhoneName = Tale->GetCaller();
			PhoneAt = Now;
			bPhoneTalks = true;
			ServerAnswer();
		}
		return;
	}
	if (!PhoneName.IsEmpty())
	{
		if (!bPhoneTalks && Now > PhoneAt + 3.4)
		{
			bPhoneTalks = true;
			PhoneAt = Now;
			if (GetActorLocation().Z < -500.0)
			{
				Tell(TEXT("Под землёй нет сети"));
				PhoneName.Reset();
				BKAsset::Play2D(this, TEXT("Hang"), 0.5f);
				return;
			}
			ServerCall(PhoneName);
		}
		else if (!bPhoneTalks && Now > NextWet)
		{
			NextWet = Now + 2.0;
			BKAsset::Play2D(this, TEXT("Dial"), 0.5f);
		}
		const bool bOver = bPhoneTalks && Now > PhoneAt + 2.5 && (!Director || Director->Lines.IsEmpty());
		if (bNo || bYes || bOver)
		{
			PhoneName.Reset();
			bPhoneTalks = false;
			BKAsset::Play2D(this, TEXT("Hang"), 0.5f);
		}
		return;
	}
	if (bNo)
	{
		Click();
		if (PhonePage == 0)
		{
			TakePhone(false);
		}
		else
		{
			PhonePick = FMath::Max(0, PhonePage - 1);
			PhonePage = 0;
		}
		return;
	}
	if (PhonePage == 0)
	{
		Way += (PC->WasInputKeyJustPressed(EKeys::Right) ? 1 : 0) - (PC->WasInputKeyJustPressed(EKeys::Left) ? 1 : 0);
	}
	if (Way != 0)
	{
		PhonePick = FMath::Clamp(PhonePick + Way, 0, FMath::Max(0, PhoneRows - 1));
		Click();
	}
	if (!bYes)
	{
		return;
	}
	Click();
	switch (PhonePage)
	{
	case 0:
		if (PhonePick == 4)
		{
			Torch->ToggleVisibility();
			Show.bTorch = Torch->IsVisible();
		}
		else
		{
			PhonePage = PhonePick == 5 ? 5 : PhonePick + 1;
			PhonePick = PhoneScroll = 0;
		}
		break;
	case 1:
		bPhoneFar = !bPhoneFar;
		break;
	case 2:
	{
		const TArray<TArray<FString>> Known = Came(TEXT("Контакты"), StepNow(Director));
		if (Known.IsValidIndex(PhonePick))
		{
			PhoneName = Known[PhonePick][1];
			PhoneAt = Now;
			bPhoneTalks = false;
			NextWet = 0.0;
		}
		break;
	}
	default:
		break;
	}
}

// ---------------------------------------------------------------- the way to the goal

void ABKHUD::Route(const ABKDirector* Director, const ABKHero* Me)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	const FVector To = Director->ObjectiveLocation;
	if (To.IsZero() || Me->GetActorLocation().Z < -500.0)
	{
		Trail.Reset();
		WayLong = 0.0;
		return;
	}
	if (Now < WayAt && FVector::Dist2D(To, WayTo) < 500.0)
	{
		if (Trail.Num())
		{
			Trail[0] = FVector2D(Me->GetActorLocation());
		}
		return;
	}
	WayAt = Now + 1.4;
	WayTo = To;
	BKWay::Find(FVector2D(Me->GetActorLocation()), FVector2D(To), Trail);
	WayLong = 0.0;
	for (int32 i = 1; i < Trail.Num(); ++i)
	{
		WayLong += FVector2D::Distance(Trail[i - 1], Trail[i]);
	}
}

/** A piece of the city plan with the way, the goal and the team */
void ABKHUD::DrawChart(const ABKDirector* Director, const ABKHero* Me, float X, float Y, float Wide, float High, double View, bool bAll)
{
	LoadChart();
	constexpr double Whole = 1200000.0;
	const double Tall = View * High / Wide;
	FVector2D Mid = bAll ? FVector2D::ZeroVector : FVector2D(Me->GetActorLocation());
	Mid.X = FMath::Clamp(Mid.X, -(Whole - View) * 0.5, (Whole - View) * 0.5);
	Mid.Y = FMath::Clamp(Mid.Y, -(Whole - Tall) * 0.5, (Whole - Tall) * 0.5);
	if (Chart)
	{
		DrawTexture(Chart, X, Y, Wide, High, static_cast<float>((Mid.X - View * 0.5) / Whole + 0.5), static_cast<float>((Mid.Y - Tall * 0.5) / Whole + 0.5), static_cast<float>(View / Whole), static_cast<float>(Tall / Whole), FLinearColor(1.5f, 1.5f, 1.5f), BLEND_Opaque);
	}
	const FBox2D Box(FVector2D(X + 4, Y + 4), FVector2D(X + Wide - 4, Y + High - 4));
	auto Put = [&](const FVector2D& At) { return FVector2D(X + ((At.X - Mid.X) / View + 0.5) * Wide, Y + ((At.Y - Mid.Y) / Tall + 0.5) * High); };
	auto Dot = [&](const FVector2D& P, float R, const FLinearColor& Color)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const float V = (i - 4) / 4.5f, Half = FMath::Sqrt(1.0f - V * V) * R;
			DrawRect(Color, P.X - Half, P.Y + V * R - R / 9.0f, Half * 2.0f, R / 4.2f);
		}
	};
	Route(Director, Me);
	const float Thick = Wide / 62.0f;
	for (int32 i = 1; i < Trail.Num(); ++i)
	{
		FVector2D A = Put(Trail[i - 1]), B = Put(Trail[i]);
		if (Cut(A, B, Box))
		{
			DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(0.0f, 0.02f, 0.08f, 0.9f), Thick * 1.6f);
		}
	}
	for (int32 i = 1; i < Trail.Num(); ++i)
	{
		FVector2D A = Put(Trail[i - 1]), B = Put(Trail[i]);
		if (Cut(A, B, Box))
		{
			DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(0.10f, 0.45f, 1.0f), Thick);
		}
	}
	if (!bAll)
	{
		for (const FMark& It : Marks)
		{
			const FVector2D P = Put(It.At);
			if (Box.IsInside(P) && It.bMetro)
			{
				Dot(P, Wide / 46.0f, FLinearColor(0.8f, 0.05f, 0.05f));
				Text(TEXT("M"), P.X, P.Y - 15, 15, FLinearColor::White, true);
			}
		}
	}
	if (const ABKTale* Tale = ABKTale::Get(Director))
	{
		for (TActorIterator<ABKSpot> It(GetWorld()); It; ++It)
		{
			const FVector2D P = Put(FVector2D(It->GetActorLocation()));
			if (!It->IsDone() && Box.IsInside(P))
			{
				Dot(P, Wide / 60.0f, Warm);
			}
		}
		for (TActorIterator<ABKSoldier> It(GetWorld()); It; ++It)
		{
			const FVector2D P = Put(FVector2D(It->GetActorLocation()));
			if (Box.IsInside(P))
			{
				Dot(P, Wide / 95.0f, FLinearColor(0.25f, 0.9f, 0.3f));
			}
		}
	}
	if (!Director->ObjectiveLocation.IsZero())
	{
		FVector2D P = Put(FVector2D(Director->ObjectiveLocation));
		P.X = FMath::Clamp(P.X, Box.Min.X + 14.0, Box.Max.X - 14.0);
		P.Y = FMath::Clamp(P.Y, Box.Min.Y + 14.0, Box.Max.Y - 14.0);
		Dot(P, Wide / 34.0f, FLinearColor(1, 1, 1));
		Dot(P, Wide / 44.0f, FLinearColor(0.9f, 0.08f, 0.05f));
	}
	for (const ABKFriend* It : Director->GetFriends())
	{
		const FVector2D P = IsValid(It) ? Put(FVector2D(It->GetActorLocation())) : FVector2D::ZeroVector;
		if (IsValid(It) && Box.IsInside(P))
		{
			Dot(P, Wide / 85.0f, It->GetFriendColor());
		}
	}
	for (const ABKHero* It : Director->GetHeroes())
	{
		const FVector2D P = IsValid(It) ? Put(FVector2D(It->GetActorLocation())) : FVector2D::ZeroVector;
		if (IsValid(It) && It != Me && Box.IsInside(P))
		{
			Dot(P, Wide / 70.0f, It->GetColor());
		}
	}
	// the arrow of the owner
	const FVector2D P = Put(FVector2D(Me->GetActorLocation()));
	const double Angle = FMath::DegreesToRadians(Me->GetControlRotation().Yaw);
	const FVector2D F(FMath::Cos(Angle), FMath::Sin(Angle)), R(-F.Y, F.X);
	const double Size = Wide / 26.0;
	for (int32 i = 0; i < 9; ++i)
	{
		const double T = i / 8.0;
		const FVector2D A = P + F * Size * (1.0 - 1.8 * T) - R * Size * 0.75 * T, B = P + F * Size * (1.0 - 1.8 * T) + R * Size * 0.75 * T;
		DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(1, 1, 1), Size * 0.26f);
	}
	Dot(P, Size * 0.42f, Blue);
}

// ---------------------------------------------------------------- the glass

void ABKHUD::DrawPhone(ABKHero* Hero, const ABKDirector* Director)
{
	if (!Hero->Glass)
	{
		return;
	}
	UCanvas* Screen = Canvas;
	UCanvas* Plate = nullptr;
	FVector2D Size;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Hero->Glass, Plate, Size, Context);
	if (!Plate)
	{
		return;
	}
	Canvas = Plate;
	const float W = GlassWide, H = GlassHigh;
	const double Now = GetWorld()->GetRealTimeSeconds();
	const int32 Step = StepNow(Director);
	const ABKTale* Tale = ABKTale::Get(Director);
	const bool bNet = Hero->GetActorLocation().Z > -500.0;

	for (int32 i = 0; i < 16; ++i)
	{
		const float T = i / 15.0f;
		DrawRect(FLinearColor(0.012f + 0.02f * T, 0.02f + 0.018f * T, 0.055f + 0.05f * (1.0f - T)), 0, H * i / 16.0f, W, H / 16.0f + 1.0f);
	}
	// the line at the top
	const int32 Clock = 17 * 60 + 10 + Step * 3 + static_cast<int32>(FMath::Fmod(Now / 60.0, 8.0));
	const FString Hour = FString::Printf(TEXT("%02d:%02d"), (Clock / 60) % 24, Clock % 60);
	auto Head = [&](const FString& Title, const FLinearColor& Back)
	{
		DrawRect(Back, 0, 0, W, 138);
		Text(Title, 34, 66, 30, Paper, false);
	};
	auto Top = [&]()
	{
		Text(Hour, 34, 16, 20, Paper, false);
		const float Power = FMath::Clamp(0.71f - Step * 0.0105f, 0.06f, 1.0f);
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bOn = bNet && i < (Step < 15 ? 1 : Step < 20 ? 2 : 3);
			DrawRect(bOn ? Paper : FLinearColor(1, 1, 1, 0.22f), W - 182 + i * 12, 40 - i * 6, 8, 6 + i * 6);
		}
		Text(bNet ? TEXT("4G") : TEXT("X"), W - 130, 20, 15, bNet ? Paper : Red, false);
		DrawRect(FLinearColor(1, 1, 1, 0.35f), W - 88, 22, 48, 24);
		DrawRect(Power > 0.2f ? Green : Red, W - 86, 24, 44 * Power, 20);
		DrawRect(Paper, W - 39, 29, 4, 10);
	};
	auto Foot = [&](const TCHAR* Words)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.55f), 0, H - 70, W, 70);
		Text(Words, W * 0.5f, H - 52, 16, Grey, true, false);
	};

	const bool bRings = Tale && !Tale->GetCaller().IsEmpty();
	if (bRings || !Hero->PhoneName.IsEmpty())
	{
		// a call
		const FString Name = bRings ? Tale->GetCaller() : Hero->PhoneName;
		const float Beat = 0.5f + 0.5f * FMath::Sin(static_cast<float>(FMath::Fmod(Now, 100.0)) * 5.0f);
		for (int32 i = 3; i >= 0; --i)
		{
			const float R = 96.0f + i * (bRings || !Hero->bPhoneTalks ? 16.0f + 12.0f * Beat : 10.0f);
			for (int32 k = 0; k < 24; ++k)
			{
				const float V = (k - 11.5f) / 12.0f, Half = FMath::Sqrt(FMath::Max(0.0f, 1.0f - V * V)) * R;
				DrawRect(i == 0 ? FLinearColor(0.16f, 0.22f, 0.34f) : FLinearColor(0.3f, 0.45f, 0.8f, 0.10f), W * 0.5f - Half, 400 + V * R, Half * 2.0f, R / 12.0f + 1.0f);
			}
		}
		Text(Name.Left(1).ToUpper(), W * 0.5f, 338, 72, Paper, true);
		Text(Name, W * 0.5f, 590, 34, Paper, true);
		const int32 Spoke = static_cast<int32>(Now - Hero->PhoneAt);
		Text(bRings ? FString(TEXT("Входящий звонок")) : Hero->bPhoneTalks ? FString::Printf(TEXT("%02d:%02d"), Spoke / 60, Spoke % 60) : FString(TEXT("Вызов...")), W * 0.5f, 650, 22, bRings ? Green : Grey, true, false);
		DrawRect(bRings ? Green : Red, W * 0.5f - 130, 940, 260, 92);
		Text(bRings ? TEXT("Ответить") : TEXT("Завершить"), W * 0.5f, 966, 24, FLinearColor::White, true);
		Top();
		Foot(bRings ? TEXT("ЛКМ ответить") : TEXT("ЛКМ завершить"));
	}
	else if (Hero->PhonePage == 0)
	{
		Text(Hour, W * 0.5f, 120, 86, Paper, true);
		Text(TEXT("Ташкент, суббота"), W * 0.5f, 262, 20, Grey, true, false);
		// what to do now
		const FString Goal = Director->GetObjective();
		if (!Goal.IsEmpty())
		{
			DrawRect(FLinearColor(1, 1, 1, 0.07f), 30, 320, W - 60, 128);
			DrawRect(Warm, 30, 320, 5, 128);
			Text(TEXT("Задание"), 54, 332, 15, Warm, false);
			Block(Goal, 54, 362, W - 120, 20, Paper, false);
		}
		static const TCHAR* const Names[6] = { TEXT("Карта"), TEXT("Звонки"), TEXT("Сообщения"), TEXT("Задания"), TEXT("Фонарь"), TEXT("Заметки") };
		static const TCHAR* const Signs[6] = { TEXT("К"), TEXT("З"), TEXT("С"), TEXT("!"), TEXT("Ф"), TEXT("Л") };
		static const FLinearColor Backs[6] = { FLinearColor(0.05f, 0.36f, 0.85f), FLinearColor(0.05f, 0.50f, 0.18f), FLinearColor(0.05f, 0.42f, 0.48f), FLinearColor(0.62f, 0.34f, 0.03f), FLinearColor(0.34f, 0.34f, 0.38f), FLinearColor(0.55f, 0.42f, 0.10f) };
		Hero->PhoneRows = 6;
		const int32 Mail = Came(TEXT("Сообщения"), Step).Num();
		for (int32 i = 0; i < 6; ++i)
		{
			const float X = 46 + (i % 3) * 172, Y = 520 + (i / 3) * 232;
			const bool bPick = Hero->PhonePick == i;
			if (bPick)
			{
				DrawRect(FLinearColor(1, 1, 1, 0.9f), X - 7, Y - 7, 154, 154);
			}
			DrawRect(Backs[i], X, Y, 140, 140);
			DrawRect(FLinearColor(1, 1, 1, 0.08f), X, Y, 140, 62);
			Text(Signs[i], X + 70, Y + 28, 50, FLinearColor::White, true);
			Text(Names[i], X + 70, Y + 150, 17, bPick ? Warm : Paper, true, false);
			if (i == 2 && Mail > 0)
			{
				DrawRect(Red, X + 108, Y - 12, 44, 38);
				Text(FString::FromInt(Mail), X + 130, Y - 8, 18, FLinearColor::White, true);
			}
		}
		Top();
		Foot(TEXT("колесо выбрать   ЛКМ открыть   ПКМ убрать"));
	}
	else if (Hero->PhonePage == 1)
	{
		DrawChart(Director, Hero, 0, 0, W, H - 150, Hero->bPhoneFar ? 560000.0 : 62000.0, false);
		// the next turn
		FString Turn = TEXT("Прямо к цели");
		double Far = 0.0;
		for (int32 i = 1; i + 1 < Trail.Num(); ++i)
		{
			const FVector2D A = Trail[i] - Trail[i - 1], B = Trail[i + 1] - Trail[i];
			Far += A.Size();
			const double Side = FMath::RadiansToDegrees(FMath::Atan2(FVector2D::CrossProduct(A, B), FVector2D::DotProduct(A, B)));
			if (FMath::Abs(Side) > 36.0 && Far > 900.0)
			{
				Turn = FString::Printf(TEXT("Через %d м %s"), FMath::RoundToInt(Far / 1000.0) * 10, Side > 0.0 ? TEXT("направо") : TEXT("налево"));
				break;
			}
		}
		DrawRect(FLinearColor(0.01f, 0.10f, 0.28f, 0.92f), 0, 0, W, 128);
		Text(Trail.IsEmpty() ? (bNet ? TEXT("Цели пока нет") : TEXT("Нет сигнала GPS")) : *Turn, 30, 64, 27, Paper, false);
		DrawRect(FLinearColor(0.02f, 0.025f, 0.04f), 0, H - 150, W, 150);
		if (Trail.Num())
		{
			Text(WayLong > 100000.0 ? FString::Printf(TEXT("%.1f км"), WayLong / 100000.0) : FString::Printf(TEXT("%d м"), FMath::RoundToInt(WayLong / 100.0)), 30, H - 138, 30, Green, false);
			Text(FString::Printf(TEXT("пешком %d мин"), FMath::Max(1, FMath::RoundToInt(WayLong / 100.0 / 85.0))), 250, H - 128, 19, Grey, false, false);
		}
		Hero->PhoneRows = 1;
		Top();
		Text(TEXT("ЛКМ масштаб   ПКМ назад"), W * 0.5f, H - 46, 16, Grey, true, false);
	}
	else
	{
		Head(Hero->PhonePage == 2 ? TEXT("Звонки") : Hero->PhonePage == 3 ? TEXT("Сообщения") : Hero->PhonePage == 4 ? TEXT("Задания") : TEXT("Заметки"), FLinearColor(0.03f, 0.05f, 0.09f));
		if (Hero->PhonePage == 2)
		{
			const TArray<TArray<FString>> Known = Came(TEXT("Контакты"), Step);
			Hero->PhoneRows = Known.Num();
			for (int32 i = 0; i < Known.Num(); ++i)
			{
				const float Y = 158 + i * 104;
				const bool bPick = Hero->PhonePick == i;
				DrawRect(bPick ? FLinearColor(0.10f, 0.22f, 0.45f) : FLinearColor(1, 1, 1, 0.04f), 16, Y, W - 32, 94);
				DrawRect(FLinearColor(0.16f, 0.22f, 0.34f), 32, Y + 13, 68, 68);
				Text(Known[i][1].Left(1), 66, Y + 22, 30, Paper, true);
				Text(Known[i][1], 122, Y + 14, 23, Paper, false);
				Text(Known[i].IsValidIndex(2) ? Known[i][2] : FString(), 122, Y + 52, 15, Grey, false, false);
			}
			Foot(TEXT("ЛКМ позвонить   ПКМ назад"));
		}
		else if (Hero->PhonePage == 3)
		{
			const TArray<TArray<FString>> Mail = Came(TEXT("Сообщения"), Step);
			Hero->PhoneRows = Mail.Num();
			float Y = 158;
			for (int32 i = FMath::Min(Hero->PhonePick, FMath::Max(0, Mail.Num() - 1)); i < Mail.Num() && Y < H - 190; ++i)
			{
				// the newest first
				const TArray<FString>& It = Mail[Mail.Num() - 1 - i];
				const FString Words = It.IsValidIndex(2) ? It[2] : FString();
				const float Tall = 62 + 30 * FMath::CeilToInt(Words.Len() / 34.0f);
				DrawRect(FLinearColor(1, 1, 1, 0.07f), 20, Y, W - 40, Tall);
				Text(It[1], 40, Y + 10, 19, Warm, false);
				Block(Words, 40, Y + 42, W - 88, 19, Paper, false);
				Y += Tall + 14;
			}
			Foot(TEXT("колесо листать   ПКМ назад"));
		}
		else if (Hero->PhonePage == 4)
		{
			const TArray<FBKTask>& All = FBKTask::All();
			const int32 Here = Tale ? Step : FMath::Max(0, Step - 1);
			const int32 Chapter = All.IsValidIndex(Here) ? All[Here].Chapter : 1;
			Hero->PhoneRows = 1;
			Text(FString::Printf(TEXT("Глава %d. %s"), Chapter, *FBKTask::Chapter_(Chapter)), 30, 156, 21, Warm, false);
			for (int32 i = 0; i < 10 && All.IsValidIndex((Chapter - 1) * 10 + i); ++i)
			{
				const int32 Id = (Chapter - 1) * 10 + i;
				const float Y = 212 + i * 88;
				const bool bDone = Id < Here, bNow = Id == Here;
				DrawRect(bNow ? FLinearColor(0.10f, 0.22f, 0.45f) : FLinearColor(1, 1, 1, 0.04f), 16, Y, W - 32, 78);
				DrawRect(bDone ? Green : bNow ? Warm : FLinearColor(1, 1, 1, 0.15f), 16, Y, 6, 78);
				Text(FString::Printf(TEXT("%d.%d"), Chapter, i + 1), 40, Y + 24, 20, bDone ? Green : bNow ? Warm : Grey, false);
				Text(bDone || bNow ? *All[Id].Title : TEXT("?"), 116, Y + 24, 20, bNow ? Paper : Grey, false, false);
			}
			Foot(TEXT("ПКМ назад"));
		}
		else
		{
			const TArray<FString>& Pages = BKStory::Part(TEXT("Листы"));
			Hero->PhoneRows = 6;
			float Y = 158;
			for (int32 i = Hero->PhonePick; i < Pages.Num() && Y < H - 200; ++i)
			{
				FString Name, Words;
				Pages[i].Split(TEXT("|"), &Name, &Words);
				const bool bHas = Director->Save && (Director->Save->Pages & (1 << i));
				const float Tall = bHas ? 62 + 29 * FMath::CeilToInt(Words.Len() / 36.0f) : 66;
				DrawRect(FLinearColor(1, 1, 1, 0.06f), 20, Y, W - 40, Tall);
				Text(bHas ? Name.TrimStartAndEnd() : FString::Printf(TEXT("Лист %d не найден"), i + 1), 40, Y + 12, 19, bHas ? Warm : Grey, false);
				if (bHas)
				{
					Block(Words.TrimStartAndEnd(), 40, Y + 44, W - 88, 18, Paper, false);
				}
				Y += Tall + 14;
			}
			Foot(TEXT("колесо листать   ПКМ назад"));
		}
		Top();
	}
	Canvas = Screen;
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
}

// ---------------------------------------------------------------- the chapter on the screen

void ABKHUD::DrawTale(const ABKDirector* Director, float W, float H, float S)
{
	const TArray<FBKTask>& All = FBKTask::All();
	const ABKTale* Tale = ABKTale::Get(Director);
	const ABKEvening* Evening = ABKEvening::Get(Director);
	const int32 Here = Tale ? Tale->GetStep() : Evening && Evening->IsActive() ? Evening->GetSub() - 1 : -1;
	if (!All.IsValidIndex(Here) || Director->bVictory)
	{
		return;
	}
	const FBKTask& Task = All[Here];
	for (int32 i = 0; i < 5; ++i)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.075f), 34 * S, 30 * S, (290 + i * 30) * S, 84 * S);
	}
	Text(FString::Printf(TEXT("Глава %d. %s"), Task.Chapter, *FBKTask::Chapter_(Task.Chapter)), 48 * S, 36 * S, 13, FLinearColor(0.75f, 0.77f, 0.8f), false, false);
	Text(FString::Printf(TEXT("%d.%d  %s"), Task.Chapter, Task.Number, *Task.Title), 48 * S, 58 * S, 17, FLinearColor(1.0f, 0.88f, 0.66f), false);
	for (int32 i = 0; i < 10; ++i)
	{
		const bool bDone = i + 1 < Task.Number, bNow = i + 1 == Task.Number;
		DrawRect(bDone ? FLinearColor(0.5f, 0.8f, 0.45f) : bNow ? FLinearColor(1.0f, 0.78f, 0.36f) : FLinearColor(1, 1, 1, 0.2f), (48 + i * 29) * S, 94 * S, 25 * S, 5 * S);
	}

	const ABKHero* Me = Director->GetHero();
	if (!Me)
	{
		return;
	}
	// things of the task
	for (TActorIterator<ABKSpot> It(GetWorld()); It; ++It)
	{
		const float Far = static_cast<float>(FVector::Dist(It->GetUsePoint(), Me->GetActorLocation()));
		if (It->IsDone() || Far > 9000.0f)
		{
			continue;
		}
		const FVector P = Project(It->GetUsePoint() + FVector(0, 0, 40));
		if (P.Z > 0.0f)
		{
			for (int32 i = 0; i < 7; ++i)
			{
				const float Half = (3.5f - FMath::Abs(i - 3)) * 2.0f * S;
				DrawRect(FLinearColor(1.0f, 0.78f, 0.36f, 0.95f), P.X - Half, P.Y + (i - 3) * 2.0f * S, Half * 2.0f, 2.2f * S);
			}
			if (Far < 1500.0f && Me->Near.Get() != *It)
			{
				Text(It->GetText(), P.X, P.Y - 30 * S, 11, FLinearColor(1.0f, 0.86f, 0.55f), true);
			}
			if (It->GetProgress() > 0.0f && Far < 600.0f)
			{
				Bar(W * 0.5f - 150 * S, H * 0.66f, 300 * S, 9 * S, It->GetProgress(), FLinearColor(1.0f, 0.78f, 0.36f));
			}
		}
	}
	for (TActorIterator<ABKSoldier> It(GetWorld()); It; ++It)
	{
		const float Far = static_cast<float>(FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()));
		const FVector P = Far < 1600.0f ? Project(It->GetActorLocation() + FVector(0, 0, 122)) : FVector::ZeroVector;
		if (P.Z > 0.0f)
		{
			Text(It->GetRank(), P.X, P.Y, 9, FLinearColor(0.55f, 0.85f, 0.5f, FMath::GetMappedRangeValueClamped(FVector2f(500.0f, 1600.0f), FVector2f(0.9f, 0.0f), Far)), true, false);
		}
	}
	if (Tale && !Tale->GetCaller().IsEmpty() && !Me->IsPhoneOut())
	{
		const float Beat = 0.6f + 0.4f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 100.0)) * 7.0f);
		DrawRect(FLinearColor(0.02f, 0.10f, 0.04f, 0.85f), W - 420 * S, 110 * S, 386 * S, 96 * S);
		DrawRect(FLinearColor(0.16f, 0.72f, 0.32f, Beat), W - 420 * S, 110 * S, 5 * S, 96 * S);
		Text(TEXT("Телефон звонит"), W - 398 * S, 120 * S, 13, FLinearColor(0.6f, 0.9f, 0.65f), false, false);
		Text(Tale->GetCaller(), W - 398 * S, 142 * S, 21, FLinearColor::White, false);
		Text(TEXT("Tab достать телефон, ЛКМ ответить"), W - 398 * S, 176 * S, 11, FLinearColor(0.7f, 0.72f, 0.75f), false, false);
	}
	// behind the wheel the navigator stands on the panel
	if (Me->GetCar())
	{
		DrawRect(FLinearColor(0, 0, 0, 0.8f), 46 * S, H - 680 * S, 288 * S, 308 * S);
		DrawChart(Director, Me, 50 * S, H - 676 * S, 280 * S, 264 * S, 70000.0, false);
		Text(WayLong > 100000.0 ? FString::Printf(TEXT("%.1f км до цели"), WayLong / 100000.0) : FString::Printf(TEXT("%d м до цели"), FMath::RoundToInt(WayLong / 100.0)), 190 * S, H - 404 * S, 14, FLinearColor(0.5f, 0.9f, 0.55f), true);
	}
}
