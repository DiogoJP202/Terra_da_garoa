// Terra da Garoa

#include "Prototype/TDGDialMotion.h"

namespace
{
	/** Quanto o dedo sai do disco ao soltar, e onde ele espera em cima do próximo furo. */
	constexpr float HoverHeight = 0.35f;

	/** Quão rápido a mão flutua até onde vai esperar. */
	constexpr float HoverSpeed = 12.f;

	int32 CountSteps(float From, float To, int32 Max)
	{
		const auto Passed = [Max](float Degrees) { return FMath::Min(FMath::FloorToInt32(Degrees / FTDGDialMotion::HoleStep), Max); };
		return Passed(To) - Passed(From);
	}
}

const FVector FTDGDialMotion::RestFinger(1.0, 1.3, -1.1);

FVector FTDGDialMotion::GetHole(int32 Digit, float Angle)
{
	const double Place = FMath::DegreesToRadians(StopAngle + GetTurn(Digit) - Angle);
	return FVector(0.0, FMath::Cos(Place), FMath::Sin(Place));
}

FTDGDialEvents FTDGDialMotion::Advance(float Seconds, const FTDGDialPace& Pace)
{
	FTDGDialEvents Events;

	// Um quadro longo pode atravessar vários passos, e nenhum estalo pode se perder nele.
	while (Seconds > 0.f)
	{
		if (Step == EStep::Rest)
		{
			if (Queue.IsEmpty())
			{
				Hover(RestFinger, Seconds);
				break;
			}
			Enter(EStep::Reach);
		}

		const int32 Digit = Queue[0];
		const float Turn = GetTurn(Digit);
		const float StepSeconds = GetStepSeconds(Pace);
		const float Spent = FMath::Min(Seconds, StepSeconds - Elapsed);
		Elapsed += Spent;
		Seconds -= Spent;
		const bool bDone = Elapsed >= StepSeconds;
		const float Part = bDone ? 1.f : Elapsed / StepSeconds;
		const float PreviousAngle = Angle;

		switch (Step)
		{
		case EStep::Reach:
			Finger = FMath::Lerp(ReachFrom, GetHole(Digit, 0.f), FMath::SmoothStep(0.f, 1.f, Part));
			break;

		case EStep::Turn:
			Angle = Turn * Part;
			Finger = GetHole(Digit, Angle);
			Events.Notches += CountSteps(PreviousAngle, Angle, MAX_int32);
			break;

		case EStep::Lift:
			Finger.X = HoverHeight * Part;
			break;

		default:
			// O último trecho da volta é mudo: é a folga que separa um número do seguinte.
			Angle = Turn * (1.f - Part);
			Events.Pulses += CountSteps(Turn - PreviousAngle, Turn - Angle, GetPulses(Digit));
			Hover(Queue.IsValidIndex(1) ? GetHole(Queue[1], 0.f) + FVector(HoverHeight, 0.0, 0.0) : RestFinger, Spent);
			break;
		}

		if (bDone)
		{
			if (Step == EStep::Return)
			{
				Events.Digits.Add(Digit);
				Queue.RemoveAt(0);
			}
			Enter(Step == EStep::Return ? EStep::Rest : static_cast<EStep>(static_cast<uint8>(Step) + 1));
		}
	}
	return Events;
}

float FTDGDialMotion::GetStepSeconds(const FTDGDialPace& Pace) const
{
	switch (Step)
	{
	case EStep::Reach:
		return Pace.ReachSeconds;
	case EStep::Turn:
		return GetTurn(Queue[0]) / Pace.TurnSpeed;
	case EStep::Lift:
		return Pace.LiftSeconds;
	default:
		return GetTurn(Queue[0]) / Pace.ReturnSpeed;
	}
}

void FTDGDialMotion::Enter(EStep NewStep)
{
	Step = NewStep;
	Elapsed = 0.f;
	ReachFrom = Finger;
}

void FTDGDialMotion::Hover(const FVector& Place, float Seconds)
{
	Finger = FMath::Lerp(Finger, Place, 1.f - FMath::Exp(-HoverSpeed * Seconds));
}
