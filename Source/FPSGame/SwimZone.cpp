#include "SwimZone.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FPSGame.h"
#include "GameFramework/PhysicsVolume.h"
#include "WaterBodyActor.h"
#include "WaterBodyComponent.h"
#include "WaterBodyTypes.h"
#include "WaterWaves.h"

ASwimZone::ASwimZone()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ASwimZone::BeginPlay()
{
	Super::BeginPlay();

	// No explicit water body assigned: take the first Water plugin water body in the level.
	if (!WaterBodyActor)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AWaterBody> It(World); It; ++It)
			{
				WaterBodyActor = *It;
				break;
			}
		}
	}

	if (AWaterBody* Body = Cast<AWaterBody>(WaterBodyActor))
	{
		// Built-in ocean swell: the Gerstner wave asset shipped with the Water plugin. Python cannot
		// assign class-typed properties on the level actor, so make sure the ocean actually has waves.
		// The asset is a UWaterWavesAsset; AWaterBody expects a UWaterWavesBase instance, so wrap it
		// into a UWaterWavesAssetReference owned by the body.
		if (!Body->GetWaterWaves())
		{
			UWaterWavesAsset* OceanAsset = LoadObject<UWaterWavesAsset>(nullptr, TEXT("/Water/Waves/GerstnerWaves_Ocean.GerstnerWaves_Ocean"));
			if (OceanAsset)
			{
				UWaterWavesAssetReference* WavesRef = NewObject<UWaterWavesAssetReference>(Body, TEXT("OceanWavesRef"));
				WavesRef->SetWaterWavesAsset(OceanAsset);
				Body->SetWaterWaves(WavesRef);
				UE_LOG(LogFPSGame, Log, TEXT("SWIMZONE: assigned ocean waves %s (max wave height %.0f cm)"), *OceanAsset->GetName(), WavesRef->GetMaxWaveHeight());
			}
			else
			{
				UE_LOG(LogFPSGame, Warning, TEXT("SWIMZONE: ocean waves asset /Water/Waves/GerstnerWaves_Ocean not found, surface stays flat"));
			}
		}
		else
		{
			UE_LOG(LogFPSGame, Log, TEXT("SWIMZONE: water body already has waves %.0f cm max"), Body->GetWaterWaves()->GetMaxWaveHeight());
		}

		// Underwater look: if the water body has no underwater post process material, assign the one
		// shipped with the Water plugin and rebuild its dynamic instance.
		if (UWaterBodyComponent* BodyComp = Body->GetWaterBodyComponent())
		{
			if (!BodyComp->GetUnderwaterPostProcessMaterialInstance())
			{
				// UE 5.9 ships the underwater post process as MI_UnderWater_PostProcess_Volume_Custom
				// (instance of M_UnderWater_PostProcess_Volume); the unsuffixed name does not exist.
				static const TCHAR* PostProcessCandidates[] = {
					TEXT("/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume_Custom.MI_UnderWater_PostProcess_Volume_Custom"),
					TEXT("/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume.MI_UnderWater_PostProcess_Volume"),
				};
				bool bAssigned = false;
				for (const TCHAR* Path : PostProcessCandidates)
				{
					if (UMaterialInterface* UnderwaterMat = LoadObject<UMaterialInterface>(nullptr, Path))
					{
						BodyComp->SetUnderwaterPostProcessMaterial(UnderwaterMat);
						UE_LOG(LogFPSGame, Log, TEXT("SWIMZONE: underwater post process set to %s"), *UnderwaterMat->GetName());
						bAssigned = true;
						break;
					}
				}
				if (!bAssigned)
				{
					UE_LOG(LogFPSGame, Warning, TEXT("SWIMZONE: underwater post process material not found"));
				}
			}
		}
	}
	else
	{
		UE_LOG(LogFPSGame, Warning, TEXT("SWIMZONE: no AWaterBody linked (water columns stay flat)"));
	}

	// Water physics volume: the pawn's capsule is pointed at it while inside the water column,
	// which makes CharacterMovementComponent switch to its native swimming mode.
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	WaterVolume = GetWorld() ? GetWorld()->SpawnActor<APhysicsVolume>(APhysicsVolume::StaticClass(), GetActorTransform(), Params) : nullptr;
	if (WaterVolume)
	{
		WaterVolume->bWaterVolume = true;
		WaterVolume->FluidFriction = FluidFriction;
		WaterVolume->TerminalVelocity = TerminalVelocity;
		WaterVolume->SetActorEnableCollision(false);
		WaterVolume->SetActorHiddenInGame(true);
	}

	UE_LOG(LogFPSGame, Log, TEXT("SWIMZONE %s: gameplay column %.0fx%.0f cm, depth %.0f, water body=%s, volume=%s"),
		*GetName(), HalfExtent.X * 2.f, HalfExtent.Y * 2.f, Depth,
		WaterBodyActor ? *WaterBodyActor->GetName() : TEXT("none"), WaterVolume ? TEXT("ok") : TEXT("missing"));
}

