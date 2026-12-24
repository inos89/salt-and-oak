#include "HoldFloodSystem.h"
#include "ShipRoot.h"
#include "BreachRepairPoint.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "UObject/ConstructorHelpers.h"

AHoldFloodSystem::AHoldFloodSystem()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// Trough frame (open box): floor + 4 walls, water plane rises inside.
	const auto AddBox = [&](const FString& Name, FVector Loc, FVector Scale)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeScale3D(Scale);
		if (CubeMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CubeMesh.Object);
		}
		return Mesh;
	};

	AddBox(TEXT("TroughFloor"), FVector(0.f, 0.f, -9.f), FVector(8.f, 3.6f, 0.18f));
	AddBox(TEXT("TroughWallN"), FVector(0.f, -175.f, 85.f), FVector(8.f, 0.18f, 1.9f));
	AddBox(TEXT("TroughWallS"), FVector(0.f, 175.f, 85.f), FVector(8.f, 0.18f, 1.9f));
	AddBox(TEXT("TroughWallW"), FVector(-395.f, 0.f, 85.f), FVector(0.18f, 3.6f, 1.9f));
	AddBox(TEXT("TroughWallE"), FVector(395.f, 0.f, 85.f), FVector(0.18f, 3.6f, 1.9f));

	WaterPlane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WaterPlane"));
	WaterPlane->SetupAttachment(Root);
	WaterPlane->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	WaterPlane->SetRelativeScale3D(FVector(7.6f, 3.2f, 0.08f));
	WaterPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		WaterPlane->SetStaticMesh(CubeMesh.Object);
	}
}

void AHoldFloodSystem::BeginPlay()
{
	Super::BeginPlay();

	if (WaterMaterial)
	{
		WaterPlane->SetMaterial(0, WaterMaterial);
	}

	UE_LOG(LogFPSGame, Log, TEXT("HoldFloodSystem: V=%.0f/%.0f (demo timescale x%.0f)"), WaterVolume, Capacity, TimeScale);
}

void AHoldFloodSystem::RegisterBreach(ABreachRepairPoint* Breach)
{
	if (Breach && !Breaches.Contains(Breach))
	{
		Breaches.Add(Breach);
		UE_LOG(LogFPSGame, Log, TEXT("HoldFloodSystem: breach registered, leak %.1f/min"), Breach->GetCurrentLeakRate());
	}
}

int32 AHoldFloodSystem::CountUnsealedBreaches() const
{
	int32 Unsealed = 0;
	for (const ABreachRepairPoint* Breach : Breaches)
	{
		if (Breach && Breach->bActive && Breach->RepairStage < 5)
		{
			++Unsealed;
		}
	}
	return Unsealed;
}

void AHoldFloodSystem::PumpStroke(float Units)
{
	const float Before = WaterVolume;
	WaterVolume = FMath::Max(0.f, WaterVolume - Units);
	UE_LOG(LogFPSGame, Log, TEXT("Pump stroke: -%.1f (V %.0f -> %.0f)"), Units, Before, WaterVolume);
}

void AHoldFloodSystem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	float Inflow = 0.f;
	Breaches.RemoveAll([](const ABreachRepairPoint* B) { return B == nullptr; });
	for (const ABreachRepairPoint* Breach : Breaches)
	{
		Inflow += Breach->GetCurrentLeakRate();
	}

	// Storm: wave wash inflow (+35/min at peak, gusting) and patch-tear rolls.
	const float Storm = FMath::Clamp(StormIntensity, 0.f, 1.f);
	if (ShipRootRef)
	{
		ShipRootRef->StormIntensity = Storm;
	}
	const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	Inflow += 35.f * Storm * (0.75f + 0.25f * FMath::Sin(T * 0.7f));
	InflowPerMinute = Inflow;

	StormCheckTimer += DeltaSeconds;
	if (StormCheckTimer >= 12.f && Storm > 0.01f)
	{
		StormCheckTimer = 0.f;
		int32 ActiveThreats = 0;
		for (const ABreachRepairPoint* Breach : Breaches)
		{
			if (Breach->RepairStage < 5)
			{
				++ActiveThreats;
			}
		}
		// Cascade limiter: never more than 2 critical threats at once.
		if (ActiveThreats < 2)
		{
			for (ABreachRepairPoint* Breach : Breaches)
			{
				if (Breach->RepairStage != 3 && Breach->RepairStage != 4)
				{
					continue;
				}
				float Chance = 0.15f * Storm;
				if (!Breach->bPatchOak) Chance += 0.35f * Storm;
				if (Breach->RepairStage == 3) Chance += 0.25f * Storm;
				if (FMath::FRand() < Chance)
				{
					UE_LOG(LogFPSGame, Warning, TEXT("Storm tore a patch off a breach (back to wedged, leak %.1f/min)"), Breach->LeakRateOpen * 0.2f);
					Breach->ForceStage(1);
					break;
				}
			}
		}
	}

	const float ScaledDt = DeltaSeconds * TimeScale;
	WaterVolume = FMath::Clamp(WaterVolume + Inflow * ScaledDt / 60.f, 0.f, 1200.f);

	const bool bCritical = WaterVolume >= Capacity;
	const bool bOverflow = WaterVolume >= OverflowThreshold;
	if (bOverflow && !bWasOverflowing)
	{
		UE_LOG(LogFPSGame, Warning, TEXT("Hold water OVERFLOW threshold (%.0f): ship losing stability, water reaching gun deck"), OverflowThreshold);
	}
	if (bCritical && !bWasCritical)
	{
		UE_LOG(LogFPSGame, Error, TEXT("Hold flooded completely (V=%.0f): ship founders in prototype (no restart yet)"), WaterVolume);
	}
	bWasOverflowing = bOverflow;
	bWasCritical = bCritical;

	// Water visual: trough 0..180cm rise mapped from 0..Capacity
	const float Fill01 = FMath::Clamp(WaterVolume / FMath::Max(1.f, Capacity), 0.f, 1.f);
	WaterPlane->SetRelativeLocation(FVector(0.f, 0.f, 6.f + Fill01 * 168.f));
}
