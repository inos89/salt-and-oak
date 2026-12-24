#include "NavigatorHenrik.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

ANavigatorHenrik::ANavigatorHenrik()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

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
	const auto AddCyl = [&](const FString& Name, FVector Loc, FVector Scale, FRotator Rot)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeRotation(Rot);
		Mesh->SetRelativeScale3D(Scale);
		if (CylinderMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CylinderMesh.Object);
		}
		return Mesh;
	};

	// Seated figure facing +X: crate seat, pelvis, leaning torso, head.
	AddBox(TEXT("SeatCrate"), FVector(-6.f, 0.f, 24.f), FVector(0.55f, 0.55f, 0.48f));
	AddBox(TEXT("Coat_Pelvis"), FVector(-4.f, 0.f, 56.f), FVector(0.42f, 0.4f, 0.22f));
	AddBox(TEXT("Coat_Torso"), FVector(-9.f, 0.f, 92.f), FVector(0.4f, 0.38f, 0.62f), FRotator(14.f, 0.f, 0.f));
	AddBox(TEXT("Coat_ShoulderL"), FVector(-2.f, -21.f, 112.f), FVector(0.34f, 0.16f, 0.18f));
	AddBox(TEXT("Coat_ShoulderR"), FVector(-2.f, 21.f, 112.f), FVector(0.34f, 0.16f, 0.18f));

	UStaticMeshComponent* Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Skin_Head"));
	Head->SetupAttachment(Root);
	Head->SetRelativeLocation(FVector(-1.f, 0.f, 134.f));
	Head->SetRelativeScale3D(FVector(0.24f, 0.22f, 0.27f));
	if (SphereMesh.Succeeded())
	{
		Head->SetStaticMesh(SphereMesh.Object);
	}
	UStaticMeshComponent* Hair = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hair"));
	Hair->SetupAttachment(Root);
	Hair->SetRelativeLocation(FVector(-4.f, 0.f, 142.f));
	Hair->SetRelativeScale3D(FVector(0.25f, 0.23f, 0.16f));
	if (SphereMesh.Succeeded())
	{
		Hair->SetStaticMesh(SphereMesh.Object);
	}

	// Legs: thighs forward (+X), shins down, boots. Left thigh carries the wound bandage.
	AddBox(TEXT("Coat_ThighL"), FVector(24.f, -13.f, 52.f), FVector(0.58f, 0.17f, 0.17f));
	AddBox(TEXT("Coat_ThighR"), FVector(24.f, 13.f, 52.f), FVector(0.58f, 0.17f, 0.17f));
	AddBox(TEXT("Coat_ShinL"), FVector(50.f, -13.f, 26.f), FVector(0.16f, 0.16f, 0.52f));
	AddBox(TEXT("Coat_ShinR"), FVector(50.f, 13.f, 26.f), FVector(0.16f, 0.16f, 0.52f));
	AddBox(TEXT("BootL"), FVector(58.f, -13.f, 6.f), FVector(0.3f, 0.15f, 0.12f));
	AddBox(TEXT("BootR"), FVector(58.f, 13.f, 6.f), FVector(0.3f, 0.15f, 0.12f));

	BandageMesh = AddCyl(TEXT("Bandage_ThighL"), FVector(30.f, -13.f, 52.f), FVector(0.26f, 0.26f, 0.34f), FRotator(0.f, 90.f, 0.f));

	// Arms: left forearm to lap holding a broken sword fragment, right arm limp.
	AddBox(TEXT("Coat_ArmL"), FVector(12.f, -24.f, 82.f), FVector(0.5f, 0.13f, 0.14f), FRotator(0.f, 0.f, -35.f));
	AddBox(TEXT("BladeFragment"), FVector(38.f, -16.f, 64.f), FVector(0.55f, 0.07f, 0.03f), FRotator(0.f, -20.f, 8.f));
	AddBox(TEXT("Coat_ArmR"), FVector(-6.f, 26.f, 78.f), FVector(0.14f, 0.13f, 0.55f), FRotator(0.f, 0.f, 18.f));
	AddBox(TEXT("Skin_HandL"), FVector(34.f, -18.f, 68.f), FVector(0.14f, 0.12f, 0.1f));

	// Crutch leaning at his right side + chart bundle on the floor by his feet
	AddCyl(TEXT("Crutch"), FVector(-2.f, 34.f, 55.f), FVector(0.07f, 0.07f, 1.1f), FRotator(0.f, 0.f, 16.f));
	AddBox(TEXT("Crutch_Top"), FVector(-16.f, 37.f, 108.f), FVector(0.1f, 0.34f, 0.08f), FRotator(0.f, 0.f, 16.f));
}

