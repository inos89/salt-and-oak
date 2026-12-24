#include "FPSCharacter.h"
#include "FPSGame.h"
#include "FPSWeapon.h"
#include "InteractionComponent.h"
#include "CharacterStateComponent.h"
#include "SwimZone.h"
#include "KitchenPrepComponent.h"
#include "ShipRoot.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AFPSCharacter::AFPSCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 85.f);

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	CameraComponent->SetupAttachment(GetCapsuleComponent());
	CameraComponent->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
	CameraComponent->bUsePawnControlRotation = true;

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));
	SurvivalState = CreateDefaultSubobject<UCharacterStateComponent>(TEXT("SurvivalState"));
	KitchenPrep = CreateDefaultSubobject<UKitchenPrepComponent>(TEXT("KitchenPrep"));

	// No third-person body mesh: this is a pure first-person pawn for now.
	GetMesh()->SetVisibility(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	// Native swimming mode (entered when the capsule is pointed at a water APhysicsVolume).
	// Engine buoyancy is left at 0: the float height is driven by our own spring in
	// UpdateWaterState, which follows the Water plugin's surface height (waves included).
	Move->MaxSwimSpeed = SwimSpeed;
	Move->Buoyancy = 0.f;
	Move->BrakingDecelerationSwimming = 260.f;

	// The ship is a moving, pitching and rolling base (UGalleonMotionComponent). Do not let a
	// jump inherit the deck's vertical heave or angular velocity - otherwise jumping on a
	// rolling deck at the bow or mast launches the player. X/Y linear impart stays on so a jump
	// still carries the player along with the ship's horizontal motion.
	Move->bImpartBaseVelocityZ = false;
	Move->bImpartBaseAngularVelocity = false;
}

void AFPSCharacter::BeginPlay()
{
	Super::BeginPlay();

	// ACharacter enables automatic physics-volume lookup on the capsule; with it on, every move
	// re-evaluates overlaps and drops our manually assigned water volume (the pawn falls out of
	// swimming). We drive the capsule's physics volume ourselves in UpdateWaterState.
	GetCapsuleComponent()->SetShouldUpdatePhysicsVolume(false);

	Health = MaxHealth;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetShowMouseCursor(false);
		if (DefaultMappingContext)
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	if (!WeaponClass)
	{
		WeaponClass = AFPSWeapon::StaticClass();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	if (UWorld* World = GetWorld())
	{
		Weapon = World->SpawnActor<AFPSWeapon>(WeaponClass, FTransform::Identity, SpawnParams);
		if (Weapon)
		{
			Weapon->AttachToComponent(CameraComponent, FAttachmentTransformRules::SnapToTargetIncludingScale);
			Weapon->SetActorRelativeLocation(FVector(28.f, 24.f, -22.f));
			Weapon->SetActorRelativeRotation(FRotator::ZeroRotator);
			Weapon->SetOwnerPawn(this, CameraComponent);
		}
	}

	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ASwimZone> It(World); It; ++It)
		{
			WaterZones.AddUnique(*It);
		}
		UE_LOG(LogFPSGame, Log, TEXT("Player water zones discovered: %d"), WaterZones.Num());
	}

	// Automated water regression test for headless "-game -SwimTest" runs.
	if (FParse::Param(FCommandLine::Get(), TEXT("SwimTest")))
	{
		bAutoSwimTest = true;
		AutoSwimTestTimer = 2.f;
		UE_LOG(LogFPSGame, Warning, TEXT("AUTOSWIMTEST: enabled by -SwimTest, dropping into open water in %.1f s"), AutoSwimTestTimer);
	}
}

void AFPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateWaterState(DeltaSeconds);

	// Galley prep: feed the real ship tilt while the mini-game is active.
	if (KitchenPrep && KitchenPrep->GetState() != EPrepItemState::Idle)
	{
		ShipSearchCooldown -= DeltaSeconds;
		if (!CachedShipRoot && ShipSearchCooldown <= 0.f && GetWorld())
		{
			ShipSearchCooldown = 1.f;
			for (TActorIterator<AShipRoot> It(GetWorld()); It; ++It)
			{
				CachedShipRoot = *It;
				break;
			}
		}

		if (CachedShipRoot)
		{
			// AShipRoot: rotator Pitch = heel (side-to-side), rotator Roll = longitudinal (bow up/down).
			const FRotator ShipRot = CachedShipRoot->GetActorRotation();
			KitchenPrep->SetShipTiltDeg(ShipRot.Pitch, ShipRot.Roll);
		}
	}

	if (bAutoSwimTest)
	{
		UpdateAutoSwimTest(DeltaSeconds);
	}

	const bool bPrepCutting = KitchenPrep && (KitchenPrep->GetState() == EPrepItemState::Cutting || KitchenPrep->GetState() == EPrepItemState::Slipping);
	if (Weapon && bWantsToFire && !Weapon->IsReloading() && !bPrepCutting)
	{
		Weapon->Fire();
	}
}

bool AFPSCharacter::IsSwimmingNow() const
{
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	return Move && Move->IsSwimming();
}

ASwimZone* AFPSCharacter::FindWaterZoneAt(const FVector& Location) const
{
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	// Hysteresis: once in water, require 45 cm of clearance past the surface/bottom before
	// leaving, so Gerstner wave crests and troughs do not flip the swimming state every frame.
	const float Margin = bInWater ? 45.f : 0.f;
	const float FeetZ = Location.Z - HalfHeight;
	const float HeadZ = Location.Z + HalfHeight;
	ASwimZone* Best = nullptr;
	float BestSurfaceZ = -FLT_MAX;
	for (ASwimZone* Zone : WaterZones)
	{
		if (!Zone || !Zone->IsInsideXY(Location))
		{
			continue;
		}
		const float SurfaceZ = Zone->GetSurfaceZAt(Location);
		// Feet inside the water column (below surface, above the bottom) -> swimmer.
		if (FeetZ <= SurfaceZ + Margin && HeadZ >= (SurfaceZ - Zone->Depth) - Margin && SurfaceZ > BestSurfaceZ)
		{
			Best = Zone;
			BestSurfaceZ = SurfaceZ;
		}
	}
	return Best;
}

