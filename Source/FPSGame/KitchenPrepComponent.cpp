#include "KitchenPrepComponent.h"

UKitchenPrepComponent::UKitchenPrepComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UKitchenPrepComponent::StartPrep(float RequiredCutWork)
{
	RequiredWork = FMath::Max(1.f, RequiredCutWork);
	CutProgress = 0.f;
	ItemOffset = FVector2D::ZeroVector;
	ItemVelocity = FVector2D::ZeroVector;
	bIsBracing = false;
	State = EPrepItemState::Cutting;
	SetComponentTickEnabled(true);
	OnPrepProgressChanged.Broadcast(0.f);
}

void UKitchenPrepComponent::CancelPrep()
{
	State = EPrepItemState::Idle;
	bIsBracing = false;
	ItemVelocity = FVector2D::ZeroVector;
	SetComponentTickEnabled(false);
}

void UKitchenPrepComponent::SetBracing(bool bNewBracing)
{
	bIsBracing = bNewBracing;
}

void UKitchenPrepComponent::SetShipTiltDeg(float RollDeg, float PitchDeg)
{
	ShipRollDeg = RollDeg;
	ShipPitchDeg = PitchDeg;
}

void UKitchenPrepComponent::ApplyCutStroke(float Impulse)
{
	if (State != EPrepItemState::Cutting && State != EPrepItemState::Slipping)
	{
		return;
	}

	// Cutting while unbraced during a heavy roll is slightly less effective.
	const float TiltMag = FMath::Sqrt(ShipRollDeg * ShipRollDeg + ShipPitchDeg * ShipPitchDeg);
	const float RollPenalty = (!bIsBracing && TiltMag > SlipThresholdDeg) ? 0.55f : 1.f;

	CutProgress = FMath::Min(RequiredWork, CutProgress + FMath::Max(0.f, Impulse) * RollPenalty);
	OnPrepProgressChanged.Broadcast(GetProgressNormalized());

	if (CutProgress >= RequiredWork)
	{
		State = EPrepItemState::Done;
		ItemVelocity = FVector2D::ZeroVector;
		SetComponentTickEnabled(false);
		OnPrepFinished.Broadcast(false);
	}
}

void UKitchenPrepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (State != EPrepItemState::Cutting && State != EPrepItemState::Slipping)
	{
		return;
	}

	const float Dt = FMath::Clamp(DeltaTime, 0.001f, 0.05f);
	const FVector2D Tilt(ShipRollDeg, ShipPitchDeg);
	const float TiltMag = Tilt.Size();

	if (TiltMag > SlipThresholdDeg)
	{
		const FVector2D Dir = Tilt.GetSafeNormal();
		const float Excess = TiltMag - SlipThresholdDeg;
		const float DampingMult = bIsBracing ? (1.f - BraceDamping) : 1.f;

		ItemVelocity += Dir * (Excess * SlipAccelPerDeg * DampingMult) * Dt;
		State = bIsBracing ? EPrepItemState::Cutting : EPrepItemState::Slipping;
	}
	else
	{
		State = EPrepItemState::Cutting;
	}

	// Friction on wet oak board.
	ItemVelocity *= FMath::Exp(-4.5f * Dt);
	ItemOffset += ItemVelocity * Dt;

	if (ItemOffset.Size() > BoardRadiusCm)
	{
		ItemOffset = ItemOffset.GetClampedToMaxSize(BoardRadiusCm);
		CutProgress = FMath::Max(0.f, CutProgress - SlipProgressPenalty);
		ItemVelocity = FVector2D::ZeroVector;
		OnPrepProgressChanged.Broadcast(GetProgressNormalized());
	}
}