void ANavigatorHenrik::BeginPlay()
{
	Super::BeginPlay();
	RefreshState();

	if (BandageCleanMaterial)
	{
		BandageMesh->SetMaterial(0, BandageCleanMaterial);
	}
	for (UActorComponent* Comp : GetComponents())
	{
		if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
		{
			const FString Name = Mesh->GetName();
			if (Mesh == BandageMesh)
			{
				continue;
			}
			if (SkinMaterial && Name.Contains(TEXT("Skin")))
			{
				Mesh->SetMaterial(0, SkinMaterial);
			}
			else if (IronMaterial && (Name.Contains(TEXT("Blade"))))
			{
				Mesh->SetMaterial(0, IronMaterial);
			}
			else if (CoatMaterial)
			{
				Mesh->SetMaterial(0, CoatMaterial);
			}
		}
	}
}

void ANavigatorHenrik::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bTreated && Fever > 25.f)
	{
		// A reopened wound festers: fever lingers instead of breaking overnight.
		const float Rate = bStormSetback ? 0.15f : 1.5f;
		Fever = FMath::Max(25.f, Fever - DeltaSeconds * Rate);
	}
}

void ANavigatorHenrik::ApplyStormSetback()
{
	if (bStormSetback)
	{
		return;
	}
	bStormSetback = true;
	Fever = FMath::Min(100.f, Fever + 24.f);
	Trust = FMath::Max(0.f, Trust - 8.f);
	RefreshState();
	UE_LOG(LogFPSGame, Warning, TEXT("Henrik: old thigh wound reopened when the lazaret brace shifted. Fever %.0f, Trust %.0f, State %d"),
		Fever, Trust, State);
}

void ANavigatorHenrik::RefreshState()
{
	State = (Trust >= 60.f) ? 1 : (Trust < 20.f ? 2 : 0);
}

FText ANavigatorHenrik::GetDialogueLine() const
{
	if (Fever > 60.f)
	{
		return FText::FromString(TEXT("Генрих (бред): «Запад… нет… держи на закат, я сказал…»"));
	}
	if (bStormSetback)
	{
		return FText::FromString(TEXT("Генрих (сквозь зубы): «Повязка… снова открылась. Держи курс сам, плотник, пока я не в счёт.»"));
	}
	switch (State)
	{
	case 1: return FText::FromString(TEXT("Генрих: «Два румба правее рифов — там отмель. Не останавливайся, плотник.»"));
	case 2: return FText::FromString(TEXT("Генрих: «Уходи. Я сам. Оставь карту.»"));
	default: return FText::FromString(TEXT("Генрих: «Держи на закат. Остальное — потом.»"));
	}
}

FText ANavigatorHenrik::GetInteractionPrompt() const
{
	switch (TreatmentStage)
	{
	case 0: return FText::FromString(TEXT("Осмотреть повязку Генриха"));
	case 1: return FText::FromString(TEXT("Размочить повязку тёплым вином"));
	case 2: return FText::FromString(TEXT("Промыть рану ромом"));
	case 3: return FText::FromString(TEXT("Наложить чистую повязку с живицей"));
	default: return GetDialogueLine();
	}
}

float ANavigatorHenrik::GetInteractionDuration() const
{
	switch (TreatmentStage)
	{
	case 0: return 0.8f;
	case 1: return 3.f;
	case 2: return 3.f;
	case 3: return 4.f;
	default: return 0.5f;
	}
}

void ANavigatorHenrik::OnInteractionCompleted(AActor* Interactor)
{
	switch (TreatmentStage)
	{
	case 0:
		UE_LOG(LogFPSGame, Log, TEXT("Henrik: old dressing is dried onto the thigh wound; pulling it off dry would restart the bleeding."));
		break;
	case 1:
		if (BandageWetMaterial)
		{
			BandageMesh->SetMaterial(0, BandageWetMaterial);
		}
		Trust += 8.f;
		UE_LOG(LogFPSGame, Log, TEXT("Henrik: dressing soaked soft with warm wine. Trust %.0f"), Trust);
		break;
	case 2:
		Trust += 12.f;
		Fever = FMath::Max(0.f, Fever - 5.f);
		UE_LOG(LogFPSGame, Log, TEXT("Henrik flinches at the rum (pain, but clean). Trust %.0f, fever %.0f"), Trust, Fever);
		break;
	case 3:
		if (BandageCleanMaterial)
		{
			BandageMesh->SetMaterial(0, BandageCleanMaterial);
		}
		Trust += 12.f;
		Debt += 10.f;
		bTreated = true;
		UE_LOG(LogFPSGame, Log, TEXT("Henrik: clean boiled dressing + pine resin fixed. Trust %.0f, Debt %.0f — fever breaks."), Trust, Debt);
		break;
	default:
		UE_LOG(LogFPSGame, Log, TEXT("Henrik (State=%d Trust=%.0f Debt=%.0f Fever=%.0f): %s"),
			State, Trust, Debt, Fever, *GetDialogueLine().ToString());
		break;
	}

	RefreshState();
	++TreatmentStage;
	if (TreatmentStage > 3)
	{
		TreatmentStage = 4;
	}
}