bool ASwimZone::IsInsideXY(const FVector& WorldLocation) const
{
	const FVector Origin = GetActorLocation();
	return FMath::Abs(WorldLocation.X - Origin.X) <= HalfExtent.X && FMath::Abs(WorldLocation.Y - Origin.Y) <= HalfExtent.Y;
}

float ASwimZone::GetSurfaceZAt(const FVector& WorldLocation) const
{
	float SurfaceZ = GetActorLocation().Z;
	FVector Normal = FVector::UpVector;
	FVector Velocity = FVector::ZeroVector;
	float WaterDepth = 0.f;
	GetWaterSampleAt(WorldLocation, SurfaceZ, Normal, Velocity, WaterDepth);
	return SurfaceZ;
}

bool ASwimZone::GetWaterSampleAt(const FVector& WorldLocation, float& OutSurfaceZ, FVector& OutSurfaceNormal, FVector& OutSurfaceVelocity, float& OutWaterDepth) const
{
	// Ask the Water plugin water body for its surface at this spot: height (Gerstner swell
	// included when the body evaluates waves on the CPU), normal (slope), velocity (orbital
	// motion / current) and depth (distance down to the riverbed / seabed).
	if (const AWaterBody* Body = Cast<AWaterBody>(WaterBodyActor))
	{
		if (const UWaterBodyComponent* BodyComp = Body->GetWaterBodyComponent())
		{
			// GetWaterSurfaceInfoAtLocation() never requests waves; query directly with IncludeWaves so
			// the surface height, slope and orbital velocity carry the Gerstner swell.
			const EWaterBodyQueryFlags QueryFlags =
				EWaterBodyQueryFlags::ComputeLocation | EWaterBodyQueryFlags::ComputeNormal |
				EWaterBodyQueryFlags::ComputeVelocity | EWaterBodyQueryFlags::ComputeDepth |
				EWaterBodyQueryFlags::IncludeWaves;
			const TValueOrError<FWaterBodyQueryResult, EWaterBodyQueryError> Query =
				BodyComp->TryQueryWaterInfoClosestToWorldLocation(WorldLocation, QueryFlags);
			if (Query.HasValue())
			{
				const FWaterBodyQueryResult& Result = Query.GetValue();
				OutSurfaceZ = Result.GetWaterSurfaceLocation().Z;
				OutSurfaceNormal = Result.GetWaterSurfaceNormal();
				OutSurfaceVelocity = Result.GetVelocity();
				OutWaterDepth = Result.GetWaterSurfaceDepth();
				return true;
			}
		}
	}
	OutSurfaceZ = GetActorLocation().Z;
	OutSurfaceNormal = FVector::UpVector;
	OutSurfaceVelocity = FVector::ZeroVector;
	OutWaterDepth = 0.f;
	return false;
}
