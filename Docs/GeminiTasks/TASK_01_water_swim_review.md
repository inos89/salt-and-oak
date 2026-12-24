# TASK 01 — ревью подсистемы воды/плавания (UE 5.9 C++ Water plugin)

Ты — эксперт по Unreal Engine 5 C++ (UE 5.9), плагину Water и CharacterMovementComponent.
Ниже — самодостаточный бриф. Диска у тебя нет, весь нужный код вставлен.

## Проект
- Игра: «Соль и Дуб» (Salt & Oak), first-person survival, C++ модуль `FPSGame`, UE 5.9.
- Уровень `/Game/Maps/DeckTestLevel`, режим `-game` (не PIE).
- Море: встроенный плагин Water — в уровне стоят `AWaterZone` + `AWaterBodyOcean` (поверхность Z = -570 см, океан 4000×4000 м).
- Актор `ASwimZone` (`SwimZone.h/.cpp`) стоит в центре уровня: `HalfExtent = (8000, 8000)`, `Depth = 4000`, `WaterBodyActor` в BeginPlay берётся первый `AWaterBody` в мире.
- Персонаж `AFPSCharacter`: стандартный `ACharacter`, капсула r=35, half-height=85, `CharacterMovement.MaxWalkSpeed` и т.п.
- Код воды в `SwimZone.cpp` и `FPSCharacter.cpp` только что переписан, **ещё не компилировался**.
- Целевое поведение: игрок падает в океан, переходит в нативный `MOVE_Swimming`, держится на плаву ~55% капсулы под водой, покачивается на волнах Gerstner (высота, наклон, орбитальная скорость), может нырять (вперёд+взгляд вниз) и всплывать (Space), под водой тратится воздух, при 0 — урон утоплением. Под водой должен включаться подводный пост-процесс.

## Вопросы (ответь по пунктам)
1. **API UE 5.9 Water plugin**: проверь по памяти/докам имена и сигнатуры всего, что вызывается в `SwimZone.cpp` и `FPSCharacter.cpp`: `AWaterBody::GetWaterWaves/SetWaterWaves`, `UWaterWavesAssetReference::SetWaterWavesAsset/GetMaxWaveHeight`, `UWaterWavesAsset`, `UWaterBodyComponent::GetUnderwaterPostProcessMaterialInstance/SetUnderwaterPostProcessMaterial/GetWaterBodyComponent/TryQueryWaterInfoClosestToWorldLocation(loc, flags)`, `EWaterBodyQueryFlags::{ComputeLocation, ComputeNormal, ComputeVelocity, ComputeDepth, IncludeWaves}`, `FWaterBodyQueryResult::{GetWaterSurfaceLocation, GetWaterSurfaceNormal, GetVelocity, GetWaterSurfaceDepth}`, `TValueOrError<FWaterBodyQueryResult, EWaterBodyQueryError>`. Для каждого — корректно ли имя, правильные ли типы/константность/`const`-методы, нужны ли `#include`/модули в `Build.cs`, есть ли подводные камни (например, `TryQueryWaterInfoClosestToWorldLocation` возвращает ошибку вне WaterZone, `IncludeWaves` требует CPU-волн, `GetVelocity` в cm/s и т.д.). Если что-то не так — дай точную замену.
2. **Логика плавания в `FPSCharacter.cpp`**: разбери `UpdateWaterState`, `FindWaterZoneAt`, `Jump/StopJumping`, `SwimTest` на баги и физ-артефакты:
   - ручное назначение `Capsule->SetPhysicsVolume(WaterVolume, true)` + `SetShouldUpdatePhysicsVolume(false)` + `Move->SetMovementMode(MOVE_Swimming)` — не сломается ли это в UE 5.9 (CharacterMovement сам меняет режим при входе в water volume; `OnCharacterMovementUpdated`; `bWaterVolume`; `FluidFriction`; `bIgnoreBaseRotation` и т.п.);
   - пружина плавучести: вычитание `GravityStep = Move->GetGravityZ() * DeltaSeconds` из `Velocity.Z` и повторное вычитание при записи — верен ли знак и не борется ли это с `PhysSwimming`/`CharacterMovement` (в `PhysSwimming` гравитация уже применяется?);
   - дрейф по уклону и снос течением (`WaveDriftAccel=16000`, `CurrentCoupling=1.2`, `BrakingDecelerationSwimming=260`) — не будет ли разгона/дрожания, правильно ли ограничивать;
   - `bHeadUnderwater = (Loc.Z + HalfHeight) <= SurfaceZ` — глаза в первой перспективе ниже верха капсулы; не спорно ли это для подводного пост-процесса/воздуха;
   - выход из воды (`Capsule->SetPhysicsVolume(nullptr, true)`) — не «застрянет» ли персонаж в `MOVE_Swimming` вне воды; как корректно вернуть `MOVE_Falling/Walking`;
   - `FindWaterZoneAt` использует `FeetZ <= SurfaceZ && HeadZ >= SurfaceZ - Depth` — краевые случаи на волнах (Gerstner-волна может быть на ±100–200 см выше/ниже базовой Z), ложные входы/выходы из воды на гребне;
   - «страховочная сетка» (`FloorZ = ActiveSurfaceZ - Depth + HalfHeight + 40`) и телепорт — ок?
