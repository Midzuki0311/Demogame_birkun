// Bir kun: what bullets do to the city. Windows, holes, things that fall over

#include "BKBreak.h"

#include "BKCampaign.h"
#include "BKGuns.h"
#include "BKRide.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

namespace
{
	struct FPaneRow { const TCHAR* Mesh; float X0, Z0, X1, Z1, Y; };
	const FPaneRow PaneRows[] = {
#include "BKPanes.inl"
		{ TEXT("SM_Pane"), -50.0f, 0.0f, 50.0f, 100.0f, 0.0f },
	};

	struct FThingRow { const TCHAR* Mesh; int32 What; };
	const FThingRow ThingRows[] = {
		{ TEXT("SM_PH_CafeChair"), 1 }, { TEXT("SM_PH_CafeTable"), 1 }, { TEXT("SM_PH_PottedPlant"), 1 }, { TEXT("SM_PH_TrashCan"), 1 }, { TEXT("SM_PH_TrashBag"), 1 },
		{ TEXT("SM_HM_Chair"), 1 }, { TEXT("SM_HM_CoffeeTable"), 1 }, { TEXT("SM_FU_Mannequin"), 1 }, { TEXT("SM_PK_Bin"), 1 }, { TEXT("SM_RopePost"), 1 },
		{ TEXT("SM_StreetLamp"), 2 }, { TEXT("SM_PK_Lamp"), 2 },
		{ TEXT("SM_HM_TV"), 3 }, { TEXT("SM_FU_ScreenWall"), 3 },
	};

	TWeakObjectPtr<ABKBreak> GBKBreak;

	UStaticMesh* Piece(const TCHAR* Name)
	{
		return BKAsset::Mesh(FString::Printf(TEXT("/Game/Birkun/Break/%s.%s"), Name, Name));
	}

	UMaterialInterface* Paint(const TCHAR* Name)
	{
		static TMap<FString, TWeakObjectPtr<UMaterialInterface>> Known;
		TWeakObjectPtr<UMaterialInterface>& Slot = Known.FindOrAdd(Name);
		if (!Slot.IsValid())
		{
			Slot = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Birkun/Break/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		return Slot.Get();
	}

	void Noise(const UObject* World, const TCHAR* Name, int32 Count, const FVector& At, float Volume, float Range)
	{
		BKAsset::Play(World, *FString::Printf(TEXT("%s%c"), Name, TEXT('A') + FMath::RandHelper(Count)), At, Volume, FMath::FRandRange(0.9f, 1.12f), Range);
	}

	/** Turns the front of a card, +Y, to this side */
	FQuat Facing(const FVector& Side)
	{
		return FRotationMatrix::MakeFromYZ(Side, FMath::Abs(Side.Z) > 0.9f ? FVector::ForwardVector : FVector::UpVector).ToQuat();
	}
}

ABKBreak::ABKBreak()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(20.0f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABKBreak::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABKBreak, Done);
}

ABKBreak* ABKBreak::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	if (GBKBreak.IsValid() && GBKBreak->GetWorld() == World)
	{
		return GBKBreak.Get();
	}
	return nullptr;
}

void ABKBreak::BeginPlay()
{
	Super::BeginPlay();
	GBKBreak = this;
	Learn();
	OnRep_Done();
}

