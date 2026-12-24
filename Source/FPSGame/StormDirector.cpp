#include "StormDirector.h"
#include "BreachRepairPoint.h"
#include "CannonActor.h"
#include "Components/SceneComponent.h"
#include "FPSGame.h"
#include "HoldFloodSystem.h"
#include "NavigatorHenrik.h"
#include "ShipBracePoint.h"
#include "ShipRoot.h"

AStormDirector::AStormDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AStormDirector::BeginPlay()
{
	Super::BeginPlay();
	ApplyIntensity(CalmIntensity);
	UE_LOG(LogFPSGame, Log, TEXT("StormDirector ready: calm %.0f s, onset %.0f s, peak %.0f s, exit %.0f s"),
		StartDelay, OnsetDuration, PeakDuration, ExitDuration);
}

FText AStormDirector::GetPhaseName() const
{
	switch (Phase)
	{
	case 0: return FText::FromString(TEXT("ЗАТИШЬЕ ПЕРЕД ШТОРМОМ"));
	case 1: return FText::FromString(TEXT("ШТОРМ: НАКАТ"));
	case 2: return FText::FromString(TEXT("ШТОРМ: ПИК"));
	case 3: return FText::FromString(TEXT("ШТОРМ: ВЫХОД ИЗ ФРОНТА"));
	default: return FText::FromString(TEXT("ШТОРМ СТИХ"));
	}
}

bool AStormDirector::IsLazaretReinforced() const
{
	return LazaretBrace && LazaretBrace->IsComplete();
}

bool AStormDirector::IsRiggingSecured() const
{
	return RiggingBrace && RiggingBrace->IsComplete();
}

void AStormDirector::SetBanner(const FString& Text, float Seconds)
{
	BannerText = Text;
	BannerTimeLeft = Seconds;
	BannerDuration = FMath::Max(0.1f, Seconds);
	UE_LOG(LogFPSGame, Log, TEXT("Storm banner: %s"), *Text);
}

void AStormDirector::ApplyIntensity(float NewIntensity)
{
	StormIntensity = FMath::Clamp(NewIntensity, 0.f, 1.f);
	if (FloodSystem)
	{
		FloodSystem->StormIntensity = StormIntensity;
	}
	if (ShipRootRef)
	{
		ShipRootRef->StormIntensity = StormIntensity;
	}
}

void AStormDirector::StartStorm()
{
	if (Phase == 0)
	{
		EnterPhase(1);
	}
}

void AStormDirector::AdvancePhase()
{
	if (Phase <= 0)
	{
		StartStorm();
		return;
	}
	if (Phase >= 4)
	{
		return;
	}
	// Fire anything that was still pending in the closing phase before moving on.
	TickPhaseEvents(Phase, 1.f);
	EnterPhase(Phase + 1);
}

void AStormDirector::EnterPhase(int32 NewPhase)
{
	Phase = NewPhase;
	PhaseElapsed = 0.f;
	PhaseProgress = 0.f;

	const FString Name = GetPhaseName().ToString();
	UE_LOG(LogFPSGame, Warning, TEXT("STORM phase %d: %s"), Phase, *Name);
	if (Phase >= 1 && Phase <= 3)
	{
		SetBanner(Name, 5.f);
	}
	if (Phase >= 4)
	{
		EvaluateEnding();
	}
}

void AStormDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	BannerTimeLeft = FMath::Max(0.f, BannerTimeLeft - DeltaSeconds);
	const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (Phase >= 4)
	{
		ApplyIntensity(AfterStormIntensity + 0.015f * FMath::Sin(T * 0.5f));
		return;
	}

	if (Phase == 0)
	{
		PhaseElapsed += DeltaSeconds;
		ApplyIntensity(CalmIntensity + 0.03f * FMath::Sin(T * 0.5f));
		if (bAutoStart && PhaseElapsed >= StartDelay)
		{
			EnterPhase(1);
		}
		return;
	}

	PhaseElapsed += DeltaSeconds;
	const float Duration = FMath::Max(1.f, Phase == 1 ? OnsetDuration : (Phase == 2 ? PeakDuration : ExitDuration));
	PhaseProgress = FMath::Clamp(PhaseElapsed / Duration, 0.f, 1.f);

	float S = CalmIntensity;
	if (Phase == 1)
	{
		// Onset: sea builds from the pre-storm swell to heavy weather.
		const float Ease = FMath::SmoothStep(0.f, 1.f, PhaseProgress);
		S = FMath::Lerp(CalmIntensity, 0.78f, Ease) + 0.025f * FMath::Sin(T * 0.9f);
	}
	else if (Phase == 2)
	{
		// Peak: full storm crest in the middle of the phase, easing slightly toward the exit.
		S = 0.78f + 0.22f * FMath::Sin(PhaseProgress * PI) + 0.025f * FMath::Sin(T * 1.4f);
	}
	else
	{
		// Exit: front passes, the sea settles toward aftermath calm.
		const float Ease = FMath::SmoothStep(0.f, 1.f, PhaseProgress);
		S = FMath::Lerp(0.78f, AfterStormIntensity, Ease) + 0.02f * FMath::Sin(T * 0.8f);
	}
	ApplyIntensity(S);

	TickPhaseEvents(Phase, PhaseProgress);

	// Early founder: water reached capacity before the storm ran its course.
	if (FloodSystem && FloodSystem->WaterVolume >= FloodSystem->Capacity)
	{
		UE_LOG(LogFPSGame, Error, TEXT("STORM: hold flooded to capacity during phase %d — ship founders"), Phase);
		EnterPhase(4);
		return;
	}

	if (PhaseProgress >= 1.f)
	{
		AdvancePhase();
	}
}

