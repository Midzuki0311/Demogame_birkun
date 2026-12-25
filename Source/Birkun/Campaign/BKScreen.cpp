// Bir kun: what is written and drawn over the game

#include "BKCampaign.h"

#include "BKNet.h"
#include "BKPeople.h"
#include "BKRide.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

// ---------------------------------------------------------------- HUD

void ABKHUD::Text(const FString& InText, float X, float Y, int32 Size, const FLinearColor& Color, bool bCenter, bool bBold)
{
	if (!Font)
	{
		// own letters lie next to the story as usual files
		const FString Folder = FPaths::ProjectContentDir() / TEXT("Text/");
		if (FPaths::FileExists(Folder + TEXT("FiraSansCondensed-SemiBold.ttf")))
		{
			Font = NewObject<UFont>(this);
			Font->FontCacheType = EFontCacheType::Runtime;
			FTypeface& Face = Font->GetMutableInternalCompositeFont().DefaultTypeface;
			Face.AppendFont(FName("Bold"), Folder + TEXT("FiraSansCondensed-SemiBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			Face.AppendFont(FName("Regular"), Folder + TEXT("FiraSansCondensed-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			Face.AppendFont(FName("Title"), Folder + TEXT("FiraSansExtraCondensed-ExtraBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			bOwnFont = true;
		}
		else
		{
			Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
		}
		if (!Font && GEngine)
		{
			Font = GEngine->GetLargeFont();
		}
	}
	if (!Font)
	{
		return;
	}
	const FSlateFontInfo Info = FontOf(Size, bBold);
	const float TextW = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, Info).X;
	FCanvasTextItem Item(FVector2D(bCenter ? X - TextW * 0.5f : X, Y), FText::FromString(InText), Font, Color);
	Item.SlateFontInfo = Info;
	Item.BlendMode = SE_BLEND_Translucent;
	if (!bInk)
	{
		Item.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f * Color.A), FVector2D(1.5f, 1.5f));
	}
	Canvas->DrawItem(Item);
}

/** The real size of the letters, so that they stay sharp */
FSlateFontInfo ABKHUD::FontOf(int32 Size, bool bBold) const
{
	return FSlateFontInfo(Font, FMath::Max(6.0f, Canvas->SizeY / 1080.0f * Size * (bOwnFont ? 1.08f : bBold ? 0.98f : 0.94f)), bOwnFont && Size >= 38 ? FName("Title") : bBold ? FName("Bold") : FName("Regular"));
}

void ABKHUD::Bar(float X, float Y, float W, float H, float Percent, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X - 2, Y - 2, W + 4, H + 4);
	DrawRect(Color, X, Y, W * FMath::Clamp(Percent, 0.0f, 1.0f), H);
}