void AFPSCharacter::UpdateWaterState(float DeltaSeconds)
{
	if (WaterZones.Num() == 0 && GetWorld())
	{
		for (TActorIterator<ASwimZone> It(GetWorld()); It; ++It)
		{
			WaterZones.AddUnique(*It);
		}
	}

	UCharacterMovementComponent* Move = GetCharacterMovement();
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const FVector Loc = GetActorLocation();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	// Clamp the simulation step so a frame hitch never blows up the buoyancy spring.
	const float SimDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.05f);

	ASwimZone* Zone = FindWaterZoneAt(Loc);
	// Safety net: once swimming inside a zone's footprint, never lose the water because the
	// capsule slipped below the nominal bottom - lift it back into the column instead of
	// dropping it into the void (the old "falling forever" bug).
	if (!Zone && bInWater && ActiveWaterZone && ActiveWaterZone->IsInsideXY(Loc))
	{
		const float ActiveSurfaceZ = ActiveWaterZone->GetSurfaceZAt(Loc);
		// Nominal zone bottom, raised to the real seabed if the water query reports shallower water.
		float FloorZ = ActiveSurfaceZ - ActiveWaterZone->Depth + HalfHeight + 40.f;
		if (WaterDepthAtPawn > 0.f)
		{
			FloorZ = FMath::Max(FloorZ, ActiveSurfaceZ - WaterDepthAtPawn + HalfHeight + 20.f);
		}
		if (Loc.Z < FloorZ)
		{
			FVector Lifted = Loc;
			Lifted.Z = FloorZ;
			SetActorLocation(Lifted, false, nullptr, ETeleportType::TeleportPhysics);
			if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
			{
				MoveComp->Velocity.Z = FMath::Max(0.f, MoveComp->Velocity.Z);
			}
			UE_LOG(LogFPSGame, Warning, TEXT("Water safety net: lifted swimmer off the sea floor (%.0f -> %.0f)"), Loc.Z, FloorZ);
		}
		Zone = ActiveWaterZone;
	}
	const bool bNowInWater = Zone != nullptr;
	float SurfaceZ = 0.f;
	FVector SurfaceNormal = FVector::UpVector;
	FVector SurfaceVelocity = FVector::ZeroVector;
	float WaterDepth = 0.f;
	if (Zone)
	{
		Zone->GetWaterSampleAt(Loc, SurfaceZ, SurfaceNormal, SurfaceVelocity, WaterDepth);
	}
	WaterSurfaceNormal = SurfaceNormal;
	WaterSurfaceVelocity = SurfaceVelocity;
	WaterDepthAtPawn = WaterDepth;
	bWaterSampleValid = Zone != nullptr;

	if (bNowInWater)
	{
		WaterImmersion = FMath::Clamp((SurfaceZ - (Loc.Z - HalfHeight)) / FMath::Max(1.f, 2.f * HalfHeight), 0.f, 1.f);
		// Head = first-person camera: the view goes underwater as soon as the eye drops below the
		// surface. Fall back to an eye estimate (20 cm below the capsule top) without a camera.
		const float EyeZ = CameraComponent ? CameraComponent->GetComponentLocation().Z : (Loc.Z + HalfHeight - 20.f);
		bHeadUnderwater = EyeZ <= SurfaceZ;
	}
	else
	{
		WaterImmersion = 0.f;
		bHeadUnderwater = false;
	}

	if (bNowInWater)
	{
		// Keep the capsule on this zone's water physics volume. CharacterMovementComponent does not
		// own that pointer itself (it only reacts to changes), so re-assert it whenever it was lost.
		if (APhysicsVolume* WaterVolume = Zone->GetWaterPhysicsVolume())
		{
			if (Capsule->GetPhysicsVolume() != WaterVolume)
			{
				Capsule->SetPhysicsVolume(WaterVolume, true);
				if (Move && !Move->IsSwimming())
				{
					Move->SetMovementMode(MOVE_Swimming);
				}
				if (bInWater)
				{
					++WaterVolumeRestores;
					if (WaterVolumeRestores <= 3 || WaterVolumeRestores % 60 == 0)
					{
						UE_LOG(LogFPSGame, Warning, TEXT("Water volume was lost while swimming (restore #%d, mode=%d)"), WaterVolumeRestores, Move ? Move->MovementMode.GetValue() : -1);
					}
				}
			}
		}
	}

	if (bNowInWater && !bInWater)
	{
		bInWater = true;
		ActiveWaterZone = Zone;
		DrownTick = 0.f;
		UE_LOG(LogFPSGame, Log, TEXT("Player entered water zone %s (surface Z=%.0f, air %.0f)"), *Zone->GetName(), SurfaceZ, Air);
	}
	else if (!bNowInWater && bInWater)
	{
		bInWater = false;
		bHeadUnderwater = false;
		bSwimUpHeld = false;
		ActiveWaterZone = nullptr;
		Capsule->SetPhysicsVolume(nullptr, true);
		// Leaving the water while still in MOVE_Swimming would keep swim physics running with a
		// non-water volume: hand control back to falling so walking/landing resolves normally.
		if (Move && Move->IsSwimming())
		{
			Move->SetMovementMode(MOVE_Falling);
		}
		UE_LOG(LogFPSGame, Log, TEXT("Player left water (air %.0f, mode=%d)"), Air, Move ? Move->MovementMode.GetValue() : -1);
	}

	if (!bInWater)
	{
		Air = FMath::Min(MaxAir, Air + AirRefillRate * SimDt);
		return;
	}

	WaterDebugTimer -= DeltaSeconds;
	if (WaterDebugTimer <= 0.f && Move)
	{
		WaterDebugTimer = 0.5f;
		UE_LOG(LogFPSGame, Verbose, TEXT("Swim state: mode=%d swimming=%d z=%.0f surface=%.0f rel=%.0f vz=%.0f immersion=%.2f air=%.0f headUnder=%d slope=(%.2f,%.2f) flow=(%.0f,%.0f) depth=%.0f"), 
			Move->MovementMode.GetValue(), Move->IsSwimming() ? 1 : 0, Loc.Z, SurfaceZ, Loc.Z - SurfaceZ, Move->Velocity.Z, WaterImmersion, Air, bHeadUnderwater ? 1 : 0,
			SurfaceNormal.X, SurfaceNormal.Y, SurfaceVelocity.X, SurfaceVelocity.Y, WaterDepth);
	}

	if (Move && Move->IsSwimming())
	{
		// Buoyancy: a damped spring pulls the capsule to its float height (~55% submerged, eyes
		// just over the water) following the Water plugin surface (Gerstner swell included), so
		// the swimmer bobs on the waves with a little lag instead of being glued to them.
		// Swim input pointing down (forward + looking down) hands Z over to the native swimmer so
		// the player can dive; Space always lifts.
		const float TargetZ = SurfaceZ - HalfHeight * FloatHeightFactor;
		const float Err = TargetZ - Loc.Z;
		// PhysSwimming added gravity to Velocity.Z this frame; strip it so the spring replaces
		// gravity instead of fighting it, then re-apply the frame's gravity offset below so the
		// next frame's PhysSwimming gravity step lands on TargetVZ.
		//
		// Manual check against UE 5.9 CharacterMovementComponent.cpp::PhysSwimming:
		//   Velocity += (GetGravityZ() * deltaTime * (1.f - NetBuoyancy)) * -GetGravityDirection();
		// With Buoyancy == 0 and normal gravity (direction -Z, GetGravityZ() == -980), this adds
		// GravityStep = GetGravityZ() * dt (negative) to Velocity.Z. Subtracting it recovers the
		// pre-gravity speed, and subtracting it again when writing Velocity.Z cancels next frame's
		// gravity addition. The sign handling in the spring is therefore correct.
		const float GravityStep = Move->GetGravityZ() * SimDt;
		const float TrueVz = Move->Velocity.Z - GravityStep;
		float Accel = Err * BuoyancyStiffness - TrueVz * BuoyancyDamping;
		Accel = FMath::Clamp(Accel, -MaxBuoyancyAccel, MaxBuoyancyAccel);
		float TargetVZ = FMath::Clamp(TrueVz + Accel * SimDt, -MaxFloatVerticalSpeed, MaxFloatVerticalSpeed);
		const bool bDiveInput = Move->GetCurrentAcceleration().Z < -120.f && !bSwimUpHeld;
		if (bSwimUpHeld)
		{
			TargetVZ = FMath::Max(TargetVZ, 0.55f * Move->MaxSwimSpeed);
			AddMovementInput(FVector::UpVector, 1.f);
		}
		if (bDiveInput)
		{
			// Let CharacterMovement's PhysSwimming accelerate along the look direction.
			bDivingNow = true;
		}
		else
		{
			bDivingNow = false;
			Move->Velocity.Z = TargetVZ - GravityStep;

			// Swell physics while afloat: the tilted surface (wave face) slides the swimmer
			// downhill, and the water velocity (wave orbital motion / current) carries him along.
			// BrakingDecelerationSwimming damps the drift to a gentle equilibrium speed.
			const FVector2D Slope(SurfaceNormal.X, SurfaceNormal.Y);
			if (!Slope.IsNearlyZero(1e-4f))
			{
				const float SlopeSize = FMath::Min(1.f, static_cast<float>(Slope.Size()));
				const FVector2D Push = -Slope.GetSafeNormal() * SlopeSize * WaveDriftAccel;
				Move->Velocity.X += Push.X * SimDt;
				Move->Velocity.Y += Push.Y * SimDt;
			}
			const float Coupling = FMath::Clamp(CurrentCoupling * SimDt, 0.f, 1.f);
			Move->Velocity.X += (SurfaceVelocity.X - Move->Velocity.X) * Coupling;
			Move->Velocity.Y += (SurfaceVelocity.Y - Move->Velocity.Y) * Coupling;
		}

		if (bHeadUnderwater)
		{
			// Breath drains under the surface; once empty the lungs burn and health drops.
			Air = FMath::Max(0.f, Air - AirDrainRate * SimDt);
			if (Air <= 0.f)
			{
				DrownTick += SimDt;
				if (DrownTick >= 0.75f)
				{
					DrownTick = 0.f;
					FDamageEvent DamageEvent;
					TakeDamage(DrownDamage, DamageEvent, nullptr, nullptr);
					UE_LOG(LogFPSGame, Warning, TEXT("Player is drowning: breath gone, health %.0f"), Health);
				}
			}
		}
		else
		{
			Air = FMath::Min(MaxAir, Air + AirRefillRate * SimDt);
			DrownTick = 0.f;
		}
	}
}

