// Terra da Garoa

#include "Camera/TDGCameraDirectorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Environment/TDGWorldDocument.h"
#include "Interaction/TDGInteractionChannel.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeDoor.h"
#include "Prototype/TDGPrototypeSwitch.h"
#include "Targeting/TDGTargetRules.h"
#include "Tests/TDGInteractionWitness.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGInteractionTest
{
	/**
	 * Os objetos do protótipo recebem malha no Blueprint. No teste ela vem da engine, antes de o
	 * objeto entrar no mundo: um jogador parado não percebe a malha que aparece depois ao lado dele.
	 */
	template <typename T>
	T* SpawnObject(FTDGTestWorld& World, const FVector& Location)
	{
		const FTransform Place(Location);
		T* Object = World.GetTestWorld()->SpawnActorDeferred<T>(T::StaticClass(), Place);
		Object->GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Object->FinishSpawning(Place);
		return Object;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionScoreTest, "TerraDaGaroa.Interaction.Score", TDGTestFlags)

bool FTDGInteractionScoreTest::RunTest(const FString& Parameters)
{
	const auto Score = [](const FVector& Target)
	{
		return TDGTargetRules::Score(FVector::ZeroVector, FVector::ForwardVector, Target, 150.f, 65.f);
	};

	TestTrue(TEXT("Alvo à frente é selecionável"), Score(FVector(100, 0, 0)) > 0.f);
	TestEqual(TEXT("Alvo longe demais não é"), Score(FVector(151, 0, 0)), TDGTargetRules::NotSelectable);
	TestEqual(TEXT("Alvo atrás do personagem não é"), Score(FVector(-50, 0, 0)), TDGTargetRules::NotSelectable);
	TestTrue(TEXT("À mesma distância vence o que está à frente"), Score(FVector(100, 0, 0)) > Score(FVector(80, 60, 0)));
	TestTrue(TEXT("Na mesma direção vence o mais próximo"), Score(FVector(60, 0, 0)) > Score(FVector(120, 0, 0)));
	TestEqual(TEXT("A altura do objeto não muda a nota"), Score(FVector(100, 0, 80)), Score(FVector(100, 0, 0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDoorInEverySetupTest, "TerraDaGaroa.Interaction.SameDoorInEverySetup", TDGTestFlags)

bool FTDGDoorInEverySetupTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));

		FTDGTestWorld World;
		ATDGPrototypeDoor* Door = TDGInteractionTest::SpawnObject<ATDGPrototypeDoor>(World, FVector(130, 0, 60));
		ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
		CastChecked<ATDGPrototypeController>(Character->GetController())->SetSetup(Setup);
		World.Advance(0.3f);

		// Nada aqui depende da opção: o teste é o mesmo para as duas.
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionChannelTest, "TerraDaGaroa.Interaction.ProfilesAnswerLikeSight", TDGTestFlags)

bool FTDGInteractionChannelTest::RunTest(const FString& Parameters)
{
	const UCollisionProfile& Profiles = *UCollisionProfile::Get();
	TestEqual(TEXT("O canal tem nome"), Profiles.ReturnChannelNameFromContainerIndex(TDGInteractionChannel), FName(TEXT("TDGInteraction")));
	for (int32 Index = 0; Index < Profiles.GetNumOfProfiles(); ++Index)
	{
		const FCollisionResponseTemplate& Profile = *Profiles.GetProfileByIndex(Index);
		TestEqual(FString::Printf(TEXT("O perfil %s responde ao traçado de interação como ao de visão"), *Profile.Name.ToString()),
			Profile.ResponseToChannels.GetResponse(TDGInteractionChannel), Profile.ResponseToChannels.GetResponse(ECC_Visibility));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionChoiceTest, "TerraDaGaroa.Interaction.OneSteadyChoice", TDGTestFlags)

bool FTDGInteractionChoiceTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
	{
		const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Setup));
		FTDGTestWorld World;
		const AActor* Left = TDGInteractionTest::SpawnObject<ATDGPrototypeSwitch>(World, FVector(110, -45, 90));
		const AActor* Right = TDGInteractionTest::SpawnObject<ATDGPrototypeSwitch>(World, FVector(110, 45, 90));
		for (const AActor* Object : { Left, Right })
		{
			Object->FindComponentByClass<UStaticMeshComponent>()->SetWorldScale3D(FVector(0.2));
		}
		ATDGCharacter& Body = *World.SpawnPlayer<ATDGPrototypeController>();
		CastChecked<ATDGPrototypeController>(Body.GetController())->SetSetup(Setup);
		World.Advance(0.3f);

		// Os dois disputam: o corpo balança um pouco para cada lado, e só a nota trocaria a cada vez.
		const AActor* First = Body.GetInteraction()->GetFocus();
		int32 Changes = 0;
		int32 RawChanges = 0;
		const AActor* RawBest = First;
		Body.GetInteraction()->OnFocusChanged.AddLambda([&Changes]() { ++Changes; });
		for (int32 Time = 0; Time < 10; ++Time)
		{
			Body.SetActorRotation(FRotator(0.0, Time % 2 ? 4.0 : -4.0, 0.0));
			World.Advance(0.15f);
			const auto Score = [&Body](const AActor& Object) { return TDGTargetRules::Score(Body.GetActorLocation(), Body.GetActorForwardVector(), Object.GetActorLocation(), 150.f, 65.f); };
			const AActor* Best = Score(*Left) > Score(*Right) ? Left : Right;
			RawChanges += Best != RawBest ? 1 : 0;
			RawBest = Best;
		}
		TestTrue(Name + TEXT(": pela nota, os dois se alternariam"), RawChanges >= 8);
		TestEqual(Name + TEXT(": o destaque fica parado"), Changes, 0);

		Body.SetActorRotation(FRotator(0.0, First == Left ? 35.0 : -35.0, 0.0));
		World.Advance(0.15f);
		TestTrue(Name + TEXT(": de frente para o outro, ele troca"), Body.GetInteraction()->GetFocus() == (First == Left ? Right : Left));
		World.ForwardErrorMessages(this);
	}

	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPrototypeController>();
	const auto Focus = [&World, &Body]()
	{
		World.Advance(0.3f);
		return Body.GetInteraction()->GetFocus();
	};
	AActor* Cabinet = TDGInteractionTest::SpawnObject<ATDGPrototypeSwitch>(World, FVector(110, 0, 50));
	TestTrue(TEXT("Sozinho, o móvel é escolhido"), Focus() == Cabinet);

	// O papel está sobre o móvel, mais longe do peito do que a frente dele.
	ATDGWorldDocument* Paper = World.GetTestWorld()->SpawnActorDeferred<ATDGWorldDocument>(ATDGWorldDocument::StaticClass(), FTransform(FVector(125, 0, 104)));
	Paper->SetDocument(NewObject<UTDGDocumentDefinition>());
	Paper->GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Paper->GetMesh()->SetWorldScale3D(FVector(0.2, 0.2, 0.05));
	Paper->FinishSpawning(FTransform(FVector(125, 0, 104)));
	TestTrue(TEXT("O papel vence o móvel, mesmo com o móvel já destacado"), Focus() == Paper);
	Paper->Destroy();

	Cabinet->SetActorLocation(FVector(100, 0, 90 + 200));
	TestNull(TEXT("O que está um andar acima não é alvo, nem por um vão"), Focus());
	Cabinet->SetActorLocation(FVector(100, 0, 90 + 110));
	TestTrue(TEXT("O que está no alto de um armário é"), Focus() == Cabinet);
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInteractionEventsTest, "TerraDaGaroa.Interaction.EventsForBlueprint", TDGTestFlags)