void ABKHUD::DrawHUD()
{
	Super::DrawHUD();
	ABKDirector* Director = ABKDirector::Get(this);
	if (!Canvas || !Director)
	{
		return;
	}
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	const float S = H / 1080.0f;
	const FLinearColor White(0.95f, 0.95f, 0.92f);
	const double Now = GetWorld()->GetRealTimeSeconds();
	const ABKHero* Flyer = Director->GetHero();

	if (DrawScreen(Director))
	{
		return;
	}

	// the city plan is made from open data, its licence asks for this line
	if (Director->bVictory || GetWorld()->GetTimeSeconds() < 14.0f)
	{
		Text(TEXT("План города: © OpenStreetMap contributors (ODbL)"), W * 0.5f, H - 34.0f * S, 10, FLinearColor(0.75f, 0.77f, 0.8f, 0.9f), true);
	}

	if (Flyer && Flyer->IsFlying())
	{
		const FVector At = Flyer->GetActorLocation();
		Text(FString::Printf(TEXT("НОКЛИП    скорость %.0f м/с    высота %.0f м    место %.0f, %.0f"), Flyer->GetFlySpeed() / 100.0f, At.Z / 100.0f, At.X / 100.0f, -At.Y / 100.0f), W * 0.5f, 40 * S, 14, FLinearColor(1.0f, 0.8f, 0.45f), true);
		Text(TEXT("W A S D лететь   Пробел / Ctrl вверх, вниз   Shift быстрее   колесо скорость   Tab следующее место   T фонарь   N выйти"), W * 0.5f, H - 70 * S, 12, White, true, false);
		if (Now < Flyer->NoteUntil)
		{
			Text(Flyer->Note, W * 0.5f, H * 0.2f, 24, White, true);
		}
		return;
	}
	DrawTalk(Director);

	// objective and message
	DrawCompass(Director, W, S);
	const FString Goal = Director->GetObjective();
	if (!Goal.IsEmpty())
	{
		Text(Goal, W * 0.5f, 92 * S, 16, White, true);
	}
	if (Now < Director->MessageUntil)
	{
		const float Left = static_cast<float>(Director->MessageUntil - Now);
		const float Fade = FMath::Clamp(Left / 0.8f, 0.0f, 1.0f);
		const float Wide = WidthOf(Director->Message, 30) + 160 * S;
		for (int32 i = 0; i < 6; ++i)
		{
			const float Part = Wide * (0.5f + i * 0.1f);
			DrawRect(FLinearColor(0, 0, 0, 0.10f * Fade), W * 0.5f - Part * 0.5f, H * 0.225f, Part, 74 * S);
		}
		DrawRect(FLinearColor(0.78f, 0.06f, 0.04f, Fade), W * 0.5f - 46 * S, H * 0.225f + 72 * S, 92 * S, 3 * S);
		Text(Director->Message, W * 0.5f, H * 0.235f, 30, FLinearColor(1.0f, 0.88f, 0.66f, Fade), true);
	}

	// objective marker
	if (!Director->bVictory && !Director->bFinale && !Director->ObjectiveLocation.IsZero())
	{
		const FVector P = Project(Director->ObjectiveLocation + FVector(0, 0, 350));
		if (P.Z > 0.0f && P.X > 30.0f && P.X < W - 30.0f)
		{
			const float Y = FMath::Clamp(P.Y, 150.0f * S, H * 0.8f);
			for (int32 i = 0; i < 7; ++i)
			{
				const float Half = (3.5f - FMath::Abs(i - 3)) * 2.6f * S;
				DrawRect(FLinearColor(1.0f, 0.78f, 0.36f, 0.95f), P.X - Half, Y + (i - 3) * 2.6f * S, Half * 2.0f, 2.8f * S);
			}
		}
	}

	// pages of the diary that are still not read
	if (const ABKHero* Me = Director->GetHero())
	{
		for (TActorIterator<ABKNote> It(GetWorld()); It; ++It)
		{
			if (Director->Save && (Director->Save->Pages & (1 << It->Page)) == 0 && FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < 2600.0f)
			{
				const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 45));
				if (P.Z > 0.0f)
				{
					Text(TEXT("Лист дневника"), P.X, P.Y, 10, FLinearColor(1.0f, 0.86f, 0.55f), true);
				}
			}
		}
	}

	// the team: players first, then friends who go by themselves
	const ABKHero* Own = Director->GetHero();
	float Y = H - 352.0f * S;
	auto Row = [&](const FString& Name, const FLinearColor& Color, const FVector& At, bool bDown, bool bDead, float Health, float Help)
	{
		const FLinearColor Red(1.0f, 0.3f, 0.25f);
		DrawRect(FLinearColor(0, 0, 0, 0.30f), 34 * S, Y - 4 * S, 214 * S, 42 * S);
		DrawRect(Color, 34 * S, Y - 4 * S, 3 * S, 42 * S);
		Text(Name + (bDead ? TEXT(" погиб") : bDown ? TEXT(" ранен!") : TEXT("")), 40 * S, Y, 12, bDown || bDead ? Red : White, false);
		Bar(40 * S, Y + 22 * S, 190 * S, 7 * S, bDead ? 0.0f : bDown ? FMath::Max(Help, 0.02f) : Health, bDown ? White : Color);
		Y += 48 * S;
		const FVector P = Project(At + FVector(0, 0, 118));
		const float Far = Own ? static_cast<float>(FVector::Dist(At, Own->GetActorLocation())) : 0.0f;
		if (P.Z > 0.0f && !bDead && !(Own && Own->GetCar()) && (Far < 4500.0f || bDown))
		{
			Text(Name, P.X, P.Y, 10, FLinearColor(Color.R, Color.G, Color.B, FMath::GetMappedRangeValueClamped(FVector2f(2500.0f, 4500.0f), FVector2f(1.0f, 0.25f), Far)), true);
			if (bDown)
			{
				Text(TEXT("Подойдите, чтобы поднять"), P.X, P.Y + 20 * S, 10, FLinearColor(1, 0.35f, 0.3f), true);
			}
		}
	};
	for (const ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && It != Own && It->GetPerson() >= 0)
		{
			Row(It->GetNick(), It->GetColor(), It->GetActorLocation(), It->IsDown(), It->IsDead(), It->GetHPPercent(), It->GetHelp());
		}
	}
	for (const ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It))
		{
			Row(It->GetFriendName(), It->GetFriendColor(), It->GetActorLocation(), It->IsDown(), false, It->GetHPPercent(), It->GetRevivePercent());
		}
	}

	if (const ABKHero* Hero = Director->GetHero())
	{
		DrawGuns(Hero, W, H, S);
		if (Hero->IsDead())
		{
			Text(Director->GetHumans() > 1 ? TEXT("Вы погибли. Друзья скоро вернут вас") : TEXT("Вы погибли"), W * 0.5f, H * 0.42f, 26, FLinearColor(1, 0.3f, 0.25f), true);
		}
		else if (Hero->IsDown())
		{
			Text(Hero->GetHelp() > 0.0f ? TEXT("Вас поднимают") : TEXT("Вы ранены. Ждите друга и отстреливайтесь"), W * 0.5f, H * 0.42f, 20, FLinearColor(1, 0.45f, 0.35f), true);
			Bar(W * 0.5f - 160 * S, H * 0.42f + 44 * S, 320 * S, 8 * S, Hero->GetHelp() > 0.0f ? Hero->GetHelp() : Hero->GetBleed(), Hero->GetHelp() > 0.0f ? White : FLinearColor(0.85f, 0.1f, 0.08f));
		}
		if (Hero->IsInMetro())
		{
			DrawMetro(Hero, W, H, S);
		}
	}

	Text(FString::Printf(TEXT("Убито  %d"), Director->Kills), W - 150 * S, 40 * S, 13, FLinearColor(0.75f, 0.76f, 0.74f), false);
}