void AFPSCharacter::UpdateAutoSwimTest(float DeltaSeconds)
{
	const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.1f);
	if (!bAutoSwimTestDropped)
	{
		AutoSwimTestTimer -= Dt;
		if (AutoSwimTestTimer <= 0.f)
		{
			bAutoSwimTestDropped = true;
			AutoSwimTestElapsed = 0.f;
			AutoSwimTestSummaryTimer = 0.f;
			SwimTest();
		}
		return;
	}

	if (bAutoSwimTestSummaryLogged)
	{
		return;
	}

	AutoSwimTestElapsed += Dt;
	const FVector Loc = GetActorLocation();
	const float SurfaceZ = (bInWater && ActiveWaterZone) ? ActiveWaterZone->GetSurfaceZAt(Loc) : Loc.Z;
	const float Rel = Loc.Z - SurfaceZ;

	if (bInWater)
	{
		++AutoSwimTestWaterFrames;
		if (IsSwimmingNow())
		{
			++AutoSwimTestSwimmingFrames;
		}
		AutoSwimTestMinRelZ = FMath::Min(AutoSwimTestMinRelZ, Rel);
		AutoSwimTestMaxRelZ = FMath::Max(AutoSwimTestMaxRelZ, Rel);
		AutoSwimTestMinImmersion = FMath::Min(AutoSwimTestMinImmersion, WaterImmersion);
		AutoSwimTestMaxImmersion = FMath::Max(AutoSwimTestMaxImmersion, WaterImmersion);
	}

	const UCharacterMovementComponent* Move = GetCharacterMovement();
	AutoSwimTestSummaryTimer -= Dt;
	if (AutoSwimTestSummaryTimer <= 0.f)
	{
		AutoSwimTestSummaryTimer = 1.f;
		UE_LOG(LogFPSGame, Warning, TEXT("AUTOSWIMTEST t=%.1f inWater=%d mode=%d swimming=%d z=%.0f surface=%.0f rel=%.0f immersion=%.2f air=%.0f headUnder=%d"),
			AutoSwimTestElapsed, bInWater ? 1 : 0, Move ? Move->MovementMode.GetValue() : -1, IsSwimmingNow() ? 1 : 0,
			Loc.Z, SurfaceZ, Rel, WaterImmersion, Air, bHeadUnderwater ? 1 : 0);
	}

	if (AutoSwimTestElapsed >= 15.f)
	{
		bAutoSwimTestSummaryLogged = true;
		const bool bHasWater = AutoSwimTestWaterFrames > 0;
		const float MinRel = bHasWater ? AutoSwimTestMinRelZ : 0.f;
		const float MaxRel = bHasWater ? AutoSwimTestMaxRelZ : 0.f;
		const float MinImm = bHasWater ? AutoSwimTestMinImmersion : 0.f;
		const float MaxImm = bHasWater ? AutoSwimTestMaxImmersion : 0.f;
		UE_LOG(LogFPSGame, Warning, TEXT("AUTOSWIMTEST SUMMARY t=%.1f inWater=%d mode=%d swimming=%d waterFrames=%d swimFrames=%d rel=[%.0f..%.0f] avgRel=%.0f immersion=[%.2f..%.2f] air=%.0f"),
			AutoSwimTestElapsed, bInWater ? 1 : 0, Move ? Move->MovementMode.GetValue() : -1, IsSwimmingNow() ? 1 : 0,
			AutoSwimTestWaterFrames, AutoSwimTestSwimmingFrames, MinRel, MaxRel, 0.5f * (MinRel + MaxRel), MinImm, MaxImm, Air);
	}
}

