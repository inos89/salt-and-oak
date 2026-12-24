#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FPSHUD.generated.h"

class AStormDirector;

/**
 * Salt & Oak clean-frame Canvas HUD: nothing is drawn at rest.
 * While UInteractionComponent has a target: tiny dot + prompt + thin progress line.
 * During the final storm: a fading caption on phase changes / anchor failures, and the
 * ending epilogue panel once the storm is over.
 */
UCLASS()
class FPSGAME_API AFPSHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawStormBanner(const AStormDirector* Storm, float CX);
	void DrawStormEnding(const AStormDirector* Storm, float CX, float CY);

	TWeakObjectPtr<AStormDirector> CachedStorm;
};
