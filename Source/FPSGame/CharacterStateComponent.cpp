#include "CharacterStateComponent.h"
#include "Camera/CameraComponent.h"
#include "FPSGame.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

UCharacterStateComponent::UCharacterStateComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

float UCharacterStateComponent::GetTremorFactor() const
{
	float Factor = 1.f;
	if (Energy < 25.f) Factor = FMath::Min(Factor, 0.55f);
	if (Warmth < 25.f) Factor = FMath::Min(Factor, 0.6f);
	if (Hydration < 20.f) Factor = FMath::Min(Factor, 0.65f);
	if (Satiety < 20.f) Factor = FMath::Min(Factor, 0.7f);
	return Factor;
}

void UCharacterStateComponent::DrinkWater()
{
	Hydration = FMath::Min(100.f, Hydration + 40.f);
	Satiety = FMath::Min(100.f, Satiety + 2.f);
	bLoggedThirst = false;
	UE_LOG(LogFPSGame, Log, TEXT("Thomas drinks from the barrel. Hydration %.0f"), Hydration);
}

void UCharacterStateComponent::EatRation()
{
	Satiety = FMath::Min(100.f, Satiety + 35.f);
	Hydration = FMath::Max(0.f, Hydration - 4.f);
	bLoggedHunger = false;
	UE_LOG(LogFPSGame, Log, TEXT("Thomas eats a ration. Satiety %.0f"), Satiety);
}

void UCharacterStateComponent::SleepRestore()
{
	Energy = 100.f;
	Hydration = FMath::Max(0.f, Hydration - 8.f);
	Satiety = FMath::Max(0.f, Satiety - 6.f);
	Warmth = FMath::Min(100.f, Warmth + 30.f);
	bLoggedExhaustion = false;
	UE_LOG(LogFPSGame, Log, TEXT("Thomas sleeps it off a little. Energy %.0f Hydration %.0f Warmth %.0f"), Energy, Hydration, Warmth);
}

void UCharacterStateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	Hydration = FMath::Max(0.f, Hydration - HydrationDrainPerSec * DeltaTime);
	Satiety = FMath::Max(0.f, Satiety - SatietyDrainPerSec * DeltaTime);

	float EnergyDrain = EnergyDrainPerSec;
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (ACharacter* Char = Cast<ACharacter>(Pawn))
		{
			if (Char->GetCharacterMovement()->MaxWalkSpeed > 600.f)
			{
				EnergyDrain += SprintExtraDrainPerSec;
			}
		}
	}
	Energy = FMath::Max(0.f, Energy - EnergyDrain * DeltaTime);

	// Warmth: cold creeps in when hungry/dehydrated, recovers otherwise (slowly).
	if (Satiety < 30.f || Hydration < 25.f)
	{
		Warmth = FMath::Max(0.f, Warmth - 0.3f * DeltaTime);
	}
	else
	{
		Warmth = FMath::Min(100.f, Warmth + 0.12f * DeltaTime);
	}

	// One-shot diegetic warnings (no HUD numbers; status read from frame effects).
	if (Hydration < 20.f && !bLoggedThirst) { bLoggedThirst = true; UE_LOG(LogFPSGame, Warning, TEXT("Thomas is parched: lips cracking, hands trembling.")); }
	if (Satiety < 20.f && !bLoggedHunger) { bLoggedHunger = true; UE_LOG(LogFPSGame, Warning, TEXT("Thomas is starving: frame desaturating, energy failing.")); }
	if (Energy < 20.f && !bLoggedExhaustion) { bLoggedExhaustion = true; UE_LOG(LogFPSGame, Warning, TEXT("Thomas is exhausted: he must sleep.")); }

	ApplyCameraEffects(DeltaTime);
}

void UCharacterStateComponent::ApplyCameraEffects(float DeltaTime)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}
	if (!CachedCamera)
	{
		CachedCamera = Pawn->FindComponentByClass<UCameraComponent>();
	}
	if (!CachedCamera)
	{
		return;
	}

	// Desaturation + tunnel vignette grow as hydration/satiety/energy fall.
	const float WorstNeed = FMath::Min3(Hydration, Satiety, Energy);
	const float Need01 = FMath::Clamp((35.f - WorstNeed) / 35.f, 0.f, 1.f);
	const float Saturation = 1.f - 0.45f * Need01;
	const float Vignette = 0.35f + 0.4f * Need01 + (Warmth < 30.f ? 0.25f : 0.f);

	FPostProcessSettings& PPS = CachedCamera->PostProcessSettings;
	PPS.bOverride_ColorSaturation = true;
	PPS.ColorSaturation = FVector4(Saturation, Saturation, Saturation, 1.f);
	PPS.bOverride_VignetteIntensity = true;
	PPS.VignetteIntensity = Vignette;

	// Hand tremor shakes the view when cold/exhausted (also slows interactions via GetTremorFactor).
	const float Tremor = 1.f - GetTremorFactor();
	if (Tremor > 0.01f && Pawn->GetController())
	{
		const float T = FMath::Sin(GetWorld() ? GetWorld()->GetTimeSeconds() * 13.f : 0.f);
		Pawn->AddControllerPitchInput(T * 0.02f * Tremor * DeltaTime * 60.f * 0.016f);
		Pawn->AddControllerYawInput(FMath::Cos(GetWorld() ? GetWorld()->GetTimeSeconds() * 11.f : 0.f) * 0.015f * Tremor * DeltaTime * 60.f * 0.016f);
	}
}
