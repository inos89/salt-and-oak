#include "BoardingLadder.h"
#include "FPSCharacter.h"
#include "FPSGame.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

ABoardingLadder::ABoardingLadder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

FVector ABoardingLadder::GetBoardLocation() const
{
	return GetActorTransform().TransformPosition(BoardOffset);
}

void ABoardingLadder::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!CubeMesh || !GetWorld())
	{
		return;
	}

	auto MakePart = [this, CubeMesh](const FVector& RelLoc, const FVector& RelScale, UMaterialInterface* Mat) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(Root);
		Part->SetStaticMesh(CubeMesh);
		Part->SetRelativeLocation(RelLoc);
		Part->SetRelativeScale3D(RelScale);
		// Targetable by the interaction trace (ECC_Visibility) but must not block the swimmer.
		Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Part->SetCollisionResponseToAllChannels(ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		if (Mat)
		{
			Part->SetMaterial(0, Mat);
		}
		Part->RegisterComponent();
		RungMeshes.Add(Part);
		return Part;
	};

	const float Length = FMath::Max(100.f, LadderLength);
	const float HalfWidth = FMath::Max(20.f, LadderWidth * 0.5f);

	// Two side ropes from the rail down past the waterline.
	const float RopeScaleZ = Length / 100.f;
	MakePart(FVector(-HalfWidth, 0.f, -Length * 0.5f), FVector(0.045f, 0.045f, RopeScaleZ), RopeMaterial);
	MakePart(FVector(HalfWidth, 0.f, -Length * 0.5f), FVector(0.045f, 0.045f, RopeScaleZ), RopeMaterial);

	// Wooden rungs.
	const float Spacing = FMath::Max(18.f, RungSpacing);
	int32 Rungs = 0;
	for (float Z = -Spacing; Z >= -Length + 10.f; Z -= Spacing)
	{
		MakePart(FVector(0.f, 0.f, Z), FVector(LadderWidth / 100.f, 0.075f, 0.045f), WoodMaterial ? WoodMaterial : RopeMaterial);
		++Rungs;
	}

	UE_LOG(LogFPSGame, Log, TEXT("BoardingLadder %s: %d rungs, length %.0f cm, board point (%.0f, %.0f, %.0f)"),
		*GetName(), Rungs, Length, GetBoardLocation().X, GetBoardLocation().Y, GetBoardLocation().Z);
}

bool ABoardingLadder::CanInteract(AActor* Interactor) const
{
	// Only a swimmer in the water can grab the ladder.
	const AFPSCharacter* Char = Cast<AFPSCharacter>(Interactor);
	return Char && Char->IsInWater();
}

void ABoardingLadder::OnInteractionCompleted(AActor* Interactor)
{
	AFPSCharacter* Char = Cast<AFPSCharacter>(Interactor);
	if (!Char)
	{
		return;
	}
	const FVector Target = GetBoardLocation();
	Char->SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* Move = Char->GetCharacterMovement())
	{
		Move->Velocity = FVector::ZeroVector;
		Move->SetMovementMode(MOVE_Walking);
	}
	UE_LOG(LogFPSGame, Log, TEXT("BoardingLadder: %s climbed aboard to (%.0f, %.0f, %.0f)"), *Char->GetName(), Target.X, Target.Y, Target.Z);
}
