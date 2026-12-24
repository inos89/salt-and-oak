#include "FPSEnemy.h"
#include "Engine/DamageEvents.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AFPSEnemy::AFPSEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 85.f);
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.8f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void AFPSEnemy::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
}

void AFPSEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead)
	{
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!PlayerPawn)
	{
		return;
	}

	const FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
	const float Distance = ToPlayer.Size();
	const FVector Direction = Distance > KINDA_SMALL_NUMBER ? ToPlayer / Distance : FVector::ZeroVector;

	if (Distance > AttackRange)
	{
		AddMovementInput(Direction, 1.0f);
	}
	else
	{
		// Face the player and hit on cooldown.
		const FRotator YawRot(0.f, Direction.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), YawRot, DeltaSeconds, 8.f));

		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
		if (Now - LastAttackTime >= AttackCooldownSeconds)
		{
			LastAttackTime = Now;
			FDamageEvent DamageEvent;
			PlayerPawn->TakeDamage(AttackDamage, DamageEvent, GetController(), this);
		}
	}
}

float AFPSEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (bDead)
	{
		return Actual;
	}

	Health -= Actual;
	if (Health <= 0.f)
	{
		Die();
	}
	return Actual;
}

void AFPSEnemy::Die()
{
	bDead = true;
	// GameMode counts deaths by polling alive enemies / this destroy is the signal for the wave spawner.
	Destroy();
}
