// Terra da Garoa

#include "Camera/TDGCameraDirectorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Interaction/TDGInteractionRules.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeDoor.h"
#include "Prototype/TDGPrototypeSwitch.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGInteractionTest
{
	/** Os objetos do protótipo recebem malha no Blueprint. No teste ela vem da engine. */
	template <typename T>
	T* SpawnObject(FTDGTestWorld& World, const FVector& Location)
	{
		T* Object = World.GetTestWorld()->SpawnActor<T>(Location, FRotator::ZeroRotator);
		Object->GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		return Object;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionScoreTest, "TerraDaGaroa.Interaction.Score", TDGTestFlags)

bool FTDGInteractionScoreTest::RunTest(const FString& Parameters)
{
	const auto Score = [](const FVector& Target)
	{
		return TDGInteractionRules::Score(FVector::ZeroVector, FVector::ForwardVector, Target, 150.f, 65.f);
	};

	TestTrue(TEXT("Alvo à frente é selecionável"), Score(FVector(100, 0, 0)) > 0.f);
	TestEqual(TEXT("Alvo longe demais não é"), Score(FVector(151, 0, 0)), TDGInteractionRules::NotSelectable);
	TestEqual(TEXT("Alvo atrás do personagem não é"), Score(FVector(-50, 0, 0)), TDGInteractionRules::NotSelectable);
	TestTrue(TEXT("À mesma distância vence o que está à frente"), Score(FVector(100, 0, 0)) > Score(FVector(80, 60, 0)));
	TestTrue(TEXT("Na mesma direção vence o mais próximo"), Score(FVector(60, 0, 0)) > Score(FVector(120, 0, 0)));
	TestEqual(TEXT("A altura do objeto não muda a nota"), Score(FVector(100, 0, 80)), Score(FVector(100, 0, 0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDoorInEverySetupTest, "TerraDaGaroa.Interaction.SameDoorInEverySetup", TDGTestFlags)

bool FTDGDoorInEverySetupTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B, ETDGPrototypeSetup::C })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));

		FTDGTestWorld World;
		ATDGPrototypeDoor* Door = TDGInteractionTest::SpawnObject<ATDGPrototypeDoor>(World, FVector(130, 0, 60));
		ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
		CastChecked<ATDGPrototypeController>(Character->GetController())->SetSetup(Setup);
		World.Advance(0.3f);

		// Nada aqui depende da opção: o teste é o mesmo para as três.
		TestTrue(Name + TEXT(": a porta à frente é selecionada"), Character->GetInteraction()->GetFocus() == Door);
		TestTrue(Name + TEXT(": a interação acontece"), Character->GetInteraction()->TryInteract());
		TestTrue(Name + TEXT(": a porta abre"), Door->IsOpen());
		TestNull(Name + TEXT(": porta aberta deixa de ser alvo"), Character->GetInteraction()->GetFocus());

		Character->SetActorLocation(FVector(-600, 0, 90));
		World.Advance(1.5f);
		TestFalse(Name + TEXT(": a porta fecha quando o jogador se afasta"), Door->IsOpen());
		TestTrue(Name + TEXT(": depois de fechada pode ser aberta de novo"), Door->CanInteract());

		World.ForwardErrorMessages(this);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionWallTest, "TerraDaGaroa.Interaction.WallBlocksSelection", TDGTestFlags)

bool FTDGInteractionWallTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	ATDGPrototypeSwitch* Switch = TDGInteractionTest::SpawnObject<ATDGPrototypeSwitch>(World, FVector(130, 0, 90));
	const ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
	World.Advance(0.3f);
	TestTrue(TEXT("Sem parede, o interruptor é selecionado"), Character->GetInteraction()->GetFocus() == Switch);

	AActor* Wall = World.SpawnBlock(FVector(60, 0, 100), FVector(5, 200, 100));
	World.Advance(0.3f);
	TestNull(TEXT("Com uma parede no meio, não é"), Character->GetInteraction()->GetFocus());
	TestFalse(TEXT("E a interação não acontece"), Character->GetInteraction()->TryInteract());

	Wall->Destroy();
	World.Advance(0.3f);
	const bool bWasOn = Switch->IsOn();
	TestTrue(TEXT("Sem a parede volta a funcionar"), Character->GetInteraction()->TryInteract());
	TestNotEqual(TEXT("O interruptor muda de estado"), Switch->IsOn(), bWasOn);

	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