3. **Взаимодействие с уровнем**: океан стоит на Z=-570, дно (Landscape seabed) на Z≈-3374..+706; `Depth=4000`. Что произойдёт при падении с палубы (Z≈-570+…): вход в воду, погружение, возврат на поверхность — где потенциальные залипания (например, `FloorZ` ниже дна/сквозь Landscape, коллизия капсулы с Landscape)? Нужно ли ограничивать `Depth` реальной глубиной из `GetWaterSurfaceDepth()`?
4. **Проверка через `-game`**: предложи конкретный план (какие лог-строки/маркеры ждать, какие значения считать нормой): `SWIMZONE: ...`, `Swim state: ...` каждые 0.5 с, `Player entered water zone`, `Water safety net`, `Water volume was lost`. Какие пороги `mode=`, `swimming=`, `rel=`, `vz=`, `immersion=`, `depth=`, `slope=`, `flow=` докажут, что волны реально работают и персонаж не тонет/не висит в воздухе.
5. **Юнит-тесты/автотесты**: можно ли это проверить без PIE (например, `-game` + автоматический `SwimTest` через консоль/таймер, логирование в `Tick`)? Предложи минимальные правки (например, `SwimTest` через 2 с после старта в `-game`, ожидание 15 с, вывод итогового отчёта в лог).

## Требуемый формат ответа
- Сначала — список найденных проблем по приоритету (Critical / Major / Minor), каждая: файл, строки, суть, почему это баг в UE 5.9.
- Затем — **готовые правки**: для каждого изменённого файла — полный код только изменённых функций (или unified diff), который можно вставить как есть. Без пересказа неизменённого кода.
- В конце — чек-лист проверки в `-game` (что искать в `Saved/Logs/FPSGame.log`).
- Если в чём-то не уверен (например, точный API 5.9) — прямо пометь `[НЕ УВЕРЕН]` и дай безопасный вариант с проверкой или альтернативой.

## Код (как есть, до компиляции)

### `Source/FPSGame/SwimZone.h`
```cpp

### `Source/FPSGame/SwimZone.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SwimZone.generated.h"

class APhysicsVolume;
class USceneComponent;

/**
 * Swimming gameplay volume for the built-in Water plugin (Salt & Oak).
 *
 * The sea itself is rendered and simulated by the engine's Water plugin actors placed in the level:
 *   - AWaterZone (plugin)  - bounds of the water mesh / water info
 *   - AWaterBodyOcean      - the ocean surface (waves, material, underwater post process)
 * This actor only provides the gameplay water column for the player pawn:
 *   - surface height is queried from the linked water body (UWaterBodyComponent::GetWaterSurfaceInfoAtLocation),
 *   - inside HalfExtent (XY) and below the surface the pawn's capsule is pointed at this zone's
 *     water APhysicsVolume, so CharacterMovementComponent enters its native MOVE_Swimming mode.
 */
