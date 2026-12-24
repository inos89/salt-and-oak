#include "BreachRepairPoint.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "HoldFloodSystem.h"
#include "InteractionComponent.h"
#include "UObject/ConstructorHelpers.h"

ABreachRepairPoint::ABreachRepairPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));

	const auto AddBox = [&](const FString& Name, FVector Loc, FVector Scale, FRotator Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeRotation(Rot);
		Mesh->SetRelativeScale3D(Scale);
		if (CubeMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CubeMesh.Object);
		}
		return Mesh;
	};

	// Wall section (240 wide x 220 tall, thin in Y) with a 90x70 hole at center (z=110).
	// Planks: left block, right block, top block, bottom block around the hole.
	AddBox(TEXT("WallLeft"), FVector(-82.f, 0.f, 110.f), FVector(0.75f, 0.14f, 2.2f));
	AddBox(TEXT("WallRight"), FVector(82.f, 0.f, 110.f), FVector(0.75f, 0.14f, 2.2f));
	AddBox(TEXT("WallTop"), FVector(0.f, 0.f, 182.f), FVector(0.9f, 0.14f, 0.76f));
	AddBox(TEXT("WallBottom"), FVector(0.f, 0.f, 38.f), FVector(0.9f, 0.14f, 0.76f));

	// Splinters around the hole (angled thin boxes).
	const FVector SplinterLocs[] = {
		FVector(-38.f, -10.f, 148.f), FVector(30.f, -12.f, 152.f), FVector(-20.f, -11.f, 72.f),
		FVector(42.f, -9.f, 80.f), FVector(0.f, -13.f, 140.f)
	};
	const FRotator SplinterRots[] = {
		FRotator(0.f, 0.f, 35.f), FRotator(0.f, 0.f, -30.f), FRotator(0.f, 0.f, 70.f),
		FRotator(0.f, 0.f, -65.f), FRotator(20.f, 0.f, 10.f)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(SplinterLocs); ++i)
	{
		AddBox(*FString::Printf(TEXT("Splinter_%d"), i), SplinterLocs[i], FVector(0.55f, 0.07f, 0.1f), SplinterRots[i]);
	}

	// Stage visuals (toggled by RefreshStageVisuals):
	WedgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wedge"));
	WedgeMesh->SetupAttachment(Root);
	WedgeMesh->SetRelativeLocation(FVector(0.f, -14.f, 110.f));
	WedgeMesh->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	WedgeMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.7f));
	if (ConeMesh.Succeeded())
	{
		WedgeMesh->SetStaticMesh(ConeMesh.Object);
	}

	BoardMesh = AddBox(TEXT("RepairBoard"), FVector(0.f, -10.f, 110.f), FVector(1.05f, 0.1f, 0.85f));
	TarMesh = AddBox(TEXT("TarSeam"), FVector(0.f, -17.f, 110.f), FVector(1.1f, 0.06f, 0.9f));
}

void ABreachRepairPoint::BeginPlay()
{
	Super::BeginPlay();

	if (WoodMaterial)
	{
		BoardMesh->SetMaterial(0, WoodMaterial);
	}
	if (DamagedWoodMaterial)
	{
		for (UActorComponent* Comp : GetComponents())
		{
			if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
			{
				if (Mesh != BoardMesh && Mesh != TarMesh && Mesh != WedgeMesh)
				{
					Mesh->SetMaterial(0, DamagedWoodMaterial);
				}
			}
		}
	}

	if (bStartsSealed)
	{
		bActive = false;
		RepairStage = 0;
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	else
	{
		bActive = true;
		if (FloodSystem)
		{
			FloodSystem->RegisterBreach(this);
		}
	}

	RefreshStageVisuals();
}

void ABreachRepairPoint::ActivateBreach()
{
	if (bActive)
	{
		return;
	}
	bActive = true;
	RepairStage = 0;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	RefreshStageVisuals();
	if (FloodSystem)
	{
		FloodSystem->RegisterBreach(this);
	}
	UE_LOG(LogFPSGame, Warning, TEXT("Breach opened (%.0f/min): old hull seam burst under storm load"), LeakRateOpen);
}

void ABreachRepairPoint::ForceStage(int32 NewStage)
{
	RepairStage = FMath::Clamp(NewStage, 0, 5);
	RefreshStageVisuals();
	UE_LOG(LogFPSGame, Warning, TEXT("Breach forced to stage %d (leak %.1f/min)"), RepairStage, GetCurrentLeakRate());
}

void ABreachRepairPoint::RefreshStageVisuals()
{
	WedgeMesh->SetVisibility(RepairStage >= 1);
	BoardMesh->SetVisibility(RepairStage >= 3);
	TarMesh->SetVisibility(RepairStage >= 5);
}

float ABreachRepairPoint::GetCurrentLeakRate() const
{
	switch (RepairStage)
	{
	case 0: return LeakRateOpen;				// open jet
	case 1: return LeakRateOpen * 0.20f;		// wedged: drips
	case 2: return LeakRateOpen * 0.20f;		// trimmed: edges clean, still open
	case 3: return LeakRateOpen * 0.55f;		// board nailed: leaks around edges
	case 4: return LeakRateOpen * 0.10f;		// oakumed: mostly sealed
	default: return LeakRateOpen * (bTarHot ? 0.05f : 0.60f); // tarred (hot/cold)
	}
}

FText ABreachRepairPoint::GetInteractionPrompt() const
{
	if (!bActive)
	{
		return FText::GetEmpty();
	}
	switch (RepairStage)
	{
	case 0: return FText::FromString(TEXT("Забить клин в пробоину"));
	case 1: return FText::FromString(TEXT("Обровнять щепки топором"));
	case 2: return FText::FromString(TEXT("Приложить дубовую доску и забить гвозди"));
	case 3: return FText::FromString(TEXT("Конопатить паклей"));
	case 4: return FText::FromString(TEXT("Промазать горячей смолой"));
	default: return FText::FromString(TEXT("Заделано — течи нет"));
	}
}

float ABreachRepairPoint::GetInteractionDuration() const
{
	switch (RepairStage)
	{
	case 0: return 3.f;
	case 1: return 4.f;
	case 2: return 6.f;
	case 3: return 5.f;
	case 4: return 4.f;
	default: return 0.f;
	}
}

void ABreachRepairPoint::OnInteractionCompleted(AActor* Interactor)
{
	if (!bActive || RepairStage >= 5)
	{
		return;
	}

	// Nail stage: defect chance from interaction skill (apprentice bends nails).
	if (RepairStage == 2 && Interactor)
	{
		if (const UInteractionComponent* Interaction = Interactor->FindComponentByClass<UInteractionComponent>())
		{
			const float DefectChance = FMath::Clamp(0.38f - 0.08f * Interaction->SkillLevel, 0.08f, 0.35f);
			if (FMath::FRand() < DefectChance)
			{
				++WastedNails;
				UE_LOG(LogFPSGame, Warning, TEXT("Breach repair: nail bent (skill %.1f, defect %.0f%%), wasted nails=%d"),
					Interaction->SkillLevel, DefectChance * 100.f, WastedNails);
			}
		}
	}

	++RepairStage;
	RefreshStageVisuals();
	UE_LOG(LogFPSGame, Log, TEXT("Breach stage %d complete, leak now %.1f/min (tar hot: %s)"),
		RepairStage, GetCurrentLeakRate(), bTarHot ? TEXT("yes") : TEXT("no"));
}
