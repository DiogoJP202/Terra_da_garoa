// Terra da Garoa

#include "Camera/CameraComponent.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGDialMotion.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGDialTest
{
	/** Disca até o disco parar, em quadros iguais, e guarda o que aconteceu. */
	struct FDialled
	{
		FTDGDialEvents Events;
		float Seconds = 0.f;
		float Turned = 0.f;

		/** Maior distância entre o dedo e o furo que ele empurra. */
		float Slip = 0.f;

		/** Maior salto do dedo de um quadro para o outro. */
		float Jump = 0.f;

		FDialled(const TArray<int32>& Number, float FrameSeconds)
		{
			FTDGDialMotion Dial;
			for (const int32 Digit : Number)
			{
				Dial.Press(Digit);
			}
			int32 Done = 0;
			while (!Dial.IsIdle() && Seconds < 30.f)
			{
				const FVector Before = Dial.GetFinger();
				const float AngleBefore = Dial.GetAngle();
				const FTDGDialEvents Now = Dial.Advance(FrameSeconds, FTDGDialPace());
				Seconds += FrameSeconds;
				Events.Notches += Now.Notches;
				Events.Pulses += Now.Pulses;
				Events.Digits.Append(Now.Digits);
				Turned = FMath::Max(Turned, Dial.GetAngle());
				Jump = FMath::Max(Jump, static_cast<float>(FVector::Dist(Before, Dial.GetFinger())));
				if (Dial.IsTurning() || Dial.GetAngle() > AngleBefore)
				{
					// No quadro em que chega ao batente, o dedo já pode estar saindo, mas ainda em cima do furo.
					FVector Off = Dial.GetFinger() - FTDGDialMotion::GetHole(Number[Done], Dial.GetAngle());
					Off.X = Dial.IsTurning() ? Off.X : 0.0;
					Slip = FMath::Max(Slip, static_cast<float>(Off.Size()));
				}
				Done += Now.Digits.Num();
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDialTest, "TerraDaGaroa.Phone.DialTurnsAndClicks", TDGTestFlags)

bool FTDGDialTest::RunTest(const FString& Parameters)
{
	using TDGDialTest::FDialled;
	constexpr float Frame = 1.f / 60.f;

	const FVector Stop = FTDGDialMotion::GetHole(1, FTDGDialMotion::GetTurn(1));
	TestTrue(TEXT("O batente fica à direita e abaixo do centro"), Stop.Y > 0.8 && Stop.Z < -0.4);
	TestTrue(TEXT("O 1 fica em cima, à direita. O 0, embaixo, logo depois do batente"), FTDGDialMotion::GetHole(1, 0.f).Z > 0.4 && FTDGDialMotion::GetHole(0, 0.f).Z < Stop.Z);

	for (int32 Digit = 0; Digit <= 9; ++Digit)
	{
		const FString Name = FString::Printf(TEXT("Número %d"), Digit);
		const int32 Pulses = Digit == 0 ? 10 : Digit;
		const FDialled Dialled({ Digit }, Frame);
		TestEqual(Name + TEXT(": estalos"), Dialled.Events.Pulses, Pulses);
		TestEqual(Name + TEXT(": giro"), Dialled.Turned, (Pulses + 1) * 30.f, 0.1f);
		TestTrue(Name + TEXT(": discado uma vez só"), Dialled.Events.Digits == TArray<int32>({ Digit }));
		TestTrue(FString::Printf(TEXT("%s: o dedo não sai do furo que empurra (%.4f)"), *Name, Dialled.Slip), Dialled.Slip < 0.001f);
		TestTrue(FString::Printf(TEXT("%s: a mão não pula de lugar (%.2f)"), *Name, Dialled.Jump), Dialled.Jump < 0.75f);
		TestTrue(Name + TEXT(": o furo termina no batente"), FTDGDialMotion::GetHole(Digit, FTDGDialMotion::GetTurn(Digit)).Equals(Stop, 0.001));
	}

	const FDialled Shortest({ 1, 1, 1, 1 }, Frame);
	const FDialled Longest({ 0, 0, 0, 0 }, Frame);
	TestEqual(TEXT("O ramal mais rápido de discar, em segundos"), Shortest.Seconds, 2.f, 0.1f);
	TestEqual(TEXT("O mais demorado"), Longest.Seconds, 8.f, 0.1f);

	const FDialled Typed({ 2, 1, 3, 1 }, Frame);
	TestTrue(TEXT("Quem digita rápido não perde número nem ordem"), Typed.Events.Digits == TArray<int32>({ 2, 1, 3, 1 }) && Typed.Events.Pulses == 7);
	const FDialled Slow({ 2, 1, 3, 1 }, 0.4f);
	TestTrue(TEXT("Nem com o jogo engasgando"), Slow.Events.Digits == Typed.Events.Digits && Slow.Events.Pulses == Typed.Events.Pulses && Slow.Events.Notches == Typed.Events.Notches);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGHandOnDialTest, "TerraDaGaroa.Phone.HandPushesTheHole", TDGTestFlags)

bool FTDGHandOnDialTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	ATDGCharacter* Body = World.SpawnPlayer<ATDGPlayerController>(FVector(100, 0, 90), 180.f);
	const APlayerController* Player = CastChecked<APlayerController>(Body->GetController());
	ATDGPrototypePayphone* Phone = World.GetTestWorld()->SpawnActor<ATDGPrototypePayphone>();
	const USceneComponent* Dial = CastChecked<USceneComponent>(Phone->GetDefaultSubobjectByName(TEXT("Dial")));
	const USceneComponent* Hand = CastChecked<USceneComponent>(Phone->GetDefaultSubobjectByName(TEXT("Hand")));
	const UCameraComponent* Camera = Phone->FindComponentByClass<UCameraComponent>();

	Phone->Press(5);
	World.Advance(0.5f);
	TestTrue(TEXT("Sem ninguém no telefone, o disco não se mexe"), Dial->GetRelativeRotation().IsNearlyZero() && !Hand->IsVisible());

	Phone->Interact(Body);
	TestTrue(TEXT("Usar o orelhão corta para perto dele"), Player->GetViewTarget() == Phone && Hand->IsVisible());
	TestTrue(TEXT("O corpo não fica na frente da câmera"), Body->IsHidden());
	TestFalse(TEXT("Em uso, ele não pede para ser usado de novo"), Phone->CanInteract());

	for (const int32 Digit : { 1, 6, 0 })
	{
		// O furo no lugar em que descansa, medido no próprio disco: é um ponto da malha, que gira com ela.
		constexpr double HoleRadius = 5.8;
		const FVector Hole = FTDGDialMotion::GetHole(Digit, 0.f) * FVector(0.0, -HoleRadius, HoleRadius);
		double Farthest = 0.0;
		FVector LastPush = FVector::ZeroVector;
		int32 Frames = 0;
		Phone->Press(Digit);
		do
		{
			World.Advance(FTDGTestWorld::FrameTime);
			if (Phone->GetMotion().IsTurning())
			{
				FVector Off = Phone->GetActorTransform().InverseTransformVector(Hand->GetComponentLocation() - Dial->GetComponentTransform().TransformPosition(Hole));
				Off.X = 0.0;
				Farthest = FMath::Max(Farthest, Off.Size());
				LastPush = Hand->GetComponentLocation() - Dial->GetComponentLocation();
				++Frames;
			}
		} while (!Phone->GetMotion().IsIdle() && Frames < 300);
		TestTrue(FString::Printf(TEXT("Número %d: em %d quadros, a ponta do dedo não sai do furo da malha (%.3f cm)"), Digit, Frames, Farthest), Frames > 3 && Farthest < 0.05);

		// Na tela, e não nos eixos: é o que mostraria um disco girando ao contrário.
		TestTrue(FString::Printf(TEXT("Número %d: visto pela câmera, o giro termina à direita e embaixo"), Digit), (LastPush | Camera->GetRightVector()) > 3.0 && (LastPush | Camera->GetUpVector()) < -0.5);
	}

	Phone->Press(9);
	World.Advance(0.4f);
	TestTrue(TEXT("No meio de um número, o disco está girado"), Phone->GetMotion().GetAngle() > 30.f);
	Phone->Leave();
	TestTrue(TEXT("Largar o telefone solta o disco e esquece o número"), Dial->GetRelativeRotation().IsNearlyZero() && Phone->GetMotion().IsIdle());
	TestTrue(TEXT("O corpo volta, e a mão some"), !Body->IsHidden() && !Hand->IsVisible() && Phone->CanInteract());

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
