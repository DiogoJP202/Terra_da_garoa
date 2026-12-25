// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Sound/TDGStepCycle.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGStepCycleTest
{
	constexpr float StepLength = 75.f;

	/** Uma caminhada com os ruídos que ela fez. */
	struct FStroll
	{
		FTDGStepCycle Cycle;
		int32 Noises = 0;
		float Distance = 0.f;

		/** Distância desde o último ruído, e a menor e a maior entre dois deles. */
		float Silent = 0.f;
		float ShortestGap = MAX_flt;
		float LongestGap = 0.f;

		void Walk(float Length, float Frame = 170.f / 60.f)
		{
			for (float Left = FMath::Abs(Length); Left > UE_KINDA_SMALL_NUMBER; Left -= Frame)
			{
				const float Piece = FMath::Min(Frame, Left);
				Distance += Piece;
				Silent += Piece;
				LongestGap = FMath::Max(LongestGap, Silent);
				if (Cycle.Walk(Length < 0.f ? -Piece : Piece, StepLength))
				{
					ShortestGap = Noises > 0 ? FMath::Min(ShortestGap, Silent) : ShortestGap;
					++Noises;
					Silent = 0.f;
				}
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGStepCycleTest, "TerraDaGaroa.Sound.StepCycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTDGStepCycleTest::RunTest(const FString& Parameters)
{
	using namespace TDGStepCycleTest;

	FTDGStepCycle Two;
	TestTrue(TEXT("Um passo inteiro faz ruído, com o pé direito no chão"), Two.Walk(StepLength, StepLength) && FMath::IsNearlyEqual(Two.GetPhase(), 0.5f, 1.e-4f));
	TestTrue(TEXT("O segundo fecha o ciclo, com o esquerdo"), Two.Walk(StepLength, StepLength) && FMath::IsNearlyZero(FMath::FindDeltaAngleDegrees(0.f, Two.GetPhase() * 360.f), 0.1f));

	// A conta não pode depender da velocidade do computador.
	for (const float FramesPerSecond : { 15.f, 30.f, 60.f, 144.f })
	{
		for (const float Way : { 1.f, -1.f })
		{
			FStroll Stroll;
			Stroll.Walk(Way * 30.5f * StepLength, 170.f / FramesPerSecond);
			const FString What = FString::Printf(TEXT("%.0f quadros por segundo, %s"), FramesPerSecond, Way > 0.f ? TEXT("de frente") : TEXT("de costas"));
			TestTrue(FString::Printf(TEXT("%s: um ruído por passo (%d em 30,5 passos)"), *What, Stroll.Noises), Stroll.Noises == 30 || (Way < 0.f && Stroll.Noises == 31));
			TestTrue(FString::Printf(TEXT("%s: ritmo igual (de %.0f a %.0f cm)"), *What, Stroll.ShortestGap, Stroll.LongestGap),
				Stroll.ShortestGap > StepLength - 12.f && Stroll.LongestGap < StepLength + 12.f);
		}
	}

	// Girar não anda, e por isso não faz ruído, mas troca os pés.
	FStroll Turned;
	Turned.Cycle.Turn(60.f);
	TestNearlyEqual(TEXT("Girar 60 graus é trocar de pé, para qualquer lado"), Turned.Cycle.GetPhase(), 0.5f, 1.e-4f);
	Turned.Cycle.Turn(-60.f);
	TestNearlyEqual(TEXT("e mais 60 volta ao primeiro"), FMath::FindDeltaAngleDegrees(0.f, Turned.Cycle.GetPhase() * 360.f), 0.f, 0.1f);

	// Girar ou ir e voltar entre dois pedacinhos pula o ponto em que o pé encosta. Nada disso pode calar a caminhada.
	for (const float Piece : { 12.f, 20.f, 30.f, 37.f, 50.f, 70.f })
	{
		for (const float Turn : { 0.f, 15.f, 45.f, 60.f, 90.f })
		{
			for (const bool bBackAndForth : { false, true })
			{
				FStroll Sneaky;
				for (int32 Index = 0; Index < 60; ++Index)
				{
					Sneaky.Walk(bBackAndForth && Index % 2 == 1 ? -Piece : Piece);
					Sneaky.Cycle.Turn(Turn);
				}
				const FString What = FString::Printf(TEXT("Pedaços de %.0f cm, giro de %.0f graus%s"), Piece, Turn, bBackAndForth ? TEXT(", indo e voltando") : TEXT(""));
				TestTrue(FString::Printf(TEXT("%s: nunca passa de um passo e um quarto calado (%.0f cm)"), *What, Sneaky.LongestGap), Sneaky.LongestGap <= StepLength * 1.25f + 3.f);
				TestTrue(FString::Printf(TEXT("%s: nem faz dois ruídos em meio passo (%.0f cm)"), *What, Sneaky.ShortestGap), Sneaky.ShortestGap >= StepLength * 0.5f - 0.1f);
			}
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