void AFPSCharacter::Jump()
{
	if (bInWater)
	{
		// Space while swimming: rise (held) with a small initial kick.
		bSwimUpHeld = true;
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			if (Move->IsSwimming())
			{
				Move->Velocity.Z = FMath::Max(Move->Velocity.Z, 110.f);
			}
		}
		return;
	}
	Super::Jump();
}

void AFPSCharacter::StopJumping()
{
	bSwimUpHeld = false;
	Super::StopJumping();
}

void AFPSCharacter::SwimTest()
{
	if (WaterZones.Num() == 0 && GetWorld())
	{
		for (TActorIterator<ASwimZone> It(GetWorld()); It; ++It)
		{
			WaterZones.AddUnique(*It);
		}
	}
	ASwimZone* Zone = nullptr;
	for (ASwimZone* Candidate : WaterZones)
	{
		if (Candidate)
		{
			// Prefer the widest zone (the sea) when several exist.
			if (!Zone || Candidate->HalfExtent.X > Zone->HalfExtent.X)
			{
				Zone = Candidate;
			}
		}
	}
	if (!Zone)
	{
		UE_LOG(LogFPSGame, Warning, TEXT("SwimTest: no water zone in the level"));
		return;
	}
	// Drop into open water clear of the hull: off the starboard side, middling along the ship.
	const FVector Origin = Zone->GetActorLocation();
	const FVector DropXY(Origin.X, Origin.Y + FMath::Min(1500.f, Zone->HalfExtent.Y * 0.5f), 0.f);
	const float SurfaceZ = Zone->GetSurfaceZAt(DropXY);
	const FVector Target(DropXY.X, DropXY.Y, SurfaceZ + 260.f);
	SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->Velocity = FVector::ZeroVector;
	}
	UE_LOG(LogFPSGame, Warning, TEXT("SwimTest: dropped above open water %s at (%.0f, %.0f), surface Z=%.0f"), *Zone->GetName(), DropXY.X, DropXY.Y, SurfaceZ);
}

