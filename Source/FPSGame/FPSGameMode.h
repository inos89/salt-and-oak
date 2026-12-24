#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FPSGameMode.generated.h"

class AFPSEnemy;

/** Wave spawner: finds TargetPoints tagged "EnemySpawn", spawns a wave, waits until all are dead, then next wave. */
UCLASS()
class FPSGAME_API AFPSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFPSGameMode();

	UFUNCTION(BlueprintPure, Category = "FPS|Game")
	int32 GetWave() const { return CurrentWave; }

	UFUNCTION(BlueprintPure, Category = "FPS|Game")
	int32 GetEnemiesAlive() const { return EnemiesAlive; }

	UFUNCTION(BlueprintPure, Category = "FPS|Game")
	int32 GetEnemiesPerWave() const { return EnemiesPerWave; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Game")
	TSubclassOf<AFPSEnemy> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Game")
	int32 EnemiesPerWave = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Game")
	float SecondsBetweenWaves = 3.f;

	/** Legacy wave shooter mode. OFF for Salt & Oak (story slice): no enemy waves on the deck. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Game")
	bool bEnableEnemyWaves = false;

protected:
	virtual void BeginPlay() override;

private:
	void SpawnWave();
	void CheckWaveFinished();

	UFUNCTION()
	void OnEnemyDestroyed(AActor* DestroyedActor);

	TArray<AActor*> SpawnPoints;
	int32 CurrentWave = 0;
	int32 EnemiesAlive = 0;
	FTimerHandle WaveTimerHandle;
};