void AStormDirector::TickPhaseEvents(int32 InPhase, float InProgress)
{
	if (InPhase == 1)
	{
		// Anchor 1 (onset): old underwater seam bursts in the hold (+18/min).
		if (InProgress >= 0.25f && !bBreachOpened)
		{
			bBreachOpened = true;
			if (StormBreach)
			{
				StormBreach->ActivateBreach();
			}
			SetBanner(TEXT("Трюм: старый шов раскрылся — течь!"), 5.f);
			UE_LOG(LogFPSGame, Warning, TEXT("STORM event: old hull seam burst (+18/min) — wedge, patch, oakum, tar"));
		}
	}
	else if (InPhase == 2)
	{
		// Anchor 2 (peak): mast bandage fastening snaps; sail flogs, shroud must be reefed and tensioned.
		if (InProgress >= 0.12f && !bRiggingSnapped)
		{
			bRiggingSnapped = true;
			SetBanner(TEXT("Верхняя палуба: сорвало крепление на грот-мачте!"), 5.f);
			UE_LOG(LogFPSGame, Warning, TEXT("STORM event: mast bandage fastening snapped — reef the main sail and tension the shroud"));
		}
		// Anchor 3 (peak): cannon stopper rope snaps; the carriage starts slamming into the bulkhead.
		if (InProgress >= 0.40f && !bCannonSnapped)
		{
			bCannonSnapped = true;
			if (Cannon)
			{
				Cannon->BreakBrake();
			}
			SetBanner(TEXT("Орудийная палуба: стопор пушки сорван!"), 5.f);
			UE_LOG(LogFPSGame, Warning, TEXT("STORM event: cannon stopper rope snapped — wedge and lash the carriage"));
		}
	}
	else if (InPhase == 3)
	{
		// Anchor 4 (exit): lazaret brace shifts. Shored bulkhead holds; otherwise Henrik's wound reopens.
		if (InProgress >= 0.30f && !bHenrikEventDone)
		{
			bHenrikEventDone = true;
			if (IsLazaretReinforced())
			{
				SetBanner(TEXT("Лазарет: дубовый упор выдержал качку"), 5.f);
				UE_LOG(LogFPSGame, Log, TEXT("STORM event: lazaret bulkhead held (reinforced) — Henrik stays lucid"));
			}
			else
			{
				if (Henrik)
				{
					Henrik->ApplyStormSetback();
				}
				SetBanner(TEXT("Лазарет: крепление не выдержало — рана Генриха открылась!"), 5.f);
				UE_LOG(LogFPSGame, Warning, TEXT("STORM event: lazaret brace shifted, Henrik's old wound reopened"));
			}
		}
	}
}

