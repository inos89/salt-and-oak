#include "DeckHatch.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

ADeckHatch::ADeckHatch()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// Frame: 4 border boxes around a 180x120 cm opening (visual only, no hole in the deck).
	const FVector FrameOffsets[] = {
		FVector(0.f, -65.f, 6.f), FVector(0.f, 65.f, 6.f),
		FVector(-95.f, 0.f, 6.f), FVector(95.f, 0.f, 6.f)
	};
	const FVector FrameScales[] = {
		FVector(1.9f, 0.1f, 0.12f), FVector(1.9f, 0.1f, 0.12f),
		FVector(0.1f, 1.2f, 0.12f), FVector(0.1f, 1.2f, 0.12f)
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(FrameOffsets); ++i)
	{
		UStaticMeshComponent* Frame = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Frame_%d"), i));
		Frame->SetupAttachment(Root);
		Frame->SetRelativeLocation(FrameOffsets[i]);
		Frame->SetRelativeScale3D(FrameScales[i]);
		if (CubeMesh.Succeeded())
		{
			Frame->SetStaticMesh(CubeMesh.Object);
		}
	}

	// Lid hangs on the back hinge (X axis at Y=-60), extends toward +Y when closed.
	LidPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LidPivot"));
	LidPivot->SetupAttachment(Root);
	LidPivot->SetRelativeLocation(FVector(0.f, -60.f, 12.f));

	LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
	LidMesh->SetupAttachment(LidPivot);
	LidMesh->SetRelativeLocation(FVector(0.f, 60.f, 0.f));
	LidMesh->SetRelativeScale3D(FVector(1.8f, 1.2f, 0.08f));
	if (CubeMesh.Succeeded())
	{
		LidMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ADeckHatch::BeginPlay()
{
	Super::BeginPlay();

	if (WoodMaterial)
	{
		for (UActorComponent* Comp : GetComponents())
		{
			if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
			{
				if (Mesh != LidMesh)
				{
					Mesh->SetMaterial(0, WoodMaterial);
				}
			}
		}
	}
	if (GrateMaterial)
	{
		LidMesh->SetMaterial(0, GrateMaterial);
	}
}

void ADeckHatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CurrentAngle = FMath::FInterpTo(CurrentAngle, TargetAngle, DeltaSeconds, 3.0f);
	// Hinge runs along X: opening rotation is Roll (around X), lifting +Y toward +Z.
	LidPivot->SetRelativeRotation(FRotator(0.f, 0.f, CurrentAngle));
}

FText ADeckHatch::GetInteractionPrompt() const
{
	return bIsOpen ? FText::FromString(TEXT("Закрыть люк")) : FText::FromString(TEXT("Открыть люк"));
}

void ADeckHatch::OnInteractionCompleted(AActor* Interactor)
{
	bIsOpen = !bIsOpen;
	TargetAngle = bIsOpen ? 105.f : 0.f;
	UE_LOG(LogFPSGame, Log, TEXT("DeckHatch %s by %s"), bIsOpen ? TEXT("opened") : TEXT("closed"),
		Interactor ? *Interactor->GetName() : TEXT("nullptr"));
}
