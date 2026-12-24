#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FPSEnemy.generated.h"

class UStaticMeshComponent;

/** Simple melee chaser: walks to the player, hits in range, dies from weapon damage. */
UCLASS()
class FPSGAME_API AFPSEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AFPSEnemy();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Enemy")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Enemy")
	float MoveSpeed = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Enemy")
	float AttackRange = 190.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Enemy")
	float AttackDamage = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS|Enemy")
	float AttackCooldownSeconds = 1.0f;

protected:
	virtual void BeginPlay() override;

private:
	void Die();

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* BodyMesh;

	float Health = 100.f;
	float LastAttackTime = -100.f;
	bool bDead = false;
};