void ABKBreak::Learn()
{
	const double Start = FPlatformTime::Seconds();
	TMap<FString, int32> Names;
	for (const FPaneRow& Row : PaneRows)
	{
		int32& Id = Names.FindOrAdd(Row.Mesh, INDEX_NONE);
		if (Id == INDEX_NONE)
		{
			Id = Kinds.AddDefaulted();
		}
		Kinds[Id].Panes.Add({ Row.X0, Row.Z0, Row.X1, Row.Z1, Row.Y });
	}
	for (const FThingRow& Row : ThingRows)
	{
		const int32 Id = Kinds.AddDefaulted();
		Kinds[Id].What = Row.What;
		Names.Add(Row.Mesh, Id);
	}
	int32 Total = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> List(*It);
		for (UInstancedStaticMeshComponent* Comp : List)
		{
			UStaticMesh* Mesh = Comp->GetStaticMesh();
			if (!Mesh)
			{
				continue;
			}
			FString Name = Mesh->GetName();
			Name.ReplaceInline(TEXT("SM_Open_"), TEXT("SM_"));
			const int32* Kind = Names.Find(Name);
			if (!Kind)
			{
				continue;
			}
			const FBox Box = Mesh->GetBoundingBox();
			Kinds[*Kind].Box = Box;
			FSource Source;
			Source.Comp = Comp;
			Source.Kind = *Kind;
			for (int32 i = 0; i < Mesh->GetStaticMaterials().Num(); ++i)
			{
				if (Mesh->GetStaticMaterials()[i].MaterialSlotName.ToString().Contains(TEXT("Glass")))
				{
					Source.GlassSlot = i;
				}
			}
			const UMaterialInterface* Glass = Comp->GetMaterial(Source.GlassSlot);
			Source.bClosed = Glass && Glass->GetBlendMode() == BLEND_Opaque;
			const int32 Id = Sources.Add(Source);
			Known.Add(Comp, Id);
			FBox Part = Box;
			if (Kinds[*Kind].What == 0)
			{
				Part = FBox(ForceInit);
				for (const FPane& Pane : Kinds[*Kind].Panes)
				{
					Part += FVector(Pane.X0, Pane.Y, Pane.Z0);
					Part += FVector(Pane.X1, Pane.Y, Pane.Z1);
				}
			}
			else if (Kinds[*Kind].What == 2)
			{
				Part.Min.Z = Part.Max.Z - 70.0;		// only the head of a lamp
				Kinds[*Kind].Box = Part;
			}
			const int32 Count = Comp->GetInstanceCount();
			for (int32 i = 0; i < Count; ++i)
			{
				FTransform Place;
				if (Comp->GetInstanceTransform(i, Place, true))
				{
					const FBox World = Part.TransformBy(Place);
					const FIntVector A = Cell(World.Min), B = Cell(World.Max);
					for (int32 x = A.X; x <= B.X; ++x) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 z = A.Z; z <= B.Z; ++z)
					{
						Grid.FindOrAdd(FIntVector(x, y, z)).Add(Key(Id, i));
					}
					++Total;
				}
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("BKBreak: %d things in %d cells, %.0f ms"), Total, Grid.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

bool ABKBreak::Find(const FVector& From, const FVector& To, FBKFind& Out) const
{
	const FVector Way = To - From;
	const float Length = static_cast<float>(Way.Size());
	if (Length < 0.1f)
	{
		return false;
	}
	TArray<FIntVector, TInlineAllocator<32>> Cells;
	const int32 Steps = FMath::Min(FMath::CeilToInt32(Length / 260.0f), 220);
	for (int32 i = 0; i <= Steps; ++i)
	{
		const FIntVector At = Cell(From + Way * (float(i) / Steps));
		if (Cells.IsEmpty() || Cells.Last() != At)
		{
			Cells.Add(At);
		}
	}
	for (const FIntVector& At : Cells)
	{
		const TArray<uint64>* List = Grid.Find(At);
		if (!List)
		{
			continue;
		}
		for (const uint64 Code : *List)
		{
			const FSource& Source = Sources[int32(Code >> 32)];
			const int32 Index = int32(uint32(Code));
			UInstancedStaticMeshComponent* Comp = Source.Comp.Get();
			if (!Comp)
			{
				continue;
			}
			const FHole* Hole = Holes.Find(Code);
			if (Hole && Hole->bGone)
			{
				continue;
			}
			FTransform Place;
			if (Hole)
			{
				Place = Hole->Place;
			}
			else
			{
				Comp->GetInstanceTransform(Index, Place, true);
			}
			const FKind& Kind = Kinds[Source.Kind];
			const FVector A = Place.InverseTransformPosition(From), B = Place.InverseTransformPosition(To);
			if (Kind.What == 0)
			{
				for (int32 i = 0; i < Kind.Panes.Num(); ++i)
				{
					const FPane& Pane = Kind.Panes[i];
					if ((Hole && (Hole->Broken & (1u << i))) || (A.Y - Pane.Y) * (B.Y - Pane.Y) > 0.0 || FMath::IsNearlyEqual(A.Y, B.Y))
					{
						continue;
					}
					const float Time = static_cast<float>((Pane.Y - A.Y) / (B.Y - A.Y));
					const FVector P = A + (B - A) * Time;
					if (Time < Out.Time && P.X > Pane.X0 && P.X < Pane.X1 && P.Z > Pane.Z0 && P.Z < Pane.Z1)
					{
						Out.Time = Time;
						Out.Point = From + Way * Time;
						Out.Normal = Place.TransformVectorNoScale(FVector(0, A.Y > Pane.Y ? 1 : -1, 0));
						Out.bPane = true;
						Out.bClosed = Source.bClosed;
						Out.Stuff = EBKStuff::Glass;
						Out.Strike.Comp = Comp;
						Out.Strike.Index = Index;
						Out.Strike.Pane = static_cast<uint8>(i);
					}
				}
			}
			else
			{
				FVector Point, Normal;
				float Time = 2.0f;
				if (FMath::LineExtentBoxIntersection(Kind.Box, A, B, FVector::ZeroVector, Point, Normal, Time) && Time < Out.Time)
				{
					Out.Time = Time;
					Out.Point = From + Way * Time;
					Out.Normal = Place.TransformVectorNoScale(Normal);
					Out.bPane = false;
					Out.bClosed = false;
					Out.Stuff = Kind.What == 1 ? EBKStuff::Wood : Kind.What == 2 ? EBKStuff::Metal : EBKStuff::Glass;
					Out.Strike.Comp = Comp;
					Out.Strike.Index = Index;
					Out.Strike.Pane = 0;
				}
			}
		}
	}
	Out.Strike.At = Out.Point;
	Out.Strike.Way = Way / Length;
	return Out.Time <= 1.0f;
}

void ABKBreak::Take(FBKStrike Strike)
{
	const int32* Id = Known.Find(Strike.Comp);
	if (!HasAuthority() || !Id || Strike.Index < 0 || Strike.Index >= Strike.Comp->GetInstanceCount())
	{
		return;
	}
	const uint64 Code = Key(*Id, Strike.Index);
	const FKind& Kind = Kinds[Sources[*Id].Kind];
	if (const FHole* Hole = Holes.Find(Code))
	{
		if (Hole->bGone || (Kind.What == 0 && (Hole->Broken & (1u << Strike.Pane))) || (Kind.What == 3 && Hole->Broken))
		{
			return;
		}
	}
	if (Kind.What == 0)
	{
		if (!Kind.Panes.IsValidIndex(Strike.Pane))
		{
			return;
		}
		FTransform Place;
		Strike.Comp->GetInstanceTransform(Strike.Index, Place, true);
		const FPane& Pane = Kind.Panes[Strike.Pane];
		const float Area = (Pane.X1 - Pane.X0) * (Pane.Z1 - Pane.Z0) * static_cast<float>(FMath::Abs(Place.GetScale3D().X * Place.GetScale3D().Z)) * 0.0001f;
		float& Sum = Hurt.FindOrAdd(Code * 31 + Strike.Pane);
		Sum += Strike.Force;
		Strike.Force = Sum > 38.0f + 12.0f * FMath::Min(Area, 5.0f) ? 255 : 0;
	}
	else
	{
		Strike.Force = FMath::Clamp<uint8>(Strike.Force, 1, 254);
	}
	if (Strike.Force == 255 || Kind.What)
	{
		if (ABKDirector* Director = ABKDirector::Get(this))
		{
			Director->AlertAround(Strike.At, 1400.0f);
		}
	}
	if (Done.Num() >= 1000)
	{
		// an old crack makes room for the new thing
		const int32 Old = Done.IndexOfByPredicate([](const FBKStrike& It) { return It.Force == 0; });
		if (Old == INDEX_NONE || Strike.Force == 0)
		{
			return;
		}
		Done[Old] = Strike;
		Apply(Strike, true);
		return;
	}
	Done.Add(Strike);
	OnRep_Done();
}

void ABKBreak::OnRep_Done()
{
	if (Sources.IsEmpty())
	{
		return;
	}
	// a player who has just come gets the whole list at once
	const bool bFresh = !bFirst || HasAuthority();
	for (; Seen_ < Done.Num(); ++Seen_)
	{
		Apply(Done[Seen_], bFresh);
	}
	bFirst = false;
}

void ABKBreak::Burst(const FVector& At, float Radius)
{
	TArray<TPair<float, FBKStrike>> List;
	const FIntVector A = Cell(At - FVector(Radius)), B = Cell(At + FVector(Radius));
	TSet<uint64> Been;
	for (int32 x = A.X; x <= B.X; ++x) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 z = A.Z; z <= B.Z; ++z)
	{
		const TArray<uint64>* Codes = Grid.Find(FIntVector(x, y, z));
		if (!Codes)
		{
			continue;
		}
		for (const uint64 Code : *Codes)
		{
			bool bOld = false;
			Been.Add(Code, &bOld);
			const FSource& Source = Sources[int32(Code >> 32)];
			if (bOld || !Source.Comp.IsValid())
			{
				continue;
			}
			const FHole* Hole = Holes.Find(Code);
			if (Hole && Hole->bGone)
			{
				continue;
			}
			FTransform Place;
			Hole ? (void)(Place = Hole->Place) : (void)Source.Comp->GetInstanceTransform(int32(uint32(Code)), Place, true);
			const FKind& Kind = Kinds[Source.Kind];
			for (int32 i = 0; i < FMath::Max(1, Kind.Panes.Num()); ++i)
			{
				const FVector Middle = Kind.What == 0 ? Place.TransformPosition(FVector((Kind.Panes[i].X0 + Kind.Panes[i].X1) * 0.5f, Kind.Panes[i].Y, (Kind.Panes[i].Z0 + Kind.Panes[i].Z1) * 0.5f)) : Place.TransformPosition(Kind.Box.GetCenter());
				const float Far = static_cast<float>(FVector::Dist(Middle, At));
				if (Far > (Kind.What == 0 ? Radius : Radius * 0.65f))
				{
					continue;
				}
				FBKStrike New;
				New.Comp = Source.Comp.Get();
				New.Index = int32(uint32(Code));
				New.Pane = static_cast<uint8>(i);
				New.Force = Kind.What == 0 ? 250 : static_cast<uint8>(FMath::Lerp(250.0f, 60.0f, Far / Radius));
				New.At = Middle;
				New.Way = (Middle - At).GetSafeNormal();
				List.Emplace(Far, New);
			}
		}
	}
	List.Sort([](const TPair<float, FBKStrike>& L, const TPair<float, FBKStrike>& R) { return L.Key < R.Key; });
	for (int32 i = 0; i < FMath::Min(List.Num(), 36); ++i)
	{
		Take(List[i].Value);
	}
}

UInstancedStaticMeshComponent* ABKBreak::Set(const FString& Name, UStaticMesh* Mesh, const UInstancedStaticMeshComponent* Like, UMaterialInterface* InPaint)
{
	if (UInstancedStaticMeshComponent** Old = Sets.Find(Name))
	{
		return *Old;
	}
	if (!Mesh)
	{
		return nullptr;
	}
	UInstancedStaticMeshComponent* New = NewObject<UInstancedStaticMeshComponent>(this);
	New->SetMobility(EComponentMobility::Movable);
	New->SetupAttachment(RootComponent);
	New->SetUsingAbsoluteLocation(true);
	New->SetUsingAbsoluteRotation(true);
	New->SetUsingAbsoluteScale(true);
	New->SetStaticMesh(Mesh);
	New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	New->SetCanEverAffectNavigation(false);
	New->NumCustomDataFloats = 3;
	if (Like)
	{
		New->NumCustomDataFloats = FMath::Max(Like->NumCustomDataFloats, 3);
		New->SetCastShadow(Like->CastShadow);
		// the same paint in the same places
		const UStaticMesh* Old = Like->GetStaticMesh();
		for (int32 i = 0; i < Mesh->GetStaticMaterials().Num(); ++i)
		{
			const int32 Slot = Old->GetMaterialIndex(Mesh->GetStaticMaterials()[i].MaterialSlotName);
			if (Slot != INDEX_NONE)
			{
				New->SetMaterial(i, Like->GetMaterial(Slot));
			}
		}
	}
	else
	{
		New->SetCastShadow(false);
	}
	if (InPaint)
	{
		New->SetMaterial(0, InPaint);
	}
	New->RegisterComponent();
	Sets.Add(Name, New);
	return New;
}

FTransform ABKBreak::PaneAt(const FTransform& Place, const FPane& Pane)
{
	return FTransform(FQuat::Identity, FVector((Pane.X0 + Pane.X1) * 0.5f, Pane.Y, Pane.Z0), FVector((Pane.X1 - Pane.X0) * 0.01f, 1.0, (Pane.Z1 - Pane.Z0) * 0.01f)) * Place;
}

void ABKBreak::Apply(const FBKStrike& Strike, bool bFresh)
{
	const int32* Id = Known.Find(Strike.Comp);
	if (!Id || Strike.Index >= Strike.Comp->GetInstanceCount())
	{
		return;
	}
	const FSource Source = Sources[*Id];
	FHole* Hole = Holes.Find(Key(*Id, Strike.Index));
	if (!Hole)
	{
		Hole = &Holes.Add(Key(*Id, Strike.Index));
		Strike.Comp->GetInstanceTransform(Strike.Index, Hole->Place, true);
	}
	if (Kinds[Source.Kind].What == 0)
	{
		ApplyPane(Strike, Source, *Hole, bFresh);
	}
	else
	{
		ApplyThing(Strike, Source, *Hole, bFresh);
	}
}

static void BKHide(UInstancedStaticMeshComponent* Comp, int32 Index)
{
	FTransform Away;
	Comp->GetInstanceTransform(Index, Away, true);
	Away.SetScale3D(FVector(0.0001));
	Away.AddToTranslation(FVector(0, 0, -3000));
	Comp->UpdateInstanceTransform(Index, Away, true, true, true);
}

void ABKBreak::ApplyPane(const FBKStrike& Strike, const FSource& From, FHole& Hole, bool bFresh)
{
	const FKind& Kind = Kinds[From.Kind];
	const FPane& Pane = Kind.Panes[Strike.Pane];
	const FVector Out = Hole.Place.TransformVectorNoScale(FVector(0, 1, 0));
	const FVector Side = FVector::DotProduct(Out, Strike.Way) > 0.0 ? -Out : Out;
	const FTransform Whole = PaneAt(Hole.Place, Pane);
	const float Width = static_cast<float>(FMath::Abs(Whole.GetScale3D().X)) * 100.0f, Height = static_cast<float>(FMath::Abs(Whole.GetScale3D().Z)) * 100.0f;
	if (Strike.Force != 255)
	{
		if (UInstancedStaticMeshComponent* Cracks = Set(TEXT("Crack"), Piece(TEXT("SM_CrackCard")), nullptr, nullptr))
		{
			const FVector P = Hole.Place.InverseTransformPosition(Strike.At);
			const FVector Scale = Hole.Place.GetScale3D().GetAbs();
			const float Edge = static_cast<float>(FMath::Min(FMath::Min(P.X - Pane.X0, Pane.X1 - P.X) * Scale.X, FMath::Min(P.Z - Pane.Z0, Pane.Z1 - P.Z) * Scale.Z));
			const float Size = FMath::Clamp(Edge * 2.1f, 16.0f, FMath::FRandRange(46.0f, 78.0f));
			const FVector Flat = Strike.At - Out * FVector::DotProduct(FVector(Strike.At) - Whole.GetLocation(), Out);
			const int32 New = Cracks->AddInstance(FTransform(Facing(Side), Flat + Side * 0.7f, FVector(Size * 0.01f)), true);
			Hole.Cracks.Emplace(int32(Strike.Pane), New);
		}
		if (bFresh)
		{
			Noise(this, TEXT("HitGlass"), 3, Strike.At, 0.7f, 3500.0f);
		}
		return;
	}
	if (Hole.Broken & (1u << Strike.Pane))
	{
		return;
	}
	for (const TPair<int32, int32>& It : Hole.Cracks)
	{
		if (It.Key == Strike.Pane)
		{
			BKHide(Sets[TEXT("Crack")], It.Value);
		}
	}
	Hole.Cracks.RemoveAll([&](const TPair<int32, int32>& It) { return It.Key == Strike.Pane; });
	UStaticMesh* Mesh = Strike.Comp->GetStaticMesh();
	FString Name = Mesh->GetName();
	Name.ReplaceInline(TEXT("SM_Open_"), TEXT("SM_"));
	const FString Tail = FString::FromInt(Known[Strike.Comp]);
	const int32 Floats = Strike.Comp->NumCustomDataFloats;
	auto Same = [&](UInstancedStaticMeshComponent* To, int32 Index)
	{
		for (int32 i = 0; i < Floats; ++i)
		{
			To->SetCustomDataValue(Index, i, Strike.Comp->PerInstanceSMCustomData[Strike.Index * Floats + i], false);
		}
	};
	if (!Hole.Broken)
	{
		// the module is changed for the same one with an empty window
		if (Name != TEXT("SM_Pane"))
		{
			if (UInstancedStaticMeshComponent* Frames = Set(TEXT("Frame") + Tail, Piece(*Name.Replace(TEXT("SM_"), TEXT("SM_Hole_"))), Strike.Comp, nullptr))
			{
				Same(Frames, Frames->AddInstance(Hole.Place, true));
			}
			for (int32 i = 0; i < Kind.Panes.Num(); ++i)
			{
				UInstancedStaticMeshComponent* Loose = i == Strike.Pane ? nullptr : Set(TEXT("Pane") + Tail, Piece(TEXT("SM_Pane")), Strike.Comp, Strike.Comp->GetMaterial(From.GlassSlot));
				if (Loose)
				{
					const int32 New = Loose->AddInstance(PaneAt(Hole.Place, Kind.Panes[i]), true);
					Same(Loose, New);
					Hole.Panes.Add(i, New);
				}
			}
		}
		BKHide(Strike.Comp, Strike.Index);
	}
	else if (const int32* Loose = Hole.Panes.Find(Strike.Pane))
	{
		BKHide(Sets[TEXT("Pane") + Tail], *Loose);
	}
	Hole.Broken |= 1u << Strike.Pane;

	const int32 Look = (Strike.Index * 7 + Strike.Pane) % 4;
	if (UInstancedStaticMeshComponent* Rim = Set(FString::Printf(TEXT("Rim%d"), Look), Piece(*FString::Printf(TEXT("SM_Rim_%d"), Look)), nullptr, nullptr))
	{
		Rim->AddInstance(Whole, true);
	}
	if (From.bClosed)
	{
		if (UInstancedStaticMeshComponent* Room = Set(TEXT("Room"), Piece(TEXT("SM_RoomCard")), nullptr, nullptr))
		{
			FTransform Deep = Whole;
			Deep.AddToTranslation(-Out * 2.5f);
			const int32 New = Room->AddInstance(Deep, true);
			Room->SetCustomDataValue(New, 0, Width, false);
			Room->SetCustomDataValue(New, 1, Height, false);
			Room->SetCustomDataValue(New, 2, FMath::Frac(Strike.Index * 0.6180339f), true);
		}
	}
	const FVector Middle = Whole.TransformPosition(FVector(0, 0, 50));
	Litter(Middle + Out * 45.0f, Out, Width, 9);
	if (!From.bClosed)
	{
		Litter(Middle - Out * 45.0f, -Out, Width, 6);
	}
	if (bFresh)
	{
		Noise(this, TEXT("Glass"), 4, Middle, 1.0f, 7000.0f);
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Shatter(Whole, Strike.Way);
		}
	}
}

