#include "CannonActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "FPSGame.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACannonActor::ACannonActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	const auto AddBox = [&](const FString& Name, USceneComponent* Parent, FVector Loc, FVector Scale, FRotator Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Parent);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeRotation(Rot);
		Mesh->SetRelativeScale3D(Scale);
		if (CubeMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CubeMesh.Object);
		}
		return Mesh;
	};
	const auto AddCyl = [&](const FString& Name, USceneComponent* Parent, FVector Loc, FVector Scale, FRotator Rot)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
		Mesh->SetupAttachment(Parent);
		Mesh->SetRelativeLocation(Loc);
		Mesh->SetRelativeRotation(Rot);
		Mesh->SetRelativeScale3D(Scale);
		if (CylinderMesh.Succeeded())
		{
			Mesh->SetStaticMesh(CylinderMesh.Object);
		}
		return Mesh;
	};

	// Rolling carriage group.
	CarriageRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CarriageRoot"));
	CarriageRoot->SetupAttachment(Root);

	for (int32 s = -1; s <= 1; s += 2)
	{
		AddBox(*FString::Printf(TEXT("Cheek_%d"), s), CarriageRoot, FVector(s * 34.f, -15.f, 66.f), FVector(0.13f, 1.9f, 0.62f));
		AddBox(*FString::Printf(TEXT("CheekTop_%d"), s), CarriageRoot, FVector(s * 34.f, -32.f, 107.f), FVector(0.13f, 1.35f, 0.2f));
	}
	AddBox(TEXT("TransomFront"), CarriageRoot, FVector(0.f, 45.f, 66.f), FVector(0.55f, 0.16f, 0.42f));
	AddBox(TEXT("TransomRear"), CarriageRoot, FVector(0.f, -85.f, 66.f), FVector(0.55f, 0.16f, 0.42f));
	AddCyl(TEXT("AxleFront"), CarriageRoot, FVector(0.f, 55.f, 32.f), FVector(0.13f, 0.13f, 1.3f), FRotator(0.f, 90.f, 0.f));
	AddCyl(TEXT("AxleRear"), CarriageRoot, FVector(0.f, -85.f, 32.f), FVector(0.13f, 0.13f, 1.3f), FRotator(0.f, 90.f, 0.f));

	int32 WheelIndex = 0;
	for (const float WX : {-56.f, 56.f})
	{
		for (const float WY : {55.f, -85.f})
		{
			AddCyl(*FString::Printf(TEXT("Wheel_%d"), WheelIndex++), CarriageRoot, FVector(WX, WY, 32.f), FVector(0.64f, 0.64f, 0.1f), FRotator(0.f, 90.f, 0.f));
		}
	}

	// Elevating wedge under the breech (visible after aiming stage).
	AddBox(TEXT("ElevatingWedge"), CarriageRoot, FVector(0.f, -78.f, 84.f), FVector(0.3f, 0.55f, 0.16f), FRotator(-12.f, 0.f, 0.f));

	// Barrel on its trunnion pivot (elevation = Roll around X on the pivot).
	BarrelPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BarrelPivot"));
	BarrelPivot->SetupAttachment(Root);
	BarrelPivot->SetRelativeLocation(FVector(0.f, 0.f, 102.f));

	UStaticMeshComponent* Barrel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Barrel"));
	Barrel->SetupAttachment(BarrelPivot);
	Barrel->SetRelativeLocation(FVector(0.f, 10.f, 0.f));
	Barrel->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Barrel->SetRelativeScale3D(FVector(0.3f, 0.3f, 2.9f));
	if (ConeMesh.Succeeded())
	{
		Barrel->SetStaticMesh(ConeMesh.Object);
	}

	UStaticMeshComponent* MuzzleRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MuzzleRing"));
	MuzzleRing->SetupAttachment(BarrelPivot);
	MuzzleRing->SetRelativeLocation(FVector(0.f, 158.f, 0.f));
	MuzzleRing->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	MuzzleRing->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.16f));
	if (CylinderMesh.Succeeded())
	{
		MuzzleRing->SetStaticMesh(CylinderMesh.Object);
	}

	UStaticMeshComponent* Cascabel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cascabel"));
	Cascabel->SetupAttachment(BarrelPivot);
	Cascabel->SetRelativeLocation(FVector(0.f, -140.f, 0.f));
	Cascabel->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.2f));
	if (SphereMesh.Succeeded())
	{
		Cascabel->SetStaticMesh(SphereMesh.Object);
	}

	AddCyl(TEXT("Trunnion"), BarrelPivot, FVector(0.f, 0.f, 0.f), FVector(0.18f, 0.18f, 1.0f), FRotator(0.f, 90.f, 0.f));

	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlashLight"));
	MuzzleFlashLight->SetupAttachment(BarrelPivot);
	MuzzleFlashLight->SetRelativeLocation(FVector(0.f, 175.f, 0.f));
	MuzzleFlashLight->SetIntensity(0.f);
	MuzzleFlashLight->SetLightColor(FColor::Orange);
	MuzzleFlashLight->SetAttenuationRadius(900.f);
	MuzzleFlashLight->SetCastShadows(false);
}