void ABKHUD::DrawGuns(const ABKHero* Hero, float W, float H, float S)
{
	const FLinearColor White(0.95f, 0.95f, 0.92f), Grey(0.62f, 0.63f, 0.62f), Blue(0.35f, 0.85f, 1.0f);
	const double Now = GetWorld()->GetRealTimeSeconds();
	const FBKGun* Gun = Hero->GetGun();
	ABKCar* Car = Hero->GetCar();

	// pain at the edges of the screen, stronger on the side of the hit
	if (Hero->Hurt > 0.01f || Hero->GetHPPercent() < 0.25f)
	{
		const float Force = FMath::Max(Hero->Hurt, Hero->GetHPPercent() < 0.25f ? 0.28f + 0.1f * FMath::Sin(static_cast<float>(FMath::Fmod(Now, 100.0)) * 5.0f) : 0.0f);
		for (int32 i = 0; i < 10; ++i)
		{
			const float Wide = W * 0.012f * (i + 1);
			const FLinearColor Red(0.45f, 0.0f, 0.0f, 0.055f * Force);
			DrawRect(Red, 0, 0, Wide, H);
			DrawRect(Red, W - Wide, 0, Wide, H);
			DrawRect(Red, 0, 0, W, Wide * 0.6f);
			DrawRect(Red, 0, H - Wide * 0.6f, W, Wide * 0.6f);
		}
	}

	// where the blow came from
	if (Hero->Hurt > 0.05f)
	{
		const FVector Way = Hero->HurtFrom - Hero->GetActorLocation();
		const float Angle = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Hero->GetControlRotation().Yaw, Way.Rotation().Yaw));
		const float R = 170.0f * S;
		for (int32 i = -5; i <= 5; ++i)
		{
			const float A = Angle + i * 0.045f;
			const float X = W * 0.5f + FMath::Sin(A) * R, Y = H * 0.5f - FMath::Cos(A) * R;
			DrawLine(X, Y, W * 0.5f + FMath::Sin(A) * (R + 16 * S), H * 0.5f - FMath::Cos(A) * (R + 16 * S), FLinearColor(0.85f, 0.06f, 0.04f, Hero->Hurt * (1.0f - FMath::Abs(i) / 6.0f)), 5.0f * S);
		}
	}

	// the glass of the scope
	if (Hero->bScoped)
	{
		const float R = H * 0.46f, CX = W * 0.5f, CY = H * 0.5f, Row = FMath::Max(2.0f, H / 260.0f);
		for (float Y = 0.0f; Y < H; Y += Row)
		{
			const float D = FMath::Abs(Y + Row * 0.5f - CY);
			const float Half = D < R ? FMath::Sqrt(R * R - D * D) : 0.0f;
			DrawRect(FLinearColor(0, 0, 0, 1), 0, Y, CX - Half, Row + 1.0f);
			DrawRect(FLinearColor(0, 0, 0, 1), CX + Half, Y, W - CX - Half, Row + 1.0f);
		}
		DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - R, CY - 0.75f, R * 2.0f, 1.5f);
		DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - 0.75f, CY - R, 1.5f, R * 2.0f);
		for (int32 i = 1; i < 5; ++i)
		{
			DrawRect(FLinearColor(0, 0, 0, 0.9f), CX - 9.0f * S, CY + i * R * 0.12f, 18.0f * S, 1.5f);
		}
	}
	else if (!Car && !Hero->IsDead() && !Hero->IsInMetro() && Hero->AimAlpha < 0.55f)
	{
		const float Gap = (7.0f + (Gun ? Gun->Spread * 5.5f : 3.0f) + Hero->Bloom * 11.0f + static_cast<float>(Hero->GetVelocity().Size2D()) * 0.018f) * S;
		const float Long = 11.0f * S, Thin = FMath::Max(1.5f, 2.0f * S);
		const FLinearColor Line(0.95f, 0.95f, 0.92f, 0.85f * (1.0f - Hero->AimAlpha * 1.8f));
		DrawRect(Line, W * 0.5f - Gap - Long, H * 0.5f - Thin * 0.5f, Long, Thin);
		DrawRect(Line, W * 0.5f + Gap, H * 0.5f - Thin * 0.5f, Long, Thin);
		DrawRect(Line, W * 0.5f - Thin * 0.5f, H * 0.5f + Gap, Thin, Long);
		DrawRect(Line, W * 0.5f - Thin * 0.5f, H * 0.5f - Gap - Long, Thin, Long);
	}
	if (Hero->HitMark > 0.0f)
	{
		const FLinearColor Mark = Hero->bHitKill ? FLinearColor(1.0f, 0.2f, 0.12f, 1.0f) : Hero->bHitHead ? FLinearColor(1.0f, 0.75f, 0.2f, 1.0f) : White;
		for (const FVector2D Way : { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
		{
			DrawLine(W * 0.5f + Way.X * 8 * S, H * 0.5f + Way.Y * 8 * S, W * 0.5f + Way.X * 17 * S, H * 0.5f + Way.Y * 17 * S, Mark, 2.0f * S);
		}
	}

	// health and breath
	const float HP = Hero->GetHPPercent();
	const FLinearColor Life = HP > 0.5f ? FLinearColor(0.62f, 0.84f, 0.52f) : HP > 0.25f ? FLinearColor(1.0f, 0.65f, 0.12f) : FLinearColor(0.95f, 0.16f, 0.1f);
	for (int32 i = 0; i < 5; ++i)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.085f), 34 * S, H - 136 * S, (300 + i * 26) * S, 92 * S);
	}
	Text(FString::Printf(TEXT("%d"), FMath::CeilToInt32(HP * 100.0f)), 48 * S, H - 130 * S, 34, Life, false);
	Text(Hero->GetNick(), 140 * S, H - 116 * S, 13, White, false);
	// the bar is cut into ten parts
	for (int32 i = 0; i < 10; ++i)
	{
		const float Full = FMath::Clamp(HP * 10.0f - i, 0.0f, 1.0f);
		const float X = (48 + i * 31) * S;
		DrawRect(FLinearColor(1, 1, 1, 0.13f), X, H - 68 * S, 28 * S, 9 * S);
		DrawRect(Life, X, H - 68 * S, 28 * S * Full, 9 * S);
	}
	if (Hero->Stamina < 0.995f)
	{
		DrawRect(FLinearColor(0.75f, 0.78f, 0.8f, 0.9f), 48 * S, H - 54 * S, 307 * S * Hero->Stamina, 3 * S);
	}

	if (Car)
	{
		Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(FMath::Abs(Car->GetKmh()))), W - 190 * S, H - 150 * S, 44, White, true);
		Text(TEXT("км/ч"), W - 190 * S, H - 82 * S, 13, Grey, true);
		Bar(W - 280 * S, H - 52 * S, 180 * S, 6 * S, Car->GetHealth(), Car->GetHealth() > 0.35f ? Blue : FLinearColor(1.0f, 0.3f, 0.15f));
	}
	else
	{
		// what is in the hands
		for (int32 i = 0; i < 5; ++i)
		{
			const float Wide = (330 + i * 26) * S;
			DrawRect(FLinearColor(0, 0, 0, 0.085f), W - 34 * S - Wide, H - 176 * S, Wide, 132 * S);
		}
		const float Edge = W - 48 * S;
		const FString Name = Hero->GetHeldName();
		Text(Name, Edge - WidthOf(Name, 14) * 1.04f, H - 170 * S, 14, FLinearColor(1.0f, 0.86f, 0.6f), false);
		if (Gun)
		{
			const FString Rest = Hero->GetReserve() < 0 ? FString(TEXT("∞")) : FString::FromInt(Hero->GetReserve());
			const float RestWide = WidthOf(Rest, 18);
			Text(Rest, Edge - RestWide * 1.04f, H - 122 * S, 18, Grey, false);
			const FString Now3 = FString::FromInt(Hero->GetMag());
			Text(Now3, Edge - RestWide * 1.04f - 20 * S - WidthOf(Now3, 37) * 1.1f, H - 146 * S, 37, Hero->GetMag() * 4 <= Gun->Mag ? FLinearColor(1.0f, 0.35f, 0.2f) : White, false);
		}
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bHas = i < 2 ? Hero->GetGunIn(i) >= 0 : i == 2 ? Hero->GetGrenades() > 0 : Hero->GetMedkits() > 0;
			const bool bNow = Hero->GetHeld() == i;
			static const TCHAR* const Short[4] = { TEXT("Ствол"), TEXT("Пистолет"), TEXT("Граната"), TEXT("Аптечка") };
			const FString Word = i < 2 ? FString(Short[i]) : FString::Printf(TEXT("%s %d"), Short[i], i == 2 ? Hero->GetGrenades() : Hero->GetMedkits());
			const float X = Edge - (4 - i) * 88 * S + 6 * S, Y = H - 78 * S;
			DrawRect(bNow ? FLinearColor(1.0f, 0.8f, 0.45f, 0.95f) : FLinearColor(1, 1, 1, bHas ? 0.22f : 0.07f), X, Y, 81 * S, 3 * S);
			const FLinearColor Ink = !bHas ? FLinearColor(0.38f, 0.39f, 0.40f) : bNow ? FLinearColor(1.0f, 0.86f, 0.6f) : White;
			Text(FString::FromInt(i + 1), X, Y + 5 * S, 10, FLinearColor(Ink.R, Ink.G, Ink.B, 0.6f), false);
			Text(Word, X + 13 * S, Y + 5 * S, 10, Ink, false, false);
		}

		// abilities: a tile fills up while it gets ready
		static const TCHAR* const Keys[3] = { TEXT("Z"), TEXT("X"), TEXT("C") };
		static const TCHAR* const Names[3] = { TEXT("Рывок"), TEXT("Приманка"), TEXT("Адреналин") };
		for (int32 i = 0; i < 3; ++i)
		{
			const float X = W * 0.5f + (i - 1) * 118 * S - 27 * S, Y = H - 112 * S, Side = 54 * S;
			const float Ready = Hero->GetAbilityReady(i);
			DrawRect(FLinearColor(0, 0, 0, 0.45f), X, Y, Side, Side);
			DrawRect(Ready >= 1.0f ? FLinearColor(0.24f, 0.55f, 0.66f, 0.75f) : FLinearColor(0.35f, 0.38f, 0.4f, 0.55f), X, Y + Side * (1.0f - Ready), Side, Side * Ready);
			Text(Keys[i], X + Side * 0.5f, Y + 9 * S, 21, Ready >= 1.0f ? White : Grey, true);
			Text(Names[i], X + Side * 0.5f, Y + Side + 6 * S, 11, Ready >= 1.0f ? White : Grey, true, false);
		}
		if (Hero->Near.IsValid() && !Hero->IsInMetro())
		{
			Text(Hero->Near->GetPrompt(Hero), W * 0.5f, H * 0.62f, 16, FLinearColor(1.0f, 0.86f, 0.55f), true);
		}
	}
	if (Now < Hero->NoteUntil)
	{
		Text(Hero->Note, W * 0.5f, H * 0.7f, 14, White, true);
	}
	if (GetWorld()->GetTimeSeconds() < 26.0f && !Car)
	{
		Text(TEXT("Shift бег   Ctrl присесть   ПКМ прицел   R перезарядка   V толкнуть   G выбросить   E взять / сесть / метро   1-4, Q, колесо: оружие   T фонарь   N ноклип   Esc меню"), W * 0.5f, H - 168.0f * S, 11, FLinearColor(0.85f, 0.87f, 0.88f), true, false);
	}
	if (Hero->Dark > 0.0f)
	{
		DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Hero->Dark / 0.8f, 0.0f, 1.0f)), 0, 0, W, H);
	}
}

