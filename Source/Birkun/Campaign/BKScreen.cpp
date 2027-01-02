// Bir kun: what is written and drawn over the game

#include "BKCampaign.h"

#include "BKNet.h"
#include "BKPeople.h"
#include "BKEvening.h"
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
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"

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

	if (Director->bScene)
	{
		// like in a cinema
		DrawRect(FLinearColor(0, 0, 0, 1), 0, 0, W, H * 0.105f);
		DrawRect(FLinearColor(0, 0, 0, 1), 0, H * 0.895f, W, H * 0.105f);
		DrawTalk(Director);
		Text(TEXT("Пробел: пропустить"), W - 210 * S, H - 60 * S, 11, FLinearColor(0.4f, 0.4f, 0.4f), false, false);
		return;
	}

	if (Flyer && Flyer->Chart > 0)
	{
		DrawMap(Director, Flyer, W, H, S);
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
		Text(FString::Printf(TEXT("ПОЛЁТ    скорость %.0f м/с    высота %.0f м    место %.0f, %.0f"), Flyer->GetFlySpeed() / 100.0f, At.Z / 100.0f, At.X / 100.0f, -At.Y / 100.0f), W * 0.5f, 40 * S, 14, FLinearColor(1.0f, 0.8f, 0.45f), true);
		Text(TEXT("W A S D лететь   Пробел / Ctrl вверх, вниз   Shift быстрее   колесо скорость   Tab следующее место   T фонарь   M карта   K выйти"), W * 0.5f, H - 70 * S, 12, White, true, false);
		if (Now < Flyer->NoteUntil)
		{
			Text(Flyer->Note, W * 0.5f, H * 0.2f, 24, White, true);
		}
		return;
	}
	DrawTalk(Director);

	DrawTale(Director, W, H, S);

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

	// what can be taken from tables and counters
	const ABKEvening* Evening = ABKEvening::Get(Director);
	if (const ABKHero* Me = Evening && Evening->IsActive() && !Evening->IsCalm() ? Director->GetHero() : nullptr)
	{
		for (TActorIterator<ABKPickup> It(GetWorld()); It; ++It)
		{
			const float Far = static_cast<float>(FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()));
			if (Far < 900.0f && Me->Near.Get() != *It)
			{
				const FVector P = Project(It->GetActorLocation() + FVector(0, 0, 14));
				if (P.Z > 0.0f)
				{
					const float Alpha = FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 900.0f), FVector2f(0.9f, 0.0f), Far);
					DrawRect(FLinearColor(1.0f, 0.86f, 0.55f, Alpha), P.X - 2.5f * S, P.Y - 2.5f * S, 5 * S, 5 * S);
					if (Far < 420.0f)
					{
						Text(ABKPickup::ItemName(It->Item), P.X, P.Y - 24 * S, 10, FLinearColor(1.0f, 0.86f, 0.55f, Alpha), true, false);
					}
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

	if (ABKHero* Holder = Director->GetHero())
	{
		if (Holder->IsPhoneOut())
		{
			DrawPhone(Holder, Director);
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
	else if (!Car && !Hero->IsDead() && !Hero->IsInMetro() && !Hero->IsPhoneOut() && Hero->AimAlpha < 0.55f)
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
	if (Hero->GetHigh() > 0.0f)
	{
		Text(TEXT("Насвай"), 48 * S, H - 166 * S, 12, FLinearColor(0.62f, 0.85f, 0.42f), false);
		Bar(118 * S, H - 158 * S, 180 * S, 5 * S, Hero->GetHigh(), FLinearColor(0.45f, 0.72f, 0.25f));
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
	else if (!Hero->IsPhoneOut())
	{
		// what is in the hands
		for (int32 i = 0; i < 5; ++i)
		{
			const float Wide = (400 + i * 26) * S;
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
		if (const FBKBlade* Tool = Hero->GetHeld() == 4 ? Hero->GetBlade() : nullptr)
		{
			// how long it will stand
			const float Part = static_cast<float>(Hero->GetBladeUses()) / FMath::Max(1, Tool->Uses);
			Bar(Edge - 190 * S, H - 112 * S, 186 * S, 7 * S, Part, Part > 0.35f ? White : FLinearColor(1.0f, 0.35f, 0.2f));
			const FString Tip = Tool->Kind == 3 ? TEXT("ЛКМ ударить   ПКМ бросить: отвлечёт их") : FCString::Strcmp(Tool->Model, TEXT("Extinguisher")) == 0 ? TEXT("ЛКМ ударить   ПКМ порошок в глаза") : TEXT("ЛКМ ударить   ПКМ бросить");
			Text(Tip, Edge - WidthOf(Tip, 10) * 1.04f, H - 140 * S, 10, Grey, false, false);
		}
		for (int32 i = 0; i < 5; ++i)
		{
			const bool bHas = i < 2 ? Hero->GetGunIn(i) >= 0 : i == 2 ? Hero->GetGrenades() > 0 : i == 3 ? Hero->GetMedkits() > 0 : Hero->GetBlade() != nullptr;
			const bool bNow = Hero->GetHeld() == i;
			static const TCHAR* const Short[5] = { TEXT("Ствол"), TEXT("Пистолет"), TEXT("Граната"), TEXT("Аптечка"), TEXT("В руке") };
			const FString Word = i < 2 || i == 4 ? FString(Short[i]) : FString::Printf(TEXT("%s %d"), Short[i], i == 2 ? Hero->GetGrenades() : Hero->GetMedkits());
			const float X = Edge - (5 - i) * 84 * S + 6 * S, Y = H - 78 * S;
			DrawRect(bNow ? FLinearColor(1.0f, 0.8f, 0.45f, 0.95f) : FLinearColor(1, 1, 1, bHas ? 0.22f : 0.07f), X, Y, 77 * S, 3 * S);
			const FLinearColor Ink = !bHas ? FLinearColor(0.38f, 0.39f, 0.40f) : bNow ? FLinearColor(1.0f, 0.86f, 0.6f) : White;
			Text(FString::FromInt(i + 1), X, Y + 5 * S, 10, FLinearColor(Ink.R, Ink.G, Ink.B, 0.6f), false);
			Text(Word, X + 13 * S, Y + 5 * S, 10, Ink, false, false);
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
	if (GetWorld()->GetTimeSeconds() < 26.0f && !Car && !Hero->IsPhoneOut())
	{
		Text(TEXT("Shift бег   Ctrl присесть   ПКМ прицел   R перезарядка   V толкнуть   G выбросить   E взять / сесть / метро   1-5, Q, колесо: оружие   X приманка   Tab телефон   T фонарь   M карта   Esc меню"), W * 0.5f, H - 168.0f * S, 11, FLinearColor(0.85f, 0.87f, 0.88f), true, false);
	}
	if (Hero->Dark > 0.0f)
	{
		DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Hero->Dark / 0.8f, 0.0f, 1.0f)), 0, 0, W, H);
	}
}

/** The plan of the lines like the one on the wall of a station */
void ABKHUD::DrawMetro(const ABKHero* Hero, float W, float H, float S)
{
	const float Wide = 1240.0f * S, Tall = 700.0f * S, X = W * 0.5f - Wide * 0.5f, Y = FMath::Max(76.0f * S, H * 0.5f - Tall * 0.5f);
	DrawRect(FLinearColor(0.012f, 0.018f, 0.030f, 0.94f), X, Y, Wide, Tall);
	DrawRect(FLinearColor(0.80f, 0.03f, 0.02f), X, Y, Wide / 3.0f, 5 * S);
	DrawRect(FLinearColor(0.02f, 0.15f, 0.80f), X + Wide / 3.0f, Y, Wide / 3.0f, 5 * S);
	DrawRect(FLinearColor(0.02f, 0.45f, 0.08f), X + Wide * 2.0f / 3.0f, Y, Wide / 3.0f, 5 * S);
	Text(BKStory::Word(TEXT("Название метро"), TEXT("Метро")), X + 34 * S, Y + 24 * S, 22, FLinearColor(1.0f, 0.86f, 0.55f), false);
	Text(TEXT("Стрелки: выбрать станцию    Enter: ехать    E: закрыть"), X + 34 * S, Y + 66 * S, 11, FLinearColor(0.62f, 0.66f, 0.72f), false);
	static const FLinearColor Colors[3] = { FLinearColor(0.86f, 0.05f, 0.03f), FLinearColor(0.05f, 0.24f, 0.95f), FLinearColor(0.04f, 0.55f, 0.12f) };
	static const TCHAR* const Titles[3] = { TEXT("Чиланзарская линия"), TEXT("Узбекистанская линия"), TEXT("Юнусабадская линия") };
	auto Spot = [&](const FVector2f& P) -> FVector2f { return FVector2f(X + Wide * 0.5f + (P.X - 0.75f) * 68.0f * S, Y + Tall * 0.5f + 14 * S - P.Y * 46.0f * S); };
	for (int32 k = 0; k < 3; ++k)
	{
		const TArray<FVector2f> Line = ABKMetro::PlanOf(k);
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			const FVector2f A = Spot(Line[i]), B = Spot(Line[i + 1]);
			FCanvasLineItem Item{ FVector2D(A), FVector2D(B) };
			Item.LineThickness = 7.0f * S;
			Item.SetColor(Colors[k]);
			Item.BlendMode = SE_BLEND_Opaque;
			Canvas->DrawItem(Item);
		}
		DrawRect(Colors[k], X + 36 * S, Y + Tall - (102 - k * 26) * S, 26 * S, 7 * S);
		Text(Titles[k], X + 74 * S, Y + Tall - (111 - k * 26) * S, 11, FLinearColor(0.8f, 0.82f, 0.85f), false);
	}
	auto Dot = [&](const FVector2f& At, float R, const FLinearColor& Color)
	{
		FCanvasNGonItem Item{ FVector2D(At), FVector2D(R, R), 20, Color };
		Canvas->DrawItem(Item);
	};
	static const TCHAR* const Joined[3][2] = { { TEXT("Paxtakor"), TEXT("Alisher Navoiy") }, { TEXT("Amir Temur xiyoboni"), TEXT("Yunus Rajabiy") }, { TEXT("Oybek"), TEXT("Mingoʻrik") } };
	for (const auto& It : Joined)
	{
		FVector2f A, B;
		int32 Line = 0;
		if (ABKMetro::OnPlan(It[0], A, Line) && ABKMetro::OnPlan(It[1], B, Line))
		{
			FCanvasLineItem Item(FVector2D(Spot(A)), FVector2D(Spot(B)));
			Item.LineThickness = 12.0f * S;
			Item.SetColor(FLinearColor(0.75f, 0.76f, 0.78f));
			Canvas->DrawItem(Item);
		}
	}
	const float Beat = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 5.0f);
	for (int32 i = 0; i < Hero->Stations.Num(); ++i)
	{
		const ABKMetro* It = Hero->Stations[i];
		FVector2f P;
		int32 Line = 0;
		if (!IsValid(It) || !ABKMetro::OnPlan(It->Station, P, Line))
		{
			continue;
		}
		const FVector2f At = Spot(P);
		const bool bHere = It == Hero->Metro.Get(), bWant = i == Hero->Choice;
		if (bWant)
		{
			Dot(At, (15 + 3 * Beat) * S, FLinearColor(1.0f, 0.72f, 0.12f));
		}
		Dot(At, 10 * S, FLinearColor(0.01f, 0.015f, 0.025f));
		Dot(At, 7 * S, bHere ? FLinearColor(1.0f, 0.72f, 0.12f) : FLinearColor(0.93f, 0.94f, 0.95f));
		// names do not lie on the lines
		const bool bLeft = Line == 1 && P.Y < -0.5f, bUnder = It->Station == TEXT("Paxtakor") || It->Station == TEXT("Amir Temur xiyoboni"), bOver = It->Station == TEXT("Mustaqillik maydoni") || It->Station == TEXT("Xalqlar doʻstligi") || It->Station == TEXT("Buyuk ipak yoʻli");
		const FString Name = BKStory::Place(It->Station);
		const FLinearColor Ink = bWant ? FLinearColor(1.0f, 0.86f, 0.45f) : FLinearColor(0.86f, 0.88f, 0.9f);
		if (bUnder || bOver)
		{
			Text(Name, At.X, At.Y + (bUnder ? 13 : -32) * S, bWant ? 13 : 11, Ink, true);
		}
		else if (bLeft)
		{
			Text(Name, At.X - (18 + Name.Len() * (bWant ? 8.2f : 7.0f)) * S, At.Y - 10 * S, bWant ? 13 : 11, Ink, false);
		}
		else
		{
			Text(Name, At.X + 18 * S, At.Y - 10 * S, bWant ? 13 : 11, Ink, false);
		}
	}
	if (Hero->Stations.IsValidIndex(Hero->Choice) && IsValid(Hero->Stations[Hero->Choice]))
	{
		const ABKMetro* It = Hero->Stations[Hero->Choice];
		const float Far = static_cast<float>(FVector::Dist2D(It->GetActorLocation(), Hero->GetActorLocation())) / 100000.0f;
		Text(It == Hero->Metro.Get() ? FString(TEXT("Вы здесь")) : FString::Printf(TEXT("%s: %.1f км"), *BKStory::Place(It->Station), Far), X + Wide - 330 * S, Y + 30 * S, 16, FLinearColor(1.0f, 0.86f, 0.45f), false);
	}
}

/** A strip with the sides of the world, the goal and the friends */
/** The plan of the whole city. The first press shows the streets around, the second one everything */
void ABKHUD::LoadChart()
{
	if (!Chart)
	{
		Chart = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Birkun/UI/T_Map15.T_Map15"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Text/map.txt")));
		for (const FString& It : Lines)
		{
			TArray<FString> P;
			It.ParseIntoArray(P, TEXT(" "));
			if (P.Num() > 3)
			{
				FMark& New = Marks.AddDefaulted_GetRef();
				New.bMetro = P[0] == TEXT("M");
				New.At = FVector2D(FCString::Atod(*P[1]), FCString::Atod(*P[2]));
				P.RemoveAt(0, 3);
				New.Name = FString::Join(P, TEXT(" "));
			}
		}
	}
}