void ACannonActor::BeginPlay()
{
	Super::BeginPlay();

	for (UActorComponent* Comp : GetComponents())
	{
		if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Comp))
		{
			const FString Name = Mesh->GetName();
			if (IronMaterial && (Name.Contains(TEXT("Barrel")) || Name.Contains(TEXT("Muzzle")) || Name.Contains(TEXT("Cascabel")) || Name.Contains(TEXT("Trunnion"))))
			{
				Mesh->SetMaterial(0, IronMaterial);
			}
			else if (WoodMaterial)
			{
				Mesh->SetMaterial(0, WoodMaterial);
			}
		}
	}

	BarrelPivot->SetRelativeRotation(FRotator(0.f, 0.f, AimElevationDeg));
}

void ACannonActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TimeSinceFire += DeltaSeconds;

	if (bBrakeFailed)
	{
		// Unsecured carriage rides the heel and slams aft into the bulkhead every couple of seconds.
		const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		RecoilOffsetCm = -MaxRecoilCm * (0.62f + 0.16f * FMath::Abs(FMath::Sin(T * 1.9f)));
		BrakeSlapTimer += DeltaSeconds;
		if (BrakeSlapTimer >= 2.4f)
		{
			BrakeSlapTimer = 0.f;
			UE_LOG(LogFPSGame, Warning, TEXT("Cannon carriage slams into the bulkhead (stopper not secured)"));
		}
	}
	// Recoil: fast roll back, clamped by breeching ropes, then settle forward after a pause.
	else if (RecoilVelocityCmS > 0.5f)
	{
		RecoilOffsetCm = FMath::Max(-MaxRecoilCm, RecoilOffsetCm - RecoilVelocityCmS * DeltaSeconds);
		RecoilVelocityCmS *= FMath::Exp(-3.2f * DeltaSeconds);
		if (RecoilOffsetCm <= -MaxRecoilCm + 0.5f && RecoilVelocityCmS > 20.f)
		{
			UE_LOG(LogFPSGame, Warning, TEXT("Cannon recoil checked by breeching ropes at %.0f cm"), MaxRecoilCm);
			RecoilVelocityCmS = 0.f;
		}
	}
	else if (RecoilOffsetCm < -0.5f && TimeSinceFire > 1.2f)
	{
		RecoilOffsetCm = FMath::Min(0.f, RecoilOffsetCm + 28.f * DeltaSeconds);
	}

	CarriageRoot->SetRelativeLocation(FVector(0.f, RecoilOffsetCm, 0.f));
}

void ACannonActor::BreakBrake()
{
	if (bBrakeFailed)
	{
		return;
	}
	bBrakeFailed = true;
	BrakeSlapTimer = 0.f;
	RecoilVelocityCmS = 0.f;
	UE_LOG(LogFPSGame, Warning, TEXT("Cannon stopper rope snapped: carriage loose, slamming into the bulkhead"));
}

FText ACannonActor::GetInteractionPrompt() const
{
	if (bBrakeFailed)
	{
		return FText::FromString(TEXT("Заклинить лафет клином и тросом"));
	}
	switch (LoadStage)
	{
	case 0: return FText::FromString(TEXT("Банник: очистить ствол"));
	case 1: return FText::FromString(TEXT("Зарядить пороховой картуз"));
	case 2: return FText::FromString(TEXT("Прибойник: дослать заряд"));
	case 3: return FText::FromString(TEXT("Зарядить ядро"));
	case 4: return FText::FromString(TEXT("Пыж: закрепить ядро"));
	case 5: return FText::FromString(TEXT("Протравник: затравка"));
	case 6: return FText::FromString(TEXT("Наводка клином"));
	default: return FText::FromString(TEXT("ВЫСТРЕЛ!"));
	}
}