void AStormDirector::EvaluateEnding()
{
	const float Water = FloodSystem ? FloodSystem->WaterVolume : 0.f;
	const float Capacity = FloodSystem ? FloodSystem->Capacity : 1000.f;
	const float Overflow = FloodSystem ? FloodSystem->OverflowThreshold : 750.f;
	const int32 Unsealed = FloodSystem ? FloodSystem->CountUnsealedBreaches() : 0;

	// Founder: the hold swallowed the ship.
	if (FloodSystem && Water >= Capacity)
	{
		Outcome = EStormOutcome::Foundered;
		EndingTitle = FText::FromString(TEXT("СВЯТОЙ МАРТИН ЛЁГ НА БОРТ"));
		EndingBody = FText::FromString(
			TEXT("Вода перехлестнула порог трюма и ушла на орудийную палубу.\n")
			TEXT("Помпа захлебнулась. Генрих больше не отдаёт команд — только смотрит на воду.\n")
			TEXT("Итог: корпус не выдержал шторма. В следующий раз — больше дубовых латок и горячей смолы."));
		UE_LOG(LogFPSGame, Error, TEXT("STORM ENDING: Founder (water %.0f/%.0f, unsealed breaches %d)"), Water, Capacity, Unsealed);
		return;
	}

	const bool bHenrikOk = !Henrik || (!Henrik->HasStormSetback() && Henrik->Fever < 60.f);
	const bool bHullSolid = FloodSystem && Water < Overflow && Unsealed == 0;
	const bool bRiggingOk = IsRiggingSecured();
	const bool bCannonOk = !Cannon || !Cannon->IsBrakeFailed();

	if (!bHenrikOk)
	{
		// Variant A: hull held, navigator broken (oak went into the hold, lazaret left unshored / wound reopened).
		Outcome = EStormOutcome::EndingA;
		EndingTitle = FText::FromString(TEXT("КОРПУС УДЕРЖАН — ГЕНРИХ НА ГРАНИ"));
		EndingBody = FText::FromString(
			TEXT("На палубе пахнет гарью, сырой смолой и солью. Внизу, в лазарете, кто-то слабо скребётся о косяк.\n")
			TEXT("Генрих: «Ты… заткнул дыры… а меня оставил… в мокром гробу.»\n")
			TEXT("Томас: «Пустил бы доски на твою переборку — мы бы сейчас разговаривали с рыбами.»\n")
			TEXT("Генрих: «Смотри на север… за туманом. Но я… больше не ручаюсь за цифры.»\n")
			TEXT("Итог: галеон на плаву, но навигатор в бреду — точность курса потеряна."));
		UE_LOG(LogFPSGame, Warning, TEXT("STORM ENDING: A — hull held, navigator broken (water %.0f, unsealed %d, rigging %d, cannon %d, fever %.0f)"),
			Water, Unsealed, bRiggingOk ? 1 : 0, bCannonOk ? 1 : 0, Henrik ? Henrik->Fever : -1.f);
		return;
	}

	if (bHullSolid && bRiggingOk && bCannonOk)
	{
		// Variant C: ideal assembly — hull tight, navigator lucid, rig saved, carriage secured.
		Outcome = EStormOutcome::EndingC;
		EndingTitle = FText::FromString(TEXT("ИДЕАЛЬНАЯ СБОРКА"));
		EndingBody = FText::FromString(
			TEXT("Ветер стихает до ровного, плотного дыхания. На горизонте, сквозь рваную пелену тумана, — зубчатый силуэт скал.\n")
			TEXT("Генрих: «Черт возьми… Ты действительно заколотил его. Даже конопатка не вылезла.»\n")
			TEXT("Томас: «Не радуйся. Это только камни. Нам ещё нужно понять, кто ждёт нас в бухте.»\n")
			TEXT("Итог: корпус держит, навигатор в строю, рангоут зарифлен, лафет заклинен — архипелаг ждёт."));
		UE_LOG(LogFPSGame, Log, TEXT("STORM ENDING: C — ideal assembly (water %.0f, all breaches sealed, rigging secured, cannon secured)"), Water);
		return;
	}

	// Variant B: navigator safe and lucid, but the hull/rig/carriage is on its last thread.
	Outcome = EStormOutcome::EndingB;
	EndingTitle = FText::FromString(TEXT("ЛАЗАРЕТ УКРЕПЛЁН — КОРПУС НА ВОЛОСКЕ ОТ ПЕРЕЛИВА"));
	EndingBody = FText::FromString(
		TEXT("В трюме вода стоит у самого порога второй палубы. Помпа щёлкает вхолостую на каждом третьем качке.\n")
		TEXT("Томас: «Держи курс! Швы на левом борту поют!»\n")
		TEXT("Генрих: «Я держу. На два румба правее рифов — там отмель, но глубже, чем ты думаешь.\n")
		TEXT("Не останавливайся, плотник. Ты спас мне ногу — докажи, что дотащишь этот гроб до рассвета.»\n")
		TEXT("Итог: навигатор в строю и даёт точный ориентир, но любая новая волна потребует немедленного клина в трюме."));
	UE_LOG(LogFPSGame, Warning, TEXT("STORM ENDING: B — navigator safe, hull strained (water %.0f/%.0f, unsealed %d, rigging %d, cannon %d)"),
		Water, Overflow, Unsealed, bRiggingOk ? 1 : 0, bCannonOk ? 1 : 0);
}