void ABKBreak::Litter(const FVector& At, const FVector& Side, float Width, int32 Count)
{
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, At, At - FVector(0, 0, 1800), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		return;
	}
	const FVector Along = FVector::CrossProduct(Side, FVector::UpVector);
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Look = FMath::RandHelper(4);
		if (UInstancedStaticMeshComponent* Pieces = Set(FString::Printf(TEXT("Litter%d"), Look), Piece(*FString::Printf(TEXT("SM_Shard_%d"), Look)), nullptr, nullptr))
		{
			if (Pieces->GetInstanceCount() > 700)
			{
				return;
			}
			const FVector P = Floor.ImpactPoint + Along * FMath::FRandRange(-0.6f, 0.6f) * Width + Side * FMath::FRandRange(-20.0f, 95.0f) + FVector(0, 0, 0.4f);
			Pieces->AddInstance(FTransform(FRotator(FMath::FRandRange(-7.0f, 7.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(-7.0f, 7.0f)), P, FVector(FMath::FRandRange(0.03f, 0.13f))), true);
		}
	}
}

void ABKBreak::ApplyThing(const FBKStrike& Strike, const FSource& From, FHole& Hole, bool bFresh)
{
	const FKind& Kind = Kinds[From.Kind];
	UInstancedStaticMeshComponent* Comp = Strike.Comp;
	if (Kind.What == 1)
	{
		if (Hole.bGone)
		{
			return;
		}
		Hole.bGone = true;
		FTransform Place = Hole.Place;
		BKHide(Comp, Strike.Index);
		Place.AddToTranslation(FVector(0, 0, 2));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AStaticMeshActor* Thing = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Place, Params))
		{
			UStaticMeshComponent* Body = Thing->GetStaticMeshComponent();
			Body->SetMobility(EComponentMobility::Movable);
			Body->SetStaticMesh(Comp->GetStaticMesh());
			Thing->SetActorScale3D(Place.GetScale3D());
			for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
			{
				Body->SetMaterial(i, Comp->GetMaterial(i));
			}
			Body->SetCollisionProfileName(FName("PhysicsActor"));
			Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Body->SetMassOverrideInKg(NAME_None, 9.0f, true);
			Body->SetLinearDamping(0.25f);
			Body->SetAngularDamping(0.6f);
			Body->SetSimulatePhysics(true);
			Body->AddImpulseAtLocation(FVector(Strike.Way) * (900.0f + Strike.Force * 14.0f) + FVector(0, 0, 450), Strike.At);
			Thing->SetLifeSpan(180.0f);
		}
		if (bFresh)
		{
			Noise(this, TEXT("Topple"), 3, Strike.At, 0.8f, 3500.0f);
		}
		return;
	}
	if (Hole.Broken)
	{
		return;
	}
	Hole.Broken = 1;
	Hole.bGone = Kind.What == 2;
	// the same thing without light
	const FString Name = (Kind.What == 2 ? TEXT("Dark") : TEXT("Off")) + FString::FromInt(Known[Comp]);
	const bool bNew = !Sets.Contains(Name);
	if (UInstancedStaticMeshComponent* Off = Set(Name, Comp->GetStaticMesh(), Comp, nullptr))
	{
		if (bNew)
		{
			UMaterialInterface* Dead = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Birkun/City2/Mat/FU_Dark.FU_Dark"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			for (const FStaticMaterial& It : Comp->GetStaticMesh()->GetStaticMaterials())
			{
				const FString Slot = It.MaterialSlotName.ToString();
				if (Slot.Contains(TEXT("LED")) || Slot.Contains(TEXT("Light")) || Slot.Contains(TEXT("Lamp")) || Slot.Contains(TEXT("Glow")) || Slot.Contains(TEXT("Screen")) || Slot.Contains(TEXT("Bulb")) || Slot.Contains(TEXT("Emis")))
				{
					Off->SetMaterial(Comp->GetStaticMesh()->GetMaterialIndex(It.MaterialSlotName), Dead);
				}
			}
		}
		const int32 New = Off->AddInstance(Hole.Place, true);
		for (int32 i = 0; i < Comp->NumCustomDataFloats; ++i)
		{
			Off->SetCustomDataValue(New, i, Comp->PerInstanceSMCustomData[Strike.Index * Comp->NumCustomDataFloats + i], false);
		}
		BKHide(Comp, Strike.Index);
	}
	if (Kind.What == 2)
	{
		const FVector Head = Hole.Place.TransformPosition(Kind.Box.GetCenter());
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			ULocalLightComponent* Light = It->GetRootComponent() ? Cast<ULocalLightComponent>(It->GetRootComponent()) : nullptr;
			if (Light && FVector::DistSquared2D(Light->GetComponentLocation(), Head) < FMath::Square(230.0) && FMath::Abs(Light->GetComponentLocation().Z - Head.Z) < 350.0)
			{
				Light->SetVisibility(false);
			}
		}
	}
	else if (UInstancedStaticMeshComponent* Cracks = Set(TEXT("Crack"), Piece(TEXT("SM_CrackCard")), nullptr, nullptr))
	{
		const FVector Front = Hole.Place.TransformVectorNoScale(FVector(0, 1, 0));
		Cracks->AddInstance(FTransform(Facing(Front), FVector(Strike.At) + Front * 1.5f, FVector(0.5)), true);
	}
	if (bFresh)
	{
		BKAsset::Play(this, TEXT("SparkA"), Strike.At, 0.9f, FMath::FRandRange(0.9f, 1.1f), 4000.0f);
		Noise(this, TEXT("HitGlass"), 3, Strike.At, 0.8f, 3500.0f);
		if (ABKFx* Fx = ABKFx::Get(this))
		{
			Fx->Sparks(Strike.At, -FVector(Strike.Way), 16);
			Fx->Chips(Strike.At, -FVector(Strike.Way), 10, FLinearColor::White, 2.6f, true);
		}
	}
}

