#include "FPSWeapon.h"
#include "Engine/DamageEvents.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AFPSWeapon::AFPSWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	ReceiverMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReceiverMesh"));
	ReceiverMesh->SetupAttachment(Root);
	ReceiverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrelMesh"));
	BarrelMesh->SetupAttachment(Root);
	BarrelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BarrelMesh->SetRelativeLocation(FVector(45.f, 0.f, 4.f));

	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlashLight"));
	MuzzleFlashLight->SetupAttachment(Root);
	MuzzleFlashLight->SetRelativeLocation(FVector(85.f, 0.f, 4.f));
	MuzzleFlashLight->SetIntensity(0.f);
	MuzzleFlashLight->SetLightColor(FColor::Orange);
	MuzzleFlashLight->SetAttenuationRadius(600.f);
	MuzzleFlashLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CubeMesh.Succeeded())
	{
		ReceiverMesh->SetStaticMesh(CubeMesh.Object);
		ReceiverMesh->SetRelativeScale3D(FVector(0.7f, 0.12f, 0.16f));
	}
	if (CylinderMesh.Succeeded())
	{
		BarrelMesh->SetStaticMesh(CylinderMesh.Object);
		BarrelMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.06f));
		BarrelMesh->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	}
}

void AFPSWeapon::BeginPlay()
{
	Super::BeginPlay();
	AmmoInMagazine = MagazineSize;
	ReserveAmmo = MagazineSize * 4;
}

void AFPSWeapon::SetOwnerPawn(APawn* InPawn, UCameraComponent* InCamera)
{
	OwnerPawn = InPawn;
	OwnerCamera = InCamera;
}

void AFPSWeapon::Fire()
{
	if (bIsReloading || AmmoInMagazine <= 0)
	{
		if (AmmoInMagazine <= 0)
		{
			Reload();
		}
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float Interval = 60.f / FMath::Max(1.f, FireRateRPM);
	if (Now - LastFireTime < Interval)
	{
		return;
	}
	LastFireTime = Now;
	--AmmoInMagazine;

	const FVector Start = OwnerCamera ? OwnerCamera->GetComponentLocation() : GetActorLocation();
	const FVector Direction = OwnerCamera ? OwnerCamera->GetComponentRotation().Vector() : GetActorForwardVector();
	const FVector End = Start + Direction * Range;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (OwnerPawn)
	{
		Params.AddIgnoredActor(OwnerPawn);
	}
	Params.bTraceComplex = false;

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	const FVector TraceEnd = bHit ? Hit.Location : End;
	DrawDebugLine(GetWorld(), Start, TraceEnd, FColor::Yellow, false, 0.06f, 0, 1.5f);

	if (bHit && Hit.GetActor())
	{
		FDamageEvent DamageEvent;
		Hit.GetActor()->TakeDamage(Damage, DamageEvent, OwnerPawn ? OwnerPawn->GetController() : nullptr, this);
	}

	// Muzzle flash + tiny camera kick.
	MuzzleFlashLight->SetIntensity(8.f);
	GetWorldTimerManager().ClearTimer(MuzzleTimerHandle);
	GetWorldTimerManager().SetTimer(MuzzleTimerHandle, this, &AFPSWeapon::HideMuzzleFlash, 0.05f, false);

	if (OwnerPawn && OwnerPawn->GetController())
	{
		OwnerPawn->AddControllerPitchInput(-0.35f);
	}

	UE_LOG(LogFPSGame, Verbose, TEXT("Fire: ammo=%d hit=%s"), AmmoInMagazine, bHit ? TEXT("yes") : TEXT("no"));
}

void AFPSWeapon::Reload()
{
	if (bIsReloading || ReserveAmmo <= 0 || AmmoInMagazine >= MagazineSize)
	{
		return;
	}
	bIsReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimerHandle, this, &AFPSWeapon::FinishReload, ReloadTimeSeconds, false);
}

void AFPSWeapon::FinishReload()
{
	const int32 Needed = MagazineSize - AmmoInMagazine;
	const int32 Taken = FMath::Min(Needed, ReserveAmmo);
	AmmoInMagazine += Taken;
	ReserveAmmo -= Taken;
	bIsReloading = false;
}

void AFPSWeapon::HideMuzzleFlash()
{
	MuzzleFlashLight->SetIntensity(0.f);
}