void AFPSCharacter::TestKitchenPrep()
{
	struct FKitchenScenarioResult
	{
		float MaxOffsetCm = 0.f;
		float PeakProgress = 0.f;
		float FinalProgress = 0.f;
		bool bSlipPenalty = false;
		EPrepItemState State = EPrepItemState::Idle;
	};

	// Drive a transient component through the real TickComponent/ApplyCutStroke code at 120 Hz.
	auto RunScenario = [this](float TiltDeg, bool bBrace, float Seconds, float CutSeconds)
	{
		FKitchenScenarioResult Res;
		UKitchenPrepComponent* Prep = NewObject<UKitchenPrepComponent>(this);
		Prep->StartPrep(10.f);
		Prep->SetBracing(bBrace);
		Prep->SetShipTiltDeg(TiltDeg, 0.f);

		const float Dt = 1.f / 120.f;
		const int32 Steps = FMath::CeilToInt(Seconds / Dt);
		float PrevProgress = Prep->GetProgressNormalized();
		for (int32 i = 0; i < Steps; ++i)
		{
			Prep->TickComponent(Dt, LEVELTICK_All, nullptr);
			const float AfterTick = Prep->GetProgressNormalized();
			if (AfterTick < PrevProgress - KINDA_SMALL_NUMBER)
			{
				Res.bSlipPenalty = true;
			}
			if (CutSeconds > 0.f && (i * Dt) < CutSeconds && (i % 30) == 0)
			{
				Prep->ApplyCutStroke(0.5f);
			}
			const float Now = Prep->GetProgressNormalized();
			Res.PeakProgress = FMath::Max(Res.PeakProgress, Now);
			Res.MaxOffsetCm = FMath::Max(Res.MaxOffsetCm, Prep->GetItemOffsetOnBoard().Size());
			PrevProgress = Now;
		}
		Res.FinalProgress = Prep->GetProgressNormalized();
		Res.State = Prep->GetState();
		return Res;
	};

	// Scenario 1: calm sea, no bracing - ingredient stays on the board and the cut completes.
	const FKitchenScenarioResult S1 = RunScenario(0.f, false, 6.f, 6.f);
	const bool bPass1 = S1.State == EPrepItemState::Done && S1.MaxOffsetCm < 0.5f && !S1.bSlipPenalty;
	UE_LOG(LogFPSGame, Warning, TEXT("KITCHEN_TEST_SCENARIO_1 (calm): %s state=%d progress=%.2f maxOffset=%.2fcm penalty=%d"),
		bPass1 ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(S1.State), S1.FinalProgress, S1.MaxOffsetCm, S1.bSlipPenalty ? 1 : 0);

	// Scenario 2: storm heel (4 deg), no brace - cut for 1 s, then the ingredient slides off and progress drops.
	const FKitchenScenarioResult S2 = RunScenario(4.f, false, 9.f, 1.f);
	const bool bPass2 = S2.bSlipPenalty && S2.MaxOffsetCm >= 23.f && S2.FinalProgress < S2.PeakProgress && S2.State != EPrepItemState::Done;
	UE_LOG(LogFPSGame, Warning, TEXT("KITCHEN_TEST_SCENARIO_2 (storm, no brace): %s state=%d peak=%.2f final=%.2f maxOffset=%.1fcm penalty=%d"),
		bPass2 ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(S2.State), S2.PeakProgress, S2.FinalProgress, S2.MaxOffsetCm, S2.bSlipPenalty ? 1 : 0);

	// Scenario 3: storm heel (4 deg), braced (RMB held) - drift is damped and the cut completes.
	const FKitchenScenarioResult S3 = RunScenario(4.f, true, 6.f, 6.f);
	const bool bPass3 = S3.State == EPrepItemState::Done && S3.MaxOffsetCm < 12.f && !S3.bSlipPenalty;
	UE_LOG(LogFPSGame, Warning, TEXT("KITCHEN_TEST_SCENARIO_3 (storm, braced): %s state=%d progress=%.2f maxOffset=%.2fcm penalty=%d"),
		bPass3 ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(S3.State), S3.FinalProgress, S3.MaxOffsetCm, S3.bSlipPenalty ? 1 : 0);
}

float AFPSCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - Actual);
	OnHealthChanged.Broadcast(Health);

	if (Health <= 0.f && GetWorld())
	{
		// MVP death: restart from the PlayerStart instead of a GameOver screen.
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->RestartLevel();
		}
	}
	return Actual;
}

void AFPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Enhanced Input path (used when IA_/IMC_ assets are created and assigned in a Blueprint subclass).
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Move);
		}
		if (LookAction)
		{
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Look);
		}
		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AFPSCharacter::Jump);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFPSCharacter::StopJumping);
		}
		if (FireAction)
		{
			EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &AFPSCharacter::OnFireStarted);
			EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &AFPSCharacter::OnFireCompleted);
		}
		if (SprintAction)
		{
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AFPSCharacter::OnSprintStarted);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFPSCharacter::OnSprintCompleted);
		}
		if (ReloadAction)
		{
			EnhancedInput->BindAction(ReloadAction, ETriggerEvent::Started, this, &AFPSCharacter::TryReload);
		}
		if (InteractAction)
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AFPSCharacter::OnInteractStarted);
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Completed, this, &AFPSCharacter::OnInteractCompleted);
		}
		if (BraceAction)
		{
			EnhancedInput->BindAction(BraceAction, ETriggerEvent::Started, this, &AFPSCharacter::OnBraceStarted);
			EnhancedInput->BindAction(BraceAction, ETriggerEvent::Completed, this, &AFPSCharacter::OnBraceCompleted);
		}
	}

	// Legacy fallback (DefaultInput.ini) so the project is playable before IA assets exist.
	// BindAxis/BindAction on the same component are the classic InputComponent API and coexist with the above.
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AFPSCharacter::MoveLegacyForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AFPSCharacter::MoveLegacyRight);
	PlayerInputComponent->BindAxis(TEXT("LookYaw"), this, &AFPSCharacter::LookLegacyYaw);
	PlayerInputComponent->BindAxis(TEXT("LookPitch"), this, &AFPSCharacter::LookLegacyPitch);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AFPSCharacter::Jump);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &AFPSCharacter::StopJumping);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AFPSCharacter::StartFireLegacy);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &AFPSCharacter::StopFireLegacy);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AFPSCharacter::OnSprintPressedLegacy);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AFPSCharacter::OnSprintReleasedLegacy);
	PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AFPSCharacter::TryReload);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AFPSCharacter::OnInteractPressedLegacy);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Released, this, &AFPSCharacter::OnInteractReleasedLegacy);
	PlayerInputComponent->BindAction(TEXT("Brace"), IE_Pressed, this, &AFPSCharacter::OnBracePressedLegacy);
	PlayerInputComponent->BindAction(TEXT("Brace"), IE_Released, this, &AFPSCharacter::OnBraceReleasedLegacy);
}

void AFPSCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	MoveLegacyForward(Axis.Y);
	MoveLegacyRight(Axis.X);
}

void AFPSCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	LookLegacyYaw(Axis.X);
	LookLegacyPitch(Axis.Y);
}

void AFPSCharacter::MoveLegacyForward(float Value)
{
	if (Value == 0.f || !Controller)
	{
		return;
	}
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move && Move->IsSwimming())
	{
		// Swim along the look direction: look down + forward dives, look up + forward surfaces.
		AddMovementInput(GetControlRotation().Vector(), Value);
		return;
	}
	AddMovementInput(GetActorForwardVector(), Value);
}

void AFPSCharacter::MoveLegacyRight(float Value)
{
	if (Value == 0.f || !Controller)
	{
		return;
	}
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move && Move->IsSwimming())
	{
		const FRotator YawOnly(0.f, GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y), Value);
		return;
	}
	AddMovementInput(GetActorRightVector(), Value);
}

void AFPSCharacter::LookLegacyYaw(float Value)
{
	AddControllerYawInput(Value);
}

void AFPSCharacter::LookLegacyPitch(float Value)
{
	AddControllerPitchInput(Value);
}

void AFPSCharacter::StartFireLegacy()
{
	if (KitchenPrep && KitchenPrep->GetState() != EPrepItemState::Idle)
	{
		TriggerCutStroke();
		return;
	}
	bWantsToFire = true;
}

void AFPSCharacter::StopFireLegacy()
{
	bWantsToFire = false;
}

void AFPSCharacter::SetSprinting(bool bEnabled)
{
	bIsSprinting = bEnabled;
	GetCharacterMovement()->MaxWalkSpeed = bEnabled ? SprintSpeed : WalkSpeed;
}

void AFPSCharacter::OnFireStarted(const FInputActionValue& Value)
{
	if (KitchenPrep && KitchenPrep->GetState() != EPrepItemState::Idle)
	{
		TriggerCutStroke();
		return;
	}
	bWantsToFire = true;
}

void AFPSCharacter::OnFireCompleted(const FInputActionValue& Value)
{
	bWantsToFire = false;
}

void AFPSCharacter::OnSprintStarted(const FInputActionValue& Value)
{
	SetSprinting(true);
}

void AFPSCharacter::OnSprintCompleted(const FInputActionValue& Value)
{
	SetSprinting(false);
}

void AFPSCharacter::OnSprintPressedLegacy()
{
	SetSprinting(true);
}

void AFPSCharacter::OnSprintReleasedLegacy()
{
	SetSprinting(false);
}

void AFPSCharacter::OnInteractStarted(const FInputActionValue& Value)
{
	if (InteractionComponent)
	{
		InteractionComponent->StartHold();
	}
}

void AFPSCharacter::OnInteractCompleted(const FInputActionValue& Value)
{
	if (InteractionComponent)
	{
		InteractionComponent->StopHold();
	}
}

void AFPSCharacter::OnInteractPressedLegacy()
{
	OnInteractStarted(FInputActionValue());
}

void AFPSCharacter::OnInteractReleasedLegacy()
{
	OnInteractCompleted(FInputActionValue());
}

void AFPSCharacter::StartBracePrep()
{
	if (KitchenPrep && KitchenPrep->GetState() != EPrepItemState::Idle)
	{
		KitchenPrep->SetBracing(true);
	}
}

void AFPSCharacter::StopBracePrep()
{
	if (KitchenPrep)
	{
		KitchenPrep->SetBracing(false);
	}
}

void AFPSCharacter::TriggerCutStroke()
{
	if (KitchenPrep && KitchenPrep->GetState() != EPrepItemState::Idle)
	{
		KitchenPrep->ApplyCutStroke(CutStrokeImpulse);
	}
}

void AFPSCharacter::OnBraceStarted(const FInputActionValue& Value)
{
	StartBracePrep();
}

void AFPSCharacter::OnBraceCompleted(const FInputActionValue& Value)
{
	StopBracePrep();
}

void AFPSCharacter::OnBracePressedLegacy()
{
	OnBraceStarted(FInputActionValue());
}

void AFPSCharacter::OnBraceReleasedLegacy()
{
	OnBraceCompleted(FInputActionValue());
}

void AFPSCharacter::TryReload()
{
	if (Weapon)
	{
		Weapon->Reload();
	}
}