// ---------------------------------------------------------------- Holes

EBKStuff ABKBreak::Stuff(const FHitResult& Hit)
{
	const UPrimitiveComponent* Comp = Hit.GetComponent();
	if (!Comp)
	{
		return EBKStuff::Stone;
	}
	FString Name = Comp->GetName();
	if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
	{
		if (Mesh->GetStaticMesh())
		{
			Name += TEXT(" ") + Mesh->GetStaticMesh()->GetName();
		}
	}
	int32 Section = 0;
	if (Hit.FaceIndex != INDEX_NONE)
	{
		if (const UMaterialInterface* Skin = Comp->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section))
		{
			// the paint knows better than the mesh
			Name = Skin->GetName() + TEXT(" ") + Name;
		}
	}
	auto Has = [&Name](std::initializer_list<const TCHAR*> Words)
	{
		for (const TCHAR* It : Words)
		{
			if (Name.Contains(It))
			{
				return true;
			}
		}
		return false;
	};
	if (Has({ TEXT("Water") }))
	{
		return EBKStuff::Water;
	}
	if (Has({ TEXT("GD_Cloth") }))
	{
		return EBKStuff::Soft;
	}
	if (Has({ TEXT("GD_Pack"), TEXT("GD_Pal") }))
	{
		return EBKStuff::Wood;
	}
	if (Has({ TEXT("Glass"), TEXT("Window"), TEXT("Trans_") }))
	{
		return EBKStuff::Glass;
	}
	if (Has({ TEXT("Metal"), TEXT("Steel"), TEXT("Iron"), TEXT("Bronze"), TEXT("Panjara"), TEXT("veh"), TEXT("Car"), TEXT("Wreck"), TEXT("Dumpster"), TEXT("Lamp"), TEXT("Signal"), TEXT("Rack"), TEXT("Fridge"), TEXT("Gondola"), TEXT("Rail"), TEXT("Train"), TEXT("Escal"), TEXT("Bus"), TEXT("Alu") }) && !Has({ TEXT("Carpet") }))
	{
		return EBKStuff::Metal;
	}
	if (Has({ TEXT("Wood"), TEXT("Plank"), TEXT("Deck"), TEXT("Tree"), TEXT("Trunk"), TEXT("Table"), TEXT("Bench"), TEXT("Shelf"), TEXT("Bookcase"), TEXT("Counter"), TEXT("Door"), TEXT("Kitchen"), TEXT("Cabinet"), TEXT("Stall"), TEXT("Pallet"), TEXT("Crate") }))
	{
		return EBKStuff::Wood;
	}
	if (Has({ TEXT("Grass"), TEXT("Lawn"), TEXT("Soil"), TEXT("Mound"), TEXT("FarGround"), TEXT("F_Ground"), TEXT("G_Ground"), TEXT("Mud"), TEXT("Dirt") }))
	{
		return EBKStuff::Soil;
	}
	if (Has({ TEXT("Fabric"), TEXT("Carpet"), TEXT("Sofa"), TEXT("Bed"), TEXT("Seat"), TEXT("Corpse") }))
	{
		return EBKStuff::Soft;
	}
	return EBKStuff::Stone;
}