bool FTDGInteractionEventsTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	ATDGTestInteractable* Object = TDGInteractionTest::SpawnObject<ATDGTestInteractable>(World, FVector(110, 0, 90));
	UTDGInteractionWitness* Witness = NewObject<UTDGInteractionWitness>(Object);
	Witness->Watch(*Object);
	const auto Told = [Witness]()
	{
		const FString Text = FString::Join(Witness->Told, TEXT(", "));
		Witness->Told.Reset();
		return Text;
	};

	World.Advance(0.3f);
	TestEqual(TEXT("Entrar em foco"), Told(), FString(TEXT("foco")));
	TestTrue(TEXT("A interação acontece"), Body.GetInteraction()->TryInteract());
	TestEqual(TEXT("Uma interação avisa o começo, o novo estado e o fim, nesta ordem"), Told(), FString(TEXT("começo, estado On, fim")));

	Object->bRefuses = true;
	const FTDGInteractionResult Refused = Object->Interact(&Body);
	TestFalse(TEXT("O objeto pode recusar"), Refused.bDone);
	TestEqual(TEXT("E o motivo chega ao Blueprint"), Told(), FString(TEXT("começo, recusa Não")));

	// Um Blueprint que usa o objeto de novo, dentro do aviso, não pode agir duas vezes.
	Object->bRefuses = false;
	Object->Times = 0;
	Witness->bInsists = true;
	Object->Interact(&Body);
	TestEqual(TEXT("Uma interação por vez"), Object->Times, 1);
	Witness->bInsists = false;
	Told();

	const auto Use = [&Body](FName ItemId)
	{
		const TOptional<FTDGInteractionResult> Answer = Body.GetInteraction()->TryUseItem(ItemId);
		return FString(!Answer ? TEXT("nada") : Answer->bDone ? TEXT("serve") : TEXT("não serve"));
	};
	TestEqual(TEXT("Um item estranho não tem resposta"), Use(TEXT("Spoon")), FString(TEXT("nada")));
	TestEqual(TEXT("E não há aviso"), Told(), FString());
	TestEqual(TEXT("O item certo funciona"), Use(TEXT("Key")), FString(TEXT("serve")));
	TestEqual(TEXT("E avisa qual foi"), Told(), FString(TEXT("item Key sim")));
	TestEqual(TEXT("O errado é recusado"), Use(TEXT("WrongKey")), FString(TEXT("não serve")));
	TestEqual(TEXT("E também avisa"), Told(), FString(TEXT("item WrongKey não")));

	Object->bClosed = true;
	Object->Times = 0;
	TestFalse(TEXT("Quem não aceita interação não é usado nem por chamada direta"), Object->Interact(&Body).bDone);
	TestFalse(TEXT("Nem recebe item"), Object->UseItem(&Body, TEXT("Key")).IsSet());
	TestEqual(TEXT("Nada aconteceu"), Object->Times, 0);
	World.Advance(0.3f);
	TestEqual(TEXT("E perde o foco"), Told(), FString(TEXT("sem foco")));
	World.ForwardErrorMessages(this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
