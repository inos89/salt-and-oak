#include "FPSHUD.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "FPSCharacter.h"
#include "InteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "StormDirector.h"

void AFPSHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}

	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;

	// Storm overlays are independent of interaction targeting.
	if (!CachedStorm.IsValid())
	{
		CachedStorm = Cast<AStormDirector>(UGameplayStatics::GetActorOfClass(GetWorld(), AStormDirector::StaticClass()));
	}
	if (const AStormDirector* Storm = CachedStorm.Get())
	{
		DrawStormBanner(Storm, CX);
		DrawStormEnding(Storm, CX, CY);
	}

	const AFPSCharacter* Player = Cast<AFPSCharacter>(GetOwningPawn());
	if (!Player)
	{
		return;
	}

	const UInteractionComponent* Interaction = Player->GetInteractionComponent();
	if (!Interaction || !Interaction->CurrentTarget)
	{
		return; // clean frame: no stats, no crosshair at rest
	}

	const FLinearColor Color(1.f, 0.95f, 0.85f, 0.9f);

	const auto DrawLine = [&](FVector2D Start, FVector2D End, float Thickness)
	{
		FCanvasLineItem Line(Start, End);
		Line.SetColor(Color);
		Line.LineThickness = Thickness;
		Canvas->DrawItem(Line);
	};

	// Tiny dot reticle (4 short ticks around center)
	const float Gap = 3.f;
	const float Len = 5.f;
	DrawLine(FVector2D(CX - Gap - Len, CY), FVector2D(CX - Gap, CY), 1.5f);
	DrawLine(FVector2D(CX + Gap, CY), FVector2D(CX + Gap + Len, CY), 1.5f);
	DrawLine(FVector2D(CX, CY - Gap - Len), FVector2D(CX, CY - Gap), 1.5f);
	DrawLine(FVector2D(CX, CY + Gap), FVector2D(CX, CY + Gap + Len), 1.5f);

	// Prompt text under the reticle
	if (!Interaction->CurrentPrompt.IsEmpty())
	{
		FCanvasTextItem PromptItem(FVector2D(CX, CY + 20.f), Interaction->CurrentPrompt, GEngine->GetLargeFont(), Color);
		PromptItem.Scale = FVector2D(0.85f, 0.85f);
		PromptItem.bCentreX = true;
		Canvas->DrawItem(PromptItem);
	}

	// Thin progress line (no numbers)
	const float Progress = FMath::Clamp(Interaction->InteractionProgress, 0.f, 1.f);
	if (Progress > 0.f)
	{
		const float BarWidth = 140.f;
		const float BarY = CY + 48.f;
		DrawLine(FVector2D(CX - BarWidth * 0.5f, BarY), FVector2D(CX + BarWidth * 0.5f, BarY), 2.f);
		DrawLine(FVector2D(CX - BarWidth * 0.5f, BarY), FVector2D(CX - BarWidth * 0.5f + BarWidth * Progress, BarY), 3.f);
	}
}

void AFPSHUD::DrawStormBanner(const AStormDirector* Storm, float CX)
{
	if (!Storm || Storm->BannerTimeLeft <= 0.f || Storm->BannerText.IsEmpty())
	{
		return;
	}

	// Fade in over 0.35 s, hold, fade out over the last second.
	const float Elapsed = Storm->BannerDuration - Storm->BannerTimeLeft;
	const float FadeIn = FMath::Clamp(Elapsed / 0.35f, 0.f, 1.f);
	const float FadeOut = FMath::Clamp(Storm->BannerTimeLeft / 1.f, 0.f, 1.f);
	const float Alpha = FadeIn * FadeOut;
	if (Alpha <= 0.01f)
	{
		return;
	}

	const FLinearColor Color(0.88f, 0.83f, 0.7f, 0.92f * Alpha);
	FCanvasTextItem Item(FVector2D(CX, Canvas->ClipY * 0.085f), FText::FromString(Storm->BannerText), GEngine->GetLargeFont(), Color);
	Item.Scale = FVector2D(0.95f, 0.95f);
	Item.bCentreX = true;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.7f * Alpha));
	Canvas->DrawItem(Item);
}

void AFPSHUD::DrawStormEnding(const AStormDirector* Storm, float CX, float CY)
{
	if (!Storm || Storm->Outcome == EStormOutcome::NotOver)
	{
		return;
	}

	const float PanelW = FMath::Min(Canvas->ClipX * 0.76f, 1220.f);
	const float PanelH = FMath::Min(Canvas->ClipY * 0.66f, 520.f);
	const FVector2D PanelPos(CX - PanelW * 0.5f, CY - PanelH * 0.5f + 16.f);

	FCanvasTileItem Panel(PanelPos, FVector2D(PanelW, PanelH), FLinearColor(0.012f, 0.014f, 0.02f, 0.82f));
	Panel.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Panel);

	float Y = PanelPos.Y + 30.f;
	{
		FCanvasTextItem Title(FVector2D(CX, Y), Storm->EndingTitle, GEngine->GetLargeFont(), FLinearColor(0.94f, 0.87f, 0.68f, 1.f));
		Title.Scale = FVector2D(1.15f, 1.15f);
		Title.bCentreX = true;
		Title.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		Canvas->DrawItem(Title);
	}
	Y += 38.f;

	// Thin divider (no numbers, no icons: just a hairline like the interaction bar).
	{
		FCanvasLineItem Line(FVector2D(CX - PanelW * 0.32f, Y), FVector2D(CX + PanelW * 0.32f, Y));
		Line.SetColor(FLinearColor(0.94f, 0.87f, 0.68f, 0.45f));
		Line.LineThickness = 1.f;
		Canvas->DrawItem(Line);
	}
	Y += 22.f;

	TArray<FString> Lines;
	Storm->EndingBody.ToString().ParseIntoArray(Lines, TEXT("\n"), true);
	for (const FString& Line : Lines)
	{
		FCanvasTextItem Item(FVector2D(CX, Y), FText::FromString(Line), GEngine->GetMediumFont(), FLinearColor(0.9f, 0.88f, 0.82f, 1.f));
		Item.Scale = FVector2D(0.92f, 0.92f);
		Item.bCentreX = true;
		Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		Canvas->DrawItem(Item);
		Y += 29.f;
	}

	Y += 8.f;
	{
		FCanvasTextItem Hint(FVector2D(CX, Y), FText::FromString(TEXT("Шторм позади. Можно осмотреть корабль.")), GEngine->GetMediumFont(), FLinearColor(0.62f, 0.6f, 0.55f, 0.9f));
		Hint.Scale = FVector2D(0.8f, 0.8f);
		Hint.bCentreX = true;
		Canvas->DrawItem(Hint);
	}
}