UCLASS()
class FPSGAME_API ASwimZone : public AActor
{
	GENERATED_BODY()

public:
	ASwimZone();

	/** Half size of the gameplay water area in cm (X/Y around the actor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	FVector2D HalfExtent = FVector2D(8000.f, 8000.f);

	/** Water column depth below the surface in cm (how far down the swimmer stays in water). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float Depth = 4000.f;

	/** Drag inside the water (CharacterMovement volume FluidFriction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float FluidFriction = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float TerminalVelocity = 600.f;

	/** Water plugin water body actor (AWaterBodyOcean / Lake / Custom) whose surface this zone follows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	TObjectPtr<AActor> WaterBodyActor = nullptr;

	UFUNCTION(BlueprintPure, Category = "Water")
	bool IsInsideXY(const FVector& WorldLocation) const;

	/** World-space water surface height at the given location (from the water body, with waves when available). */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetSurfaceZAt(const FVector& WorldLocation) const;

	/**
	 * Full water state at a location from the Water plugin body: surface height (swell included),
	 * surface normal (wave slope), water velocity (wave orbital motion / current) and water depth.
	 * Returns false when no water body is linked (outputs fall back to this zone's flat surface).
	 */
	bool GetWaterSampleAt(const FVector& WorldLocation, float& OutSurfaceZ, FVector& OutSurfaceNormal, FVector& OutSurfaceVelocity, float& OutWaterDepth) const;

	UFUNCTION(BlueprintPure, Category = "Water")
	float GetBaseSurfaceZ() const { return GetActorLocation().Z; }

	/** Water physics volume handed to the swimmer's capsule (created in BeginPlay). */
	UFUNCTION(BlueprintPure, Category = "Water")
	APhysicsVolume* GetWaterPhysicsVolume() const { return WaterVolume; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Water", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	UPROPERTY(Transient)
	APhysicsVolume* WaterVolume = nullptr;
};
```

### `Source/FPSGame/SwimZone.cpp`
```cpp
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

	// Built-in ocean swell: the Gerstner wave asset shipped with the Water plugin. Python cannot
	// assign class-typed properties on the level actor, so make sure the ocean actually has waves.
	// The asset is a UWaterWavesAsset; AWaterBody expects a UWaterWavesBase instance, so wrap it
	// into a UWaterWavesAssetReference owned by the body.
	if (AWaterBody* Body = Cast<AWaterBody>(WaterBodyActor))
	{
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
	}

	// Underwater look: if the water body has no underwater post process material, assign the one
	// shipped with the Water plugin and rebuild its dynamic instance.
	if (AWaterBody* Body = Cast<AWaterBody>(WaterBodyActor))
	{
		if (UWaterBodyComponent* BodyComp = Body->GetWaterBodyComponent())
		{
			if (!BodyComp->GetUnderwaterPostProcessMaterialInstance())
			{
				// UE 5.9 ships the underwater post process as MI_UnderWater_PostProcess_Volume_Custom
				// (instance of M_UnderWater_PostProcess_Volume); the unsuffixed name does not exist.
				if (UMaterialInterface* UnderwaterMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Water/Materials/PostProcessing/MI_UnderWater_PostProcess_Volume_Custom.MI_UnderWater_PostProcess_Volume_Custom")))
				{
					BodyComp->SetUnderwaterPostProcessMaterial(UnderwaterMat);
					UE_LOG(LogFPSGame, Log, TEXT("SWIMZONE: underwater post process set to %s"), *UnderwaterMat->GetName());
				}
				else
				{
					UE_LOG(LogFPSGame, Warning, TEXT("SWIMZONE: underwater post process material not found"));
				}
			}
		}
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
```

### `Source/FPSGame/FPSCharacter.cpp` (водная часть)
```cpp
// FPSCharacter.cpp — только водная часть (конструктор, BeginPlay, FindWaterZoneAt, UpdateWaterState, Jump, StopJumping, SwimTest)

// --- ctor (строки 37-45) ---
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	// Native swimming mode (entered when the capsule is pointed at a water APhysicsVolume).
	// Engine buoyancy is left at 0: the float height is driven by our own spring in
	// UpdateWaterState, which follows the Water plugin's surface height (waves included).
	Move->MaxSwimSpeed = SwimSpeed;
	Move->Buoyancy = 0.f;
	Move->BrakingDecelerationSwimming = 260.f;
}

// --- BeginPlay (строки 47-98, водная часть в конце) ---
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
}

// --- Tick (100-110) ---
void AFPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateWaterState(DeltaSeconds);

