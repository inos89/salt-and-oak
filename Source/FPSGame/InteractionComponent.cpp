#include "InteractionComponent.h"
#include "CharacterStateComponent.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "FPSGame.h"
#include "Interactable.h"

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

AActor* UInteractionComponent::GetOwnerActor() const
{
	return GetOwner();
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateTarget();

	if (bHolding && CurrentTarget && CurrentInteractable)
	{
		const float Duration = CurrentInteractable->GetInteractionDuration();
		if (Duration <= 0.f)
		{
			// Instant interactions fire from StartHold; nothing to accumulate.
			InteractionProgress = 1.f;
		}
		else
		{
			// Hero state slows the hands: exhausted/cold/hungry = trembling, slower work.
			if (!CachedState)
			{
				CachedState = GetOwner() ? GetOwner()->FindComponentByClass<UCharacterStateComponent>() : nullptr;
			}
			const float EffectiveSkill = SkillLevel * (CachedState ? CachedState->GetTremorFactor() : 1.f);
			InteractionProgress += (DeltaTime * FMath::Max(0.1f, EffectiveSkill)) / Duration;
			if (InteractionProgress >= 1.f)
			{
				UE_LOG(LogFPSGame, Log, TEXT("Interaction completed on %s"), *CurrentTarget->GetName());
				CurrentInteractable->OnInteractionCompleted(GetOwnerActor());
				InteractionProgress = 0.f;
				bHolding = false; // require a fresh press for repeat use
			}
		}
	}
}

void UInteractionComponent::StartHold()
{
	if (!CurrentTarget || !CurrentInteractable)
	{
		return;
	}
	bHolding = true;

	const float Duration = CurrentInteractable->GetInteractionDuration();
	CurrentInteractable->OnInteractionStarted(GetOwnerActor());
	if (Duration <= 0.f)
	{
		UE_LOG(LogFPSGame, Log, TEXT("Instant interaction completed on %s"), *CurrentTarget->GetName());
		CurrentInteractable->OnInteractionCompleted(GetOwnerActor());
		InteractionProgress = 1.f;
		bHolding = false;
	}
	else
	{
		InteractionProgress = 0.f;
	}
}

void UInteractionComponent::StopHold()
{
	if (bHolding)
	{
		ResetProgress(true);
	}
	bHolding = false;
}

void UInteractionComponent::ResetProgress(bool bNotifyCancel)
{
	if (bNotifyCancel && InteractionProgress > 0.f && CurrentInteractable)
	{
		CurrentInteractable->OnInteractionCancelled(GetOwnerActor());
	}
	InteractionProgress = 0.f;
}

void UInteractionComponent::UpdateTarget()
{
	AActor* Owner = GetOwnerActor();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	if (!CachedCamera)
	{
		CachedCamera = Owner->FindComponentByClass<UCameraComponent>();
	}
	if (!CachedCamera)
	{
		return;
	}

	const FVector Start = CachedCamera->GetComponentLocation();
	const FVector End = Start + CachedCamera->GetComponentRotation().Vector() * InteractRange;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Owner);
	Params.bTraceComplex = false;

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
	if (bDebugTrace)
	{
		DrawDebugLine(World, Start, bHit ? Hit.Location : End, bHit ? FColor::Green : FColor::Red, false, 0.f, 0, 1.5f);
	}

	AActor* NewTarget = nullptr;
	IInteractable* NewInteractable = nullptr;
	if (bHit && Hit.GetActor())
	{
		if (IInteractable* Candidate = Cast<IInteractable>(Hit.GetActor()))
		{
			if (Candidate->CanInteract(Owner))
			{
				NewTarget = Hit.GetActor();
				NewInteractable = Candidate;
			}
		}
	}

	if (NewTarget != CurrentTarget)
	{
		ResetProgress(true);
		CurrentTarget = NewTarget;
		CurrentInteractable = NewInteractable;
		bHolding = false;
	}

	CurrentPrompt = CurrentInteractable ? CurrentInteractable->GetInteractionPrompt() : FText::GetEmpty();
}
