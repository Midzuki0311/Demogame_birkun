// Bir kun: names over doors

#include "BKSign.h"

#include "BKGuns.h"
#include "BKNet.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"

ABKSigns::ABKSigns()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABKSigns::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera || Signs.IsEmpty() || !FSlateApplication::IsInitialized() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (Boards.Num() != Signs.Num())
	{
		Boards.SetNum(Signs.Num());
		Papers.SetNum(Signs.Num());
	}
	// letters are written when somebody comes near, some of them in every step
	const FVector Eye = Camera->GetCameraLocation();
	int32 Left = 3;
	for (int32 n = 0; n < FMath::Min(Signs.Num(), 120) && Left > 0; ++n)
	{
		Turn = (Turn + 1) % Signs.Num();
		if (!Boards[Turn] && FVector::DistSquared(Eye, Signs[Turn].At) < FMath::Square(FMath::Max(9000.0f, Signs[Turn].Height * 260.0f)))
		{
			Draw(Turn);
			--Left;
		}
	}
}

bool ABKSigns::Draw(int32 Index)
{
	if (!Font)
	{
		const FString File = FPaths::ProjectContentDir() / TEXT("Text/FiraSansCondensed-SemiBold.ttf");
		if (FPaths::FileExists(File))
		{
			Font = NewObject<UFont>(this);
			Font->FontCacheType = EFontCacheType::Runtime;
			Font->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(FName("Bold"), File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
		else
		{
			Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
		}
	}
	UStaticMesh* Card = BKAsset::Mesh(TEXT("/Game/Birkun/Break/SM_Pane.SM_Pane"));
	UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/Mall/M_Sign.M_Sign"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Font || !Card || !Skin)
	{
		return false;
	}
	const FBKSign& Sign = Signs[Index];
	const FString Words = BKStory::Place(Sign.Text);
	const int32 High = Sign.Height > 90.0f ? 192 : 96;
	const FSlateFontInfo Info(Font, High * 0.60f, FName("Bold"));
	const FVector2D Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words, Info);
	const int32 Wide = FMath::Clamp(FMath::CeilToInt32(Size.X) + 16, 32, 4096);
	UTextureRenderTarget2D* Paper = NewObject<UTextureRenderTarget2D>(this);
	Paper->RenderTargetFormat = RTF_R8;
	Paper->ClearColor = FLinearColor::Black;
	Paper->bAutoGenerateMips = true;
	Paper->Filter = TF_Trilinear;
	Paper->InitAutoFormat(Wide, High);
	Paper->UpdateResourceImmediate(true);
	UCanvas* Canvas = nullptr;
	FVector2D Whole;
	FDrawToRenderTargetContext Context;
	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, Paper, Canvas, Whole, Context);
	if (Canvas)
	{
		FCanvasTextItem Item(FVector2D((Wide - Size.X) * 0.5, (High - Size.Y) * 0.5), FText::FromString(Words), Font, FLinearColor::White);
		Item.SlateFontInfo = Info;
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Context);
	Paper->UpdateResourceImmediate(false);		// smaller copies for far eyes

	UStaticMeshComponent* Board = NewObject<UStaticMeshComponent>(this);
	Board->SetMobility(EComponentMobility::Movable);
	Board->SetupAttachment(RootComponent);
	Board->SetStaticMesh(Card);
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Board->SetCastShadow(false);
	Board->SetCullDistance(FMath::Max(11000.0f, Sign.Height * 320.0f));
	UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Skin, this);
	Paint->SetTextureParameterValue(TEXT("Text"), Paper);
	Paint->SetVectorParameterValue(TEXT("Color"), Sign.Color);
	Paint->SetScalarParameterValue(TEXT("Glow"), Sign.Glow);
	Board->SetMaterial(0, Paint);
	Board->RegisterComponent();
	// the capital letters take half of the paper
	const float Tall = Sign.Height * 2.0f;
	Board->SetWorldLocationAndRotation(Sign.At - FVector(0, 0, Tall * 0.5f), FRotator(0.0f, Sign.Yaw - 90.0f, 0.0f));
	Board->SetWorldScale3D(FVector(Tall * Wide / High * 0.01f, 1.0f, Tall * 0.01f));
	Boards[Index] = Board;
	Papers[Index] = Paper;
	return true;
}