float ACannonActor::GetInteractionDuration() const
{
	if (bBrakeFailed)
	{
		return 2.6f;
	}
	switch (LoadStage)
	{
	case 0: return 2.5f;
	case 1: return 2.f;
	case 2: return 2.5f;
	case 3: return 2.f;
	case 4: return 1.5f;
	case 5: return 1.5f;
	case 6: return 3.f;
	default: return 0.8f;
	}
}

void ACannonActor::OnInteractionCompleted(AActor* Interactor)
{
	if (bBrakeFailed)
	{
		bBrakeFailed = false;
		RecoilOffsetCm = 0.f;
		RecoilVelocityCmS = 0.f;
		CarriageRoot->SetRelativeLocation(FVector::ZeroVector);
		UE_LOG(LogFPSGame, Log, TEXT("Cannon carriage wedged and lashed: stopper restored"));
		return;
	}

	if (LoadStage >= 7)
	{
		Fire(Interactor);
		LoadStage = 0;
		return;
	}

	if (LoadStage == 6)
	{
		// Aiming wedge driven home: elevation rises a touch (prototype: fixed final elevation +2deg).
		AimElevationDeg = 5.f;
		BarrelPivot->SetRelativeRotation(FRotator(0.f, 0.f, AimElevationDeg));
		UE_LOG(LogFPSGame, Log, TEXT("Cannon aimed: elevation %.0f deg, ready to fire"), AimElevationDeg);
	}

	++LoadStage;
}

void ACannonActor::Fire(AActor* Interactor)
{
	const FTransform PivotXform = BarrelPivot->GetComponentTransform();
	const FVector MuzzleLoc = PivotXform.TransformPosition(FVector(0.f, 175.f, 0.f));
	const FVector Dir = PivotXform.TransformVector(FVector(0.f, 1.f, 0.f)).GetSafeNormal();
	const FVector End = MuzzleLoc + Dir * ShotRangeCm;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (Interactor)
	{
		Params.AddIgnoredActor(Interactor);
	}
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, MuzzleLoc, End, ECC_Visibility, Params);
	DrawDebugLine(GetWorld(), MuzzleLoc, bHit ? Hit.Location : End, FColor::Orange, false, 0.25f, 0, 2.f);
	AController* EventInstigator = nullptr;
	if (APawn* InstigatorPawn = Cast<APawn>(Interactor))
	{
		EventInstigator = InstigatorPawn->GetController();
	}
	if (bHit && Hit.GetActor())
	{
		FDamageEvent DamageEvent;
		Hit.GetActor()->TakeDamage(Damage, DamageEvent, EventInstigator, this);
		UE_LOG(LogFPSGame, Log, TEXT("Cannon hit %s for %.0f"), *Hit.GetActor()->GetName(), Damage);
	}
	else
	{
		UE_LOG(LogFPSGame, Log, TEXT("Cannon fired wide (no hit)"));
	}

	// Crush damage behind the recoiling carriage.
	const FVector RearPos = PivotXform.TransformPosition(FVector(0.f, -160.f, 0.f));
	TArray<AActor*> Pawns;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APawn::StaticClass(), Pawns);
	for (AActor* Actor : Pawns)
	{
		if (Actor && Actor != Interactor && FVector::Dist(Actor->GetActorLocation(), RearPos) < 150.f)
		{
			FDamageEvent DamageEvent;
			Actor->TakeDamage(35.f, DamageEvent, EventInstigator, this);
			UE_LOG(LogFPSGame, Warning, TEXT("Cannon recoil crushed %s behind the carriage"), *Actor->GetName());
		}
	}

	// Recoil impulse + flash + shooter kick.
	RecoilVelocityCmS = 320.f;
	TimeSinceFire = 0.f;
	MuzzleFlashLight->SetIntensity(10.f);
	GetWorldTimerManager().ClearTimer(MuzzleTimerHandle);
	GetWorldTimerManager().SetTimer(MuzzleTimerHandle, this, &ACannonActor::HideMuzzleFlash, 0.09f, false);
	if (APawn* Pawn = Cast<APawn>(Interactor))
	{
		Pawn->AddControllerPitchInput(1.2f);
	}
}

void ACannonActor::HideMuzzleFlash()
{
	MuzzleFlashLight->SetIntensity(0.f);
}