void ABKBreak::Mark(const FHitResult& Hit, EBKStuff What, const FVector& Way, float Size)
{
	const FVector At = Hit.ImpactPoint, Normal = Hit.ImpactNormal;
	UPrimitiveComponent* Comp = Hit.GetComponent();
	ABKFx* Fx = ABKFx::Get(this);
	if (Comp && Comp->IsSimulatingPhysics())
	{
		Comp->AddImpulseAtLocation(Way * 1600.0f * Size, At);
	}
	static const TCHAR* const Sounds[7] = { TEXT("HitStone"), TEXT("HitMetal"), TEXT("HitWood"), TEXT("HitSoil"), TEXT("HitSoil"), TEXT("HitGlass"), TEXT("WaterHit") };
	static constexpr int32 Counts[7] = { 4, 4, 3, 2, 2, 3, 4 };
	Noise(this, Sounds[int32(What)], Counts[int32(What)], At, 0.75f * FMath::Sqrt(Size), 3600.0f);
	if (Fx)
	{
		Fx->Struck(At, Normal, What, Size);
	}
	if (What == EBKStuff::Water)
	{
		return;
	}
	if (What == EBKStuff::Glass)
	{
		Crack(Comp, At, Normal, FMath::FRandRange(26.0f, 44.0f));
		return;
	}
	static const TCHAR* const Names[5] = { TEXT("Stone"), TEXT("Metal"), TEXT("Wood"), TEXT("Soil"), TEXT("Soft") };
	static constexpr int32 Looks[5] = { 4, 4, 4, 2, 2 };
	static constexpr float Sizes[5] = { 9.0f, 4.6f, 7.5f, 11.0f, 5.0f };
	UMaterialInterface* Skin = Paint(*FString::Printf(TEXT("MI_%s_%d"), Names[int32(What)], FMath::RandHelper(Looks[int32(What)])));
	if (!Skin || !Comp)
	{
		return;
	}
	FRotator Turn = (-Normal).Rotation();
	Turn.Roll = What == EBKStuff::Wood ? 90.0f * FMath::RandHelper(2) : FMath::FRandRange(0.0f, 360.0f);
	const float Wide = Sizes[int32(What)] * Size * FMath::FRandRange(0.85f, 1.2f);
	const FVector Shape(Ghost(Hit) ? 32.0f : 6.0f, Wide, Wide);
	UDecalComponent* New = Comp->Mobility == EComponentMobility::Movable
		? UGameplayStatics::SpawnDecalAttached(Skin, Shape, Comp, NAME_None, At, Turn, EAttachLocation::KeepWorldPosition, 0.0f)
		: UGameplayStatics::SpawnDecalAtLocation(this, Skin, Shape, At, Turn, 0.0f);
	if (New)
	{
		New->SetFadeScreenSize(0.0022f);
		static constexpr int32 Most = 260;
		if (Marks.Num() < Most)
		{
			Marks.Add(New);
		}
		else
		{
			if (IsValid(Marks[NextMark]))
			{
				Marks[NextMark]->DestroyComponent();
			}
			Marks[NextMark] = New;
			NextMark = (NextMark + 1) % Most;
		}
	}
}