void ABKHUD::DrawMetro(const ABKHero* Hero, float W, float H, float S)
{
	const int32 Count = Hero->Stations.Num();
	const float Wide = 620.0f * S, X = W * 0.5f - Wide * 0.5f, Y = H * 0.18f;
	DrawRect(FLinearColor(0.01f, 0.015f, 0.025f, 0.9f), X, Y, Wide, 520.0f * S);
	Text(BKStory::Word(TEXT("Название метро"), TEXT("Метро")), W * 0.5f, Y + 18 * S, 20, FLinearColor(1.0f, 0.8f, 0.45f), true);
	Text(TEXT("Вверх / вниз: выбрать    Enter: ехать    E: закрыть"), W * 0.5f, Y + 62 * S, 11, FLinearColor(0.7f, 0.72f, 0.75f), true);
	const int32 First = FMath::Clamp(Hero->Choice - 5, 0, FMath::Max(0, Count - 11));
	for (int32 i = First; i < FMath::Min(Count, First + 11); ++i)
	{
		const ABKMetro* It = Hero->Stations[i];
		if (!IsValid(It))
		{
			continue;
		}
		const float Row = Y + (104 + (i - First) * 35) * S;
		if (i == Hero->Choice)
		{
			DrawRect(FLinearColor(0.12f, 0.22f, 0.34f, 0.95f), X + 20 * S, Row - 4 * S, Wide - 40 * S, 33 * S);
		}
		DrawRect(It->Line, X + 34 * S, Row + 5 * S, 14 * S, 14 * S);
		Text(BKStory::Place(It->Station), X + 64 * S, Row, 14, FLinearColor(0.95f, 0.95f, 0.92f), false);
		const float Far = static_cast<float>(FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation())) / 100000.0f;
		Text(Far < 0.15f ? FString(TEXT("вы здесь")) : FString::Printf(TEXT("%.1f км"), Far), X + Wide - 150 * S, Row, 13, FLinearColor(0.7f, 0.72f, 0.75f), false);
	}
}