	if (Weapon && bWantsToFire && !Weapon->IsReloading())
	{
		Weapon->Fire();
	}
}

// --- строки 112-355 ---
bool AFPSCharacter::IsSwimmingNow() const
{
	const UCharacterMovementComponent* Move = GetCharacterMovement();
	return Move && Move->IsSwimming();
}

ASwimZone* AFPSCharacter::FindWaterZoneAt(const FVector& Location) const
{
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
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
		if (FeetZ <= SurfaceZ && HeadZ >= SurfaceZ - Zone->Depth && SurfaceZ > BestSurfaceZ)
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

	ASwimZone* Zone = FindWaterZoneAt(Loc);
	// Safety net: once swimming inside a zone's footprint, never lose the water because the
	// capsule slipped below the nominal bottom - lift it back into the column instead of
	// dropping it into the void (the old "falling forever" bug).
	if (!Zone && bInWater && ActiveWaterZone && ActiveWaterZone->IsInsideXY(Loc))
	{
		const float ActiveSurfaceZ = ActiveWaterZone->GetSurfaceZAt(Loc);
		const float FloorZ = ActiveSurfaceZ - ActiveWaterZone->Depth + HalfHeight + 40.f;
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
		// Head (capsule top) fully below the surface.
		bHeadUnderwater = (Loc.Z + HalfHeight) <= SurfaceZ;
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
		UE_LOG(LogFPSGame, Log, TEXT("Player left water (air %.0f)"), Air);
	}

	if (!bInWater)
	{
		Air = FMath::Min(MaxAir, Air + AirRefillRate * DeltaSeconds);
		return;
	}

	WaterDebugTimer -= DeltaSeconds;
	if (WaterDebugTimer <= 0.f && Move)
	{
		WaterDebugTimer = 0.5f;
		UE_LOG(LogFPSGame, Log, TEXT("Swim state: mode=%d swimming=%d z=%.0f surface=%.0f rel=%.0f vz=%.0f immersion=%.2f air=%.0f headUnder=%d slope=(%.2f,%.2f) flow=(%.0f,%.0f) depth=%.0f"), 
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
		// PhysSwimming already added gravity to Velocity.Z this frame; strip it so the spring
		// replaces gravity instead of fighting it, then re-apply the frame's gravity offset.
		const float GravityStep = Move->GetGravityZ() * DeltaSeconds;
		const float TrueVz = Move->Velocity.Z - GravityStep;
		float Accel = Err * BuoyancyStiffness - TrueVz * BuoyancyDamping;
		Accel = FMath::Clamp(Accel, -MaxBuoyancyAccel, MaxBuoyancyAccel);
		float TargetVZ = FMath::Clamp(TrueVz + Accel * DeltaSeconds, -MaxFloatVerticalSpeed, MaxFloatVerticalSpeed);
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
				Move->Velocity.X += Push.X * DeltaSeconds;
				Move->Velocity.Y += Push.Y * DeltaSeconds;
			}
			const float Coupling = FMath::Clamp(CurrentCoupling * DeltaSeconds, 0.f, 1.f);
			Move->Velocity.X += (SurfaceVelocity.X - Move->Velocity.X) * Coupling;
			Move->Velocity.Y += (SurfaceVelocity.Y - Move->Velocity.Y) * Coupling;
		}

		if (bHeadUnderwater)
		{
			// Breath drains under the surface; once empty the lungs burn and health drops.
			Air = FMath::Max(0.f, Air - AirDrainRate * DeltaSeconds);
			if (Air <= 0.f)
			{
				DrownTick += DeltaSeconds;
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
			Air = FMath::Min(MaxAir, Air + AirRefillRate * DeltaSeconds);
			DrownTick = 0.f;
		}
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

// --- SwimTest (357-394) ---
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
```

### `Source/FPSGame/FPSCharacter.h` (водные поля)
```cpp
// FPSCharacter.h — водные поля и дефолты
// строки 40-66 (публичные геттеры/консольная команда SwimTest)
	UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	UCharacterStateComponent* GetSurvivalState() const { return SurvivalState; }

	/** Water / swimming state (Salt & Oak): wading is not simulated, entering a water column starts swimming. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsInWater() const { return bInWater; }

	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsSwimmingNow() const;

	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	bool IsHeadUnderwater() const { return bHeadUnderwater; }

	/** 0..1 how much of the capsule is below the surface. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	float GetWaterImmersion() const { return WaterImmersion; }

	/** Breath left (0..100); drains while the head is under the surface, refills above water. */
	UFUNCTION(BlueprintPure, Category = "FPS|Water")
	float GetAir() const { return Air; }

	/** Developer console helper: jumps above the nearest water zone to test swimming ("SwimTest"). */
	UFUNCTION(Exec)
	void SwimTest();

	UPROPERTY(BlueprintAssignable, Category = "FPS|Health")

// строки 139-217 (дефолты физики плавания, воздух, приватные поля)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Movement")
	float SwimSpeed = 300.f;

	/** Float line: how deep the capsule centre sits below the surface when afloat (fraction of half height). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.1", ClampMax = "1.2"))
	float FloatHeightFactor = 0.55f;

	/** Buoyancy spring stiffness (1/s^2) and damping (1/s): how fast the swimmer settles on the water surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.1"))
	float BuoyancyStiffness = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float BuoyancyDamping = 4.2f;

	/** Limit of the spring acceleration and of vertical swim speed (cm/s^2, cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "10.0"))
	float MaxBuoyancyAccel = 1600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "10.0"))
	float MaxFloatVerticalSpeed = 420.f;

	/** How strongly the tilted wave surface pushes a floating swimmer down the wave face (cm/s^2 per unit slope). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float WaveDriftAccel = 16000.f;

	/** How fast a floating swimmer is carried by the water velocity (wave orbital motion / current), 1/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water|Physics", meta = (ClampMin = "0.0"))
	float CurrentCoupling = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water", meta = (ClampMin = "1.0"))
	float MaxAir = 100.f;

	/** Breath drain per second while the head is under the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float AirDrainRate = 9.f;

	/** Breath refill per second above the surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float AirRefillRate = 28.f;

	/** Damage per drowning tick once the breath is gone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Water")
	float DrownDamage = 8.f;

private:
	void UpdateWaterState(float DeltaSeconds);
	ASwimZone* FindWaterZoneAt(const FVector& Location) const;

	UPROPERTY()
	AFPSWeapon* Weapon = nullptr;

	UPROPERTY()
	TArray<TObjectPtr<ASwimZone>> WaterZones;

	UPROPERTY()
	TObjectPtr<ASwimZone> ActiveWaterZone = nullptr;

	float WaterDebugTimer = 0.f;
	int32 WaterVolumeRestores = 0;
	bool bDivingNow = false;

	float Health = 100.f;
	bool bWantsToFire = false;
	bool bIsSprinting = false;

	// Water / swimming
	float Air = 100.f;
	float WaterImmersion = 0.f;
	float DrownTick = 0.f;
	bool bInWater = false;
	bool bHeadUnderwater = false;
	bool bSwimUpHeld = false;
	// Latest water sample under the swimmer (from the Water plugin body)
	FVector WaterSurfaceNormal = FVector::UpVector;
	FVector WaterSurfaceVelocity = FVector::ZeroVector;
	float WaterDepthAtPawn = 0.f;
	bool bWaterSampleValid = false;
};
```