void ABKBreak::Crack(USceneComponent* On, const FVector& At, const FVector& Normal, float Size)
{
	UStaticMesh* Card = Piece(TEXT("SM_CrackCard"));
	if (!On || !Card)
	{
		return;
	}
	static constexpr int32 Most = 60;
	UStaticMeshComponent* New = CarCracks.Num() >= Most ? CarCracks[NextCrack] : nullptr;
	if (!IsValid(New))
	{
		New = NewObject<UStaticMeshComponent>(this);
		New->SetMobility(EComponentMobility::Movable);
		New->SetStaticMesh(Card);
		New->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		New->SetCastShadow(false);
		New->RegisterComponent();
		if (CarCracks.Num() >= Most)
		{
			CarCracks[NextCrack] = New;
		}
		else
		{
			CarCracks.Add(New);
		}
	}
	NextCrack = (NextCrack + 1) % Most;
	New->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	New->SetWorldTransform(FTransform(Facing(Normal) * FQuat(FVector(0, 1, 0), FMath::FRandRange(0.0f, 6.28f)), At + Normal * 0.8f, FVector(Size * 0.01f)));
	New->AttachToComponent(On, FAttachmentTransformRules::KeepWorldTransform);
}

void ABKBreak::Seen(const FVector& From, const FVector& To, const AActor* Who)
{
	const FVector Way = (To - From).GetSafeNormal();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BKSeen), true, Who);
	Params.bReturnFaceIndex = true;
	if (GetWorld()->LineTraceSingleByChannel(Hit, To - Way * 60.0f, To + Way * 60.0f, ECC_Visibility, Params) && !Cast<APawn>(Hit.GetActor()))
	{
		FBKFind Thing;
		if (Find(To - Way * 60.0f, FVector(Hit.ImpactPoint) + Way * (Ghost(Hit) ? 150.0f : 3.0f), Thing))
		{
			return;		// the host tells about glass
		}
		Mark(Hit, Stuff(Hit), Way);
	}
}

void ABKBreak::Scorch(const FVector& At, float Size)
{
	FHitResult Hit;
	if (UMaterialInterface* Black = Paint(TEXT("M_Scorch")))
	{
		if (GetWorld()->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 40), At - FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			FRotator Turn = (-Hit.ImpactNormal).Rotation();
			Turn.Roll = FMath::FRandRange(0.0f, 360.0f);
			if (UDecalComponent* New = UGameplayStatics::SpawnDecalAtLocation(this, Black, FVector(40.0f, Size, Size), Hit.ImpactPoint, Turn, 240.0f))
			{
				New->SetFadeScreenSize(0.004f);
			}
		}
	}
}

void ABKBreak::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetActorTickEnabled(false);
}