/** A strip with the sides of the world, the goal and the friends */
void ABKHUD::DrawCompass(const ABKDirector* Director, float W, float S)
{
	const ABKHero* Hero = Director->GetHero();
	if (!Hero)
	{
		return;
	}
	const float Look = Hero->GetControlRotation().Yaw, Half = 330.0f * S, Top = 44 * S, Open = 80.0f;
	for (int32 i = 0; i < 6; ++i)
	{
		const float Part = Half * (0.55f + i * 0.09f);
		DrawRect(FLinearColor(0, 0, 0, 0.075f), W * 0.5f - Part, Top - 10 * S, Part * 2.0f, 46 * S);
	}
	auto Spot = [&](float Yaw, float& X) -> float
	{
		const float Off = FMath::FindDeltaAngleDegrees(Look, Yaw);
		X = W * 0.5f + Off / Open * Half;
		return FMath::Clamp((1.0f - FMath::Abs(Off) / Open) * 3.0f, 0.0f, 1.0f);
	};
	static const TCHAR* const Sides[8] = { TEXT("В"), TEXT("ЮВ"), TEXT("Ю"), TEXT("ЮЗ"), TEXT("З"), TEXT("СЗ"), TEXT("С"), TEXT("СВ") };
	for (int32 i = 0; i < 24; ++i)
	{
		float X = 0.0f;
		const float Seen = Spot(i * 15.0f, X);
		if (Seen <= 0.0f)
		{
			continue;
		}
		if (i % 3 == 0)
		{
			Text(Sides[i / 3], X, Top - 7 * S, i % 6 == 0 ? 15 : 11, FLinearColor(0.92f, 0.92f, 0.9f, Seen), true);
		}
		else
		{
			DrawRect(FLinearColor(1, 1, 1, 0.4f * Seen), X - 0.75f * S, Top, 1.5f * S, 9 * S);
		}
	}
	auto Mark = [&](const FVector& At, const FLinearColor& Color, float Size)
	{
		float X = 0.0f;
		const FVector Way = At - Hero->GetActorLocation();
		const float Seen = FMath::Max(0.35f, Spot(Way.Rotation().Yaw, X));
		X = FMath::Clamp(X, W * 0.5f - Half, W * 0.5f + Half);
		for (int32 i = 0; i < 5; ++i)
		{
			const float Wide = (5 - i) * Size * S;
			DrawRect(FLinearColor(Color.R, Color.G, Color.B, Seen), X - Wide * 0.5f, Top + (23 + i * 2) * S, Wide, 2.2f * S);
		}
	};
	for (const ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && It != Hero && !It->IsDead())
		{
			Mark(It->GetActorLocation(), It->IsDown() ? FLinearColor(1, 0.15f, 0.1f) : It->GetColor(), 1.8f);
		}
	}
	for (const ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It))
		{
			Mark(It->GetActorLocation(), It->IsDown() ? FLinearColor(1, 0.15f, 0.1f) : It->GetFriendColor(), 1.5f);
		}
	}
	if (!Director->ObjectiveLocation.IsZero() && !Director->bVictory)
	{
		Mark(Director->ObjectiveLocation, FLinearColor(1.0f, 0.78f, 0.36f), 3.4f);
	}
}
