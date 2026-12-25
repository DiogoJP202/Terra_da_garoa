// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeOpening.h"
#include "Prototype/TDGPrototypeTV.h"
#include "Prototype/TDGPrototypeVisitor.h"
#include "Sound/TDGFootstepComponent.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGNoiseSourcesTest
{
	/** Mundo com o personagem que faz barulho e a lista de ruídos. */
	struct FNoisyWorld : public FTDGTestWorld
	{
		UTDGSoundSubsystem* Sound = nullptr;
		ATDGPrototypeVisitor* Body = nullptr;
		TArray<FTDGNoise> Noises;

		/** A respiração não interessa a quem testa portas e TV. */
		bool bKeepBreath = false;

		FNoisyWorld()
		{
			Sound = GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>();
			Sound->OnNoise.AddLambda([this](const FTDGNoise& Noise)
			{
				if (bKeepBreath || Noise.Kind != ETDGNoiseKind::Breath)
				{
					Noises.Add(Noise);
				}
			});
			Body = SpawnPlayer<APlayerController, ATDGPrototypeVisitor>();
			Advance(0.2f);
		}

		ATDGPrototypeOpening* SpawnDoor(const FVector& Place)
		{
			ATDGPrototypeOpening* Door = GetTestWorld()->SpawnActor<ATDGPrototypeOpening>(Place, FRotator::ZeroRotator);
			Door->GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			return Door;
		}

		void SetGait(ETDGGait Gait)
		{
			Body->GetLocomotion()->SetRunning(Gait == ETDGGait::Run);
			Body->GetLocomotion()->SetSoftStep(Gait == ETDGGait::Soft);
		}

		/** Anda em linha reta, devolve a distância em metros e guarda só os ruídos desse trecho. */
		double Walk(ETDGGait Gait, float Seconds)
		{
			SetGait(Gait);
			Noises.Reset();
			const FVector Start = Body->GetActorLocation();
			Body->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
			Advance(Seconds);
			const double Distance = FVector::Dist2D(Start, Body->GetActorLocation()) / 100.0;
			Body->GetLocomotion()->SetMoveInput(FVector2D::ZeroVector, 0.f);
			return Distance;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGGaitNoiseTest, "TerraDaGaroa.Sound.GaitReach", TDGTestFlags)

bool FTDGGaitNoiseTest::RunTest(const FString& Parameters)
{
	TDGNoiseSourcesTest::FNoisyWorld World;

	struct FCase
	{
		ETDGGait Gait;
		const TCHAR* Name;
		ETDGNoiseKind Kind;
		float Reach;
		double Speed;
		double Stride;
	};
	for (const FCase& Case : {
		FCase{ ETDGGait::Soft, TEXT("Passo leve"), ETDGNoiseKind::SoftStep, 2.f, 0.8, 0.5 },
		FCase{ ETDGGait::Walk, TEXT("Andar"), ETDGNoiseKind::Step, 5.f, 1.7, 0.75 },
		FCase{ ETDGGait::Run, TEXT("Correr"), ETDGNoiseKind::RunStep, 12.f, 3.6, 1.1 } })
	{
		const double Distance = World.Walk(Case.Gait, 4.f);
		TestNearlyEqual(FString::Printf(TEXT("%s: velocidade, com a arrancada"), Case.Name), Distance / 4.0, Case.Speed, 0.15);
		TestNearlyEqual(FString::Printf(TEXT("%s: um ruído por passo"), Case.Name), static_cast<double>(World.Noises.Num()), Distance / Case.Stride, 1.1);
		for (const FTDGNoise& Noise : World.Noises)
		{
			TestTrue(FString::Printf(TEXT("%s: tipo e alcance da tabela"), Case.Name), Noise.Kind == Case.Kind && Noise.Reach == Case.Reach);
			TestEqual(FString::Printf(TEXT("%s: é uma caminhada só"), Case.Name), Noise.OriginId, World.Noises[0].OriginId);
		}
		World.Advance(2.5f); // Para. O próximo trecho é outra caminhada.
	}

	World.bKeepBreath = true;
	World.Noises.Reset();
	World.Advance(7.f);
	TestTrue(FString::Printf(TEXT("Parado, só respira (%d ruídos)"), World.Noises.Num()), World.Noises.Num() >= 2 && World.Noises.Num() <= 3);
	for (const FTDGNoise& Noise : World.Noises)
	{
		TestTrue(TEXT("Respirar alcança 1 m"), Noise.Kind == ETDGNoiseKind::Breath && Noise.Reach == 1.f);
	}
	World.bKeepBreath = false;

	// A distância se soma entre as paradas. Sem isso, toques curtos na tecla seriam um jeito de passar em silêncio.
	for (const double Turn : { 0.0, 60.0 })
	{
		constexpr int32 Pieces = 10;
		int32 Steps = 0;
		double Meters = 0.0;
		for (int32 Piece = 0; Piece < Pieces; ++Piece)
		{
			Meters += World.Walk(ETDGGait::Walk, 0.25f);
			World.Advance(0.5f);
			Steps += World.Noises.Num();
			World.Body->AddActorWorldRotation(FRotator(0.0, Turn, 0.0));
			World.Advance(0.05f);
		}
		TestTrue(FString::Printf(TEXT("Cada pedacinho é menor que um passo (%.2f m)"), Meters / Pieces), Meters / Pieces < 0.75);
		TestTrue(FString::Printf(TEXT("Andar aos pedacinhos também faz barulho, girando %.0f graus entre eles (%d passos em %.1f m)"), Turn, Steps, Meters),
			Steps >= FMath::FloorToInt32(Meters / (0.75 * 1.25)));
	}
	World.Body->SetActorRotation(FRotator::ZeroRotator);
	World.Advance(0.1f);

	// A animação lê estes números. O comprimento do passo é o da tabela em cada velocidade.
	const UTDGFootstepComponent* Feet = World.Body->FindComponentByClass<UTDGFootstepComponent>();
	TestTrue(TEXT("Parado, os pés não se mexem"), !Feet->IsStepping() && Feet->GetStride() == 0.f);
	for (const TPair<ETDGGait, float>& Case : { TPair<ETDGGait, float>(ETDGGait::Soft, 50.f), { ETDGGait::Walk, 75.f }, { ETDGGait::Run, 110.f } })
	{
		World.SetGait(Case.Key);
		World.Body->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
		World.Advance(1.f);
		TestTrue(TEXT("Andando, os pés se mexem"), Feet->IsStepping());
		TestNearlyEqual(TEXT("Comprimento do passo"), Feet->GetStride(), Case.Value, 0.5f);
	}
	World.Body->GetLocomotion()->SetMoveInput(FVector2D::ZeroVector, 0.f);
	World.Advance(1.f);

	World.Noises.Reset();
	const float PhaseBefore = Feet->GetPhase();
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		World.Body->AddActorWorldRotation(FRotator(0.0, 3.0, 0.0));
		World.Advance(FTDGTestWorld::FrameTime);
		TestTrue(TEXT("Girando no lugar, os pés se mexem"), Feet->IsStepping());
	}
	TestNearlyEqual(TEXT("Um quarto de volta é um passo e meio"), FMath::Frac(Feet->GetPhase() - PhaseBefore), 0.75f, 0.01f);
	TestTrue(TEXT("e não faz barulho"), World.Noises.IsEmpty());
	World.Body->SetActorRotation(FRotator::ZeroRotator);
	World.Advance(0.1f);

	World.SpawnBlock(World.Body->GetActorLocation() + FVector(60, 0, 0), FVector(20, 200, 150));
	World.Walk(ETDGGait::Run, 1.f);
	World.Walk(ETDGGait::Run, 2.f);
	TestTrue(TEXT("Correr contra a parede não faz passos"), World.Noises.IsEmpty());

	World.SetGait(ETDGGait::Run);
	World.Body->GetLocomotion()->SetSoftStep(true);
	TestTrue(TEXT("Com as duas teclas, vale o passo leve"), World.Body->GetLocomotion()->GetGait() == ETDGGait::Soft);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDoorForceTest, "TerraDaGaroa.Sound.DoorForce", TDGTestFlags)

bool FTDGDoorForceTest::RunTest(const FString& Parameters)
{
	TDGNoiseSourcesTest::FNoisyWorld World;
	const FVector Doorway(150, 0, 0);
	ATDGPrototypeOpening* Door = World.SpawnDoor(Doorway);
	const UTDGPortalComponent& Portal = *Door->GetPortal();
	TestTrue(TEXT("A porta começa fechada e tira 6 m do som"), !Portal.IsOpen() && Portal.GetLoss() == 6.f);

	World.Walk(ETDGGait::Walk, 2.f);
	TestTrue(TEXT("Fechada, ela barra o caminho"), World.Body->GetActorLocation().X < Doorway.X - 30.0);

	struct FCase
	{
		ETDGGait Gait;
		const TCHAR* Name;
		ETDGNoiseKind Kind;
		float Reach;
		float Seconds;
	};
	for (const FCase& Case : {
		FCase{ ETDGGait::Soft, TEXT("Leve"), ETDGNoiseKind::DoorSoft, 4.f, 1.f },
		FCase{ ETDGGait::Walk, TEXT("Normal"), ETDGNoiseKind::Door, 6.f, 0.6f },
		FCase{ ETDGGait::Run, TEXT("Batida"), ETDGNoiseKind::DoorSlam, 18.f, 0.25f } })
	{
		const auto MadeNoise = [&]() { return World.Noises.Num() == 1 && World.Noises[0].Kind == Case.Kind && World.Noises[0].Reach == Case.Reach; };
		World.SetGait(Case.Gait);

		World.Noises.Reset();
		Door->Interact(World.Body);
		TestTrue(FString::Printf(TEXT("%s: abrir faz o ruído da tabela, já no começo"), Case.Name), MadeNoise());
		TestTrue(FString::Printf(TEXT("%s: e deixa de abafar"), Case.Name), Portal.IsOpen() && Portal.GetLoss() == 0.f);
		TestFalse(FString::Printf(TEXT("%s: girando, não aceita outra ordem"), Case.Name), Door->CanInteract());
		World.Advance(Case.Seconds + 0.1f);
		TestTrue(FString::Printf(TEXT("%s: aberta, dá para fechar"), Case.Name), Door->CanInteract());

		World.Noises.Reset();
		Door->Interact(World.Body);
		World.Advance(Case.Seconds * 0.5f);
		TestTrue(FString::Printf(TEXT("%s: fechando, ainda não fez ruído"), Case.Name), World.Noises.IsEmpty() && Portal.IsOpen());
		World.Advance(Case.Seconds * 0.5f + 0.1f);
		TestTrue(FString::Printf(TEXT("%s: o ruído sai quando ela encosta no batente"), Case.Name), MadeNoise() && !Portal.IsOpen());
	}

	World.SetGait(ETDGGait::Walk);
	Door->Interact(World.Body);
	World.Advance(0.7f);
	World.Body->SetActorLocation(Doorway + FVector(0, 0, 90));
	World.Advance(0.1f);
	TestFalse(TEXT("Com alguém no vão, não dá para fechar"), Door->CanInteract());

	World.Body->SetActorLocation(Doorway + FVector(-100, 0, 90));
	World.Advance(0.1f);
	Door->Interact(World.Body);
	World.Body->SetActorLocation(Doorway + FVector(0, 0, 90));
	World.Advance(1.5f);
	TestTrue(TEXT("Quem entra no vão com ela fechando não fica preso: ela volta a abrir"), Portal.IsOpen() && World.Body->GetActorLocation().Equals(Doorway + FVector(0, 0, 90), 3.0));

	World.Body->SetActorLocation(Doorway + FVector(-100, 0, 90));
	World.Advance(0.1f);
	World.SetGait(ETDGGait::Run);
	Door->Interact(World.Body);
	World.Advance(0.5f);
	World.Noises.Reset();
	AActor* Creature = World.SpawnBlock(FVector(3000, 0, 90), FVector(10));
	Door->GetPortal()->RequestOpen(Creature, 1.f);
	TestTrue(TEXT("Uma criatura abre pela abertura, e o ruído é dela"), Portal.IsOpen() && World.Noises.Num() == 1 && World.Noises[0].Kind == ETDGNoiseKind::Door && World.Noises[0].EmitterId == Creature->GetUniqueID());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSpringDoorTest, "TerraDaGaroa.Sound.SpringDoor", TDGTestFlags)

bool FTDGSpringDoorTest::RunTest(const FString& Parameters)
{
	TDGNoiseSourcesTest::FNoisyWorld World;
	const FVector Doorway(150, 0, 0);
	const FVector InDoorway = Doorway + FVector(0, 0, 90);
	const FVector Beside = Doorway + FVector(-100, 0, 90);
	ATDGPrototypeOpening* Door = World.SpawnDoor(Doorway);
	const UTDGPortalComponent& Portal = *Door->GetPortal();

	Door->Interact(World.Body);
	World.Advance(20.f);
	TestTrue(TEXT("Sem mola, ela fica como foi deixada"), Portal.IsOpen());
	Door->Interact(World.Body);
	World.Advance(1.f);

	// Andando, abrir leva 0,6 s. Fechar sozinha leva 1 s, como no passo leve.
	Door->SetSpring(3.f);
	World.Noises.Reset();
	Door->Interact(World.Body);
	World.Advance(3.4f);
	TestTrue(TEXT("Com mola, ela dá tempo de passar"), Portal.IsOpen() && !Door->IsActorTickEnabled());
	World.Advance(1.5f);
	TestTrue(TEXT("e depois se fecha sozinha"), !Portal.IsOpen() && Door->CanInteract());
	if (TestEqual(TEXT("Um ruído ao abrir e outro ao se fechar"), World.Noises.Num(), 2))
	{
		TestTrue(TEXT("O segundo é baixo, tem nome próprio e não é de ninguém"), World.Noises[1].Kind == ETDGNoiseKind::DoorSpring && World.Noises[1].Reach == 4.f && World.Noises[1].EmitterId == 0);
	}

	Door->Interact(World.Body);
	World.Advance(0.7f);
	World.Body->SetActorLocation(InDoorway);
	World.Noises.Reset();
	bool bWaits = true;
	for (int32 Second = 0; Second < 12; ++Second)
	{
		World.Advance(1.f);
		bWaits &= Portal.IsOpen() && !Door->IsActorTickEnabled();
	}
	TestTrue(TEXT("Com alguém no vão, ela espera aberta, parada e muda"), bWaits && World.Noises.IsEmpty());
	World.Body->SetActorLocation(Beside);
	World.Advance(4.2f);
	TestFalse(TEXT("e se fecha depois que a pessoa sai"), Portal.IsOpen());

	Door->Interact(World.Body);
	World.Advance(4.1f);
	TestTrue(TEXT("Aos 4 s, ela está no meio do caminho"), Portal.IsOpen() && Door->IsActorTickEnabled());
	World.Body->SetActorLocation(InDoorway);
	World.Advance(2.f);
	TestTrue(TEXT("Quem entra nessa hora não fica preso: ela volta a abrir"), Portal.IsOpen() && World.Body->GetActorLocation().Equals(InDoorway, 3.0));
	World.Body->SetActorLocation(Beside);
	World.Advance(4.2f);
	TestFalse(TEXT("e se fecha de novo quando dá"), Portal.IsOpen());

	Door->Interact(World.Body);
	World.Advance(2.f);
	World.Noises.Reset();
	Door->Interact(World.Body);
	World.Advance(10.f);
	TestTrue(TEXT("Fechada à mão antes da hora, ela não faz mais nada sozinha"), !Portal.IsOpen() && World.Noises.Num() == 1 && World.Noises[0].Kind == ETDGNoiseKind::Door);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGTVNoiseTest, "TerraDaGaroa.Sound.TVIsOneNoise", TDGTestFlags)

bool FTDGTVNoiseTest::RunTest(const FString& Parameters)
{
	TDGNoiseSourcesTest::FNoisyWorld World;
	ATDGPrototypeTV* TV = World.GetTestWorld()->SpawnActor<ATDGPrototypeTV>(FVector(300, 0, 100), FRotator::ZeroRotator);

	World.Noises.Reset();
	TV->Interact(World.Body);
	const TArray<FTDGNoise>& Sources = World.Sound->GetSources();
	TestTrue(TEXT("Ligar faz um ruído e deixa uma fonte"), World.Noises.Num() == 1 && World.Noises[0].Reach == 10.f && Sources.Num() == 1 && Sources[0].OriginId == World.Noises[0].OriginId);
	const int32 First = World.Noises[0].OriginId;

	World.Advance(2.f);
	TestEqual(TEXT("Ligada, ela não repete o ruído"), World.Noises.Num(), 1);
	TV->Interact(World.Body);
	TestTrue(TEXT("Desligar cala a fonte"), Sources.IsEmpty() && !TV->IsOn());
	TV->Interact(World.Body);
	TestTrue(TEXT("Ligar de novo é outro ruído"), World.Noises.Last().OriginId != First);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
