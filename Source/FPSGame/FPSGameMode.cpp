#include "FPSGameMode.h"
#include "Engine/TargetPoint.h"
#include "FPSCharacter.h"
#include "FPSEnemy.h"
#include "FPSGame.h"
#include "FPSHUD.h"
#include "Kismet/GameplayStatics.h"

AFPSGameMode::AFPSGameMode()
{
	DefaultPawnClass = AFPSCharacter::StaticClass();
	PlayerControllerClass = APlayerController::StaticClass();
	HUDClass = AFPSHUD::StaticClass();
	EnemyClass = AFPSEnemy::StaticClass();
}

void AFPSGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!bEnableEnemyWaves)
	{
		UE_LOG(LogFPSGame, Log, TEXT("FPSGameMode: Salt & Oak story slice (legacy enemy waves disabled)"));
		return;
	}

	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), SpawnPoints);
	UE_LOG(LogFPSGame, Log, TEXT("Found %d spawn points (tag them EnemySpawn and place at least 1)"), SpawnPoints.Num());

	GetWorldTimerManager().SetTimer(WaveTimerHandle, this, &AFPSGameMode::SpawnWave, 1.f, false);
}

void AFPSGameMode::SpawnWave()
{
	++CurrentWave;
	EnemiesAlive = 0;

	if (SpawnPoints.Num() == 0)
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), SpawnPoints);
	}

	for (int32 i = 0; i < EnemiesPerWave; ++i)
	{
		AActor* Point = SpawnPoints.Num() > 0 ? SpawnPoints[i % SpawnPoints.Num()] : nullptr;
		const FVector Loc = Point ? Point->GetActorLocation() : FVector(800.f, 0.f, 100.f);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (AFPSEnemy* Enemy = GetWorld()->SpawnActor<AFPSEnemy>(EnemyClass, Loc, FRotator::ZeroRotator, Params))
		{
			++EnemiesAlive;
			Enemy->OnDestroyed.AddDynamic(this, &AFPSGameMode::OnEnemyDestroyed);
		}
	}

	UE_LOG(LogFPSGame, Log, TEXT("Wave %d: spawned %d enemies"), CurrentWave, EnemiesAlive);
	GetWorldTimerManager().SetTimer(WaveTimerHandle, this, &AFPSGameMode::CheckWaveFinished, 1.f, true);
}

void AFPSGameMode::OnEnemyDestroyed(AActor* DestroyedActor)
{
	EnemiesAlive = FMath::Max(0, EnemiesAlive - 1);
	UE_LOG(LogFPSGame, Log, TEXT("Enemy destroyed, alive=%d wave=%d"), EnemiesAlive, CurrentWave);
}

void AFPSGameMode::CheckWaveFinished()
{
	if (EnemiesAlive <= 0 && CurrentWave > 0)
	{
		GetWorldTimerManager().ClearTimer(WaveTimerHandle);
		EnemiesPerWave += 2;
		GetWorldTimerManager().SetTimer(WaveTimerHandle, this, &AFPSGameMode::SpawnWave, SecondsBetweenWaves, false);
	}
}
