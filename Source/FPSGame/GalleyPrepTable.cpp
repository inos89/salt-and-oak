#include "GalleyPrepTable.h"
#include "KitchenPrepComponent.h"
#include "Components/SceneComponent.h"
#include "FPSGame.h"

AGalleyPrepTable::AGalleyPrepTable()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// The prep state lives on AFPSCharacter (single UKitchenPrepComponent per player).
}

static UKitchenPrepComponent* FindPrepComponent(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	return Actor->FindComponentByClass<UKitchenPrepComponent>();
}

FText AGalleyPrepTable::GetInteractionPrompt() const
{
	const UKitchenPrepComponent* Prep = FindPrepComponent(this);
	const bool bActive = Prep && Prep->GetState() != EPrepItemState::Idle;
	return bActive ? FText::FromString(TEXT("Отложить нож")) : FText::FromString(TEXT("Резать на доске"));
}

bool AGalleyPrepTable::CanInteract(AActor* Interactor) const
{
	if (!Interactor)
	{
		return false;
	}
	const UKitchenPrepComponent* Prep = FindPrepComponent(this);
	if (!Prep)
	{
		Prep = FindPrepComponent(Interactor);
	}
	if (!Prep)
	{
		return false;
	}
	const EPrepItemState St = Prep->GetState();
	return St == EPrepItemState::Idle || St == EPrepItemState::Cutting || St == EPrepItemState::Slipping;
}

void AGalleyPrepTable::OnInteractionCompleted(AActor* Interactor)
{
	UKitchenPrepComponent* Prep = FindPrepComponent(this);
	if (!Prep)
	{
		Prep = FindPrepComponent(Interactor);
	}
	if (!Prep)
	{
		return;
	}

	const EPrepItemState St = Prep->GetState();
	if (St == EPrepItemState::Idle)
	{
		Prep->StartPrep(RequiredCutWork);
		UE_LOG(LogFPSGame, Log, TEXT("GalleyPrepTable %s: prep started (work %.1f)"), *GetName(), RequiredCutWork);
	}
	else if (St == EPrepItemState::Cutting || St == EPrepItemState::Slipping)
	{
		Prep->CancelPrep();
		UE_LOG(LogFPSGame, Log, TEXT("GalleyPrepTable %s: prep cancelled"), *GetName());
	}
}