void ABKHUD::DrawMap(const ABKDirector* Director, const ABKHero* Me, float W, float H, float S)
{
	LoadChart();
	const bool bAll = Me->Chart == 2;
	const float Side = H - 120.0f * S, Left = (W - Side) * 0.5f, Top = 72.0f * S;
	DrawRect(FLinearColor(0.004f, 0.005f, 0.006f, 0.82f), 0, 0, W, H);
	constexpr double Whole = 1200000.0;		// 12 km
	const double View = bAll ? Whole : 260000.0;
	const FVector Here = Me->GetActorLocation();
	FVector2D Mid = bAll ? FVector2D::ZeroVector : FVector2D(Here);
	const double Edge = (Whole - View) * 0.5;
	Mid.X = FMath::Clamp(Mid.X, -Edge, Edge);
	Mid.Y = FMath::Clamp(Mid.Y, -Edge, Edge);
	if (Chart)
	{
		const float Part = static_cast<float>(View / Whole);
		const float U = static_cast<float>((Mid.X - View * 0.5) / Whole + 0.5), V = static_cast<float>((Mid.Y - View * 0.5) / Whole + 0.5);
		DrawTexture(Chart, Left, Top, Side, Side, U, V, Part, Part, FLinearColor(1.35f, 1.35f, 1.35f), BLEND_Opaque);
	}
	auto Put = [&](const FVector2D& At, FVector2D& Out) -> bool
	{
		Out = FVector2D(Left + ((At.X - Mid.X) / View + 0.5) * Side, Top + ((At.Y - Mid.Y) / View + 0.5) * Side);
		return Out.X > Left + 4 && Out.X < Left + Side - 4 && Out.Y > Top + 4 && Out.Y < Top + Side - 4;
	};
	auto Dot = [&](const FVector2D& P, float R, const FLinearColor& Color)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const float Y = (i - 4) / 4.5f;
			const float Half = FMath::Sqrt(1.0f - Y * Y) * R;
			DrawRect(Color, P.X - Half, P.Y + Y * R - R / 9.0f, Half * 2.0f, R / 4.2f);
		}
	};
	// the way along the streets
	Route(Director, Me);
	for (int32 k = 0; k < 2; ++k)
	{
		for (int32 i = 1; i < Trail.Num(); ++i)
		{
			FVector2D A, B;
			const bool bA = Put(Trail[i - 1], A), bB = Put(Trail[i], B);
			if (bA && bB)
			{
				DrawLine(A.X, A.Y, B.X, B.Y, k ? FLinearColor(0.10f, 0.45f, 1.0f) : FLinearColor(0, 0.02f, 0.08f, 0.9f), (k ? 4.0f : 7.0f) * S);
			}
		}
	}
	FVector2D P;
	TArray<FBox2D> Taken;
	for (const FMark& It : Marks)
	{
		if (Put(It.At, P))
		{
			Dot(P, (It.bMetro ? 8.0f : 5.0f) * S, FLinearColor(0, 0, 0, 0.8f));
			Dot(P, (It.bMetro ? 6.5f : 3.8f) * S, It.bMetro ? FLinearColor(0.16f, 0.45f, 0.95f) : FLinearColor(0.95f, 0.72f, 0.3f));
			if (It.bMetro)
			{
				Text(TEXT("М"), P.X, P.Y - 8.0f * S, 9, FLinearColor::White, true);
			}
			const float Half = WidthOf(It.Name, bAll ? 9 : 13) * 0.5f + 2.0f;
			const FBox2D Room(FVector2D(P.X - Half, P.Y + 9.0f * S), FVector2D(P.X + Half, P.Y + (bAll ? 22.0f : 28.0f) * S));
			if (Taken.ContainsByPredicate([&Room](const FBox2D& Other) { return Other.Intersect(Room); }))
			{
				continue;
			}
			Taken.Add(Room);
			Text(It.Name, P.X, P.Y + 8.0f * S, bAll ? 9 : 13, It.bMetro ? FLinearColor(0.72f, 0.86f, 1.0f) : FLinearColor(1.0f, 0.88f, 0.62f), true);
		}
	}
	if (!Director->bVictory && !Director->ObjectiveLocation.IsZero())
	{
		const bool bIn = Put(FVector2D(Director->ObjectiveLocation), P);
		P.X = FMath::Clamp(P.X, static_cast<double>(Left + 14 * S), static_cast<double>(Left + Side - 14 * S));
		P.Y = FMath::Clamp(P.Y, static_cast<double>(Top + 14 * S), static_cast<double>(Top + Side - 14 * S));
		Dot(P, (10.0f + 2.5f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 5.0f)) * S, FLinearColor(1.0f, 0.2f, 0.1f, 0.9f));
		if (bIn)
		{
			Text(TEXT("Цель"), P.X, P.Y - 34.0f * S, 13, FLinearColor(1.0f, 0.5f, 0.4f), true);
		}
	}
	for (const ABKHero* It : Director->GetHeroes())
	{
		if (IsValid(It) && It != Me && Put(FVector2D(It->GetActorLocation()), P))
		{
			Dot(P, 7.0f * S, It->GetColor());
			Text(It->GetNick(), P.X, P.Y - 28.0f * S, 11, It->GetColor(), true);
		}
	}
	for (const ABKFriend* It : Director->GetFriends())
	{
		if (IsValid(It) && Put(FVector2D(It->GetActorLocation()), P))
		{
			Dot(P, 5.0f * S, It->GetFriendColor());
		}
	}
	if (Put(FVector2D(Here), P))
	{
		const float Yaw = FMath::DegreesToRadians(Me->GetControlRotation().Yaw);
		const FVector2D F(FMath::Cos(Yaw), FMath::Sin(Yaw)), R(-F.Y, F.X);
		for (int32 i = 0; i < 26; ++i)
		{
			const float T = i / 25.0f;
			const FVector2D A = P + F * (17.0f - 30.0f * T) * S + R * T * 11.0f * S, B = P + F * (17.0f - 30.0f * T) * S - R * T * 11.0f * S;
			DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(0.35f, 1.0f, 0.5f), 2.2f * S);
		}
	}
	DrawRect(FLinearColor(0.8f, 0.8f, 0.75f, 0.6f), Left, Top - 2, Side, 2);
	DrawRect(FLinearColor(0.8f, 0.8f, 0.75f, 0.6f), Left, Top + Side, Side, 2);
	Text(bAll ? TEXT("ТАШКЕНТ, ВЕСЬ ГОРОД") : TEXT("КАРТА"), W * 0.5f, 26.0f * S, 22, FLinearColor(0.95f, 0.93f, 0.86f), true);
	Text(bAll ? TEXT("M: убрать карту") : TEXT("M: весь город"), W * 0.5f, H - 38.0f * S, 12, FLinearColor(0.85f, 0.87f, 0.88f), true, false);
	Text(TEXT("© OpenStreetMap contributors"), Left + Side - 200.0f * S, H - 38.0f * S, 9, FLinearColor(0.6f, 0.62f, 0.64f), false, false);
}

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
