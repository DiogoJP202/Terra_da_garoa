// Terra da Garoa

#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Encounter/TDGCapturePolicy.h"
#include "Encounter/TDGEncounter.h"
#include "Environment/TDGCheckpoint.h"
#include "Environment/TDGWorldDocument.h"
#include "Environment/TDGWorldItem.h"
#include "HAL/FileManager.h"
#include "Health/TDGHealthComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Persistence/TDGSaveFile.h"
#include "Persistence/TDGSaveGame.h"
#include "Persistence/TDGSaveSubsystem.h"
#include "Persistence/TDGWorldStateSubsystem.h"
#include "Prototype/TDGPrototypeMatch.h"
#include "Tests/TDGInteractionWitness.h"
#include "Tests/TDGScreenSteps.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGSaveTest
{
	/** Um save só deste teste, apagado no fim. */
	struct FScratchSave
	{
		explicit FScratchSave(const TCHAR* Which)
			: Name(FString::Printf(TEXT("Automation%u%s"), FPlatformProcess::GetCurrentProcessId(), Which))
		{
			TDGSaveFile::Delete(Name);
		}

		~FScratchSave() { TDGSaveFile::Delete(Name); }

		FString GetPath(int32 Slot) const { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / TDGSaveFile::GetSlots(Name)[Slot] + TEXT(".sav"); }

		bool Write(float Health) const
		{
			UTDGSaveGame* Save = NewObject<UTDGSaveGame>();
			Save->Player.Health = Health;
			return TDGSaveFile::Write(Name, *Save);
		}

		/** A vida guardada no save que vale. Negativo se nenhum vale. */
		float Read() const
		{
			const TDGSaveFile::FFound Found = TDGSaveFile::Read(Name);
			return Found.Save ? Found.Save->Player.Health : -1.f;
		}

		ETDGSaveStatus GetStatus() const { return TDGSaveFile::Read(Name).Status; }

		void Spoil(int32 Slot, TFunctionRef<void(TArray<uint8>&)> Change) const
		{
			TArray<uint8> Bytes;
			verify(FFileHelper::LoadFileToArray(Bytes, *GetPath(Slot)));
			Change(Bytes);
			verify(FFileHelper::SaveArrayToFile(Bytes, *GetPath(Slot)));
		}

		FString Name;
	};

	template <typename T>
	T& Find(const TCHAR* Id)
	{
		T* Found = TDGCatalog::Find<T>(Id);
		checkf(Found, TEXT("Não existe a ficha %s"), Id);
		return *Found;
	}

	UTDGItemDefinition& Item(const TCHAR* Id) { return Find<UTDGItemDefinition>(Id); }
	UTDGDocumentDefinition& Paper(const TCHAR* Id) { return Find<UTDGDocumentDefinition>(Id); }

	/** Cria um objeto com ID, como se alguém o tivesse posto no mapa pelo editor. */
	template <typename T>
	T& Place(FTDGTestWorld& World, const FGuid& Id, const FVector& Location, TFunctionRef<void(T&)> Prepare = [](T&) {})
	{
		T* Object = World.GetTestWorld()->SpawnActorDeferred<T>(T::StaticClass(), FTransform(Location));
		Object->template FindComponentByClass<UTDGPersistentComponent>()->SetId(Id);
		Prepare(*Object);
		Object->FinishSpawning(FTransform(Location));
		return *Object;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSaveFileTest, "TerraDaGaroa.Save.LastGoodFileSurvives", TDGTestFlags)

bool FTDGSaveFileTest::RunTest(const FString& Parameters)
{
	const TDGSaveTest::FScratchSave File(TEXT("File"));
	TestTrue(TEXT("Antes do primeiro, não há save"), File.GetStatus() == ETDGSaveStatus::Missing);
	TestTrue(TEXT("Grava três vezes"), File.Write(10.f) && File.Write(20.f) && File.Write(30.f));
	TestEqual(TEXT("e vale o último"), File.Read(), 30.f);

	IFileManager& Files = IFileManager::Get();
	if (!TestTrue(TEXT("O anterior fica guardado no outro arquivo"), Files.FileExists(*File.GetPath(0)) && Files.FileExists(*File.GetPath(1))))
	{
		return false;
	}

	// O primeiro arquivo tem o 30, e o segundo ainda tem o 20.
	File.Spoil(0, [](TArray<uint8>& Bytes) { Bytes.Last() ^= 0xFF; });
	TestEqual(TEXT("Com um byte trocado no último, vale o anterior"), File.Read(), 20.f);
	TestTrue(TEXT("e o jogo sabe que perdeu um"), TDGSaveFile::Read(File.Name).bOtherIsDamaged);
	TestTrue(TEXT("Grava no lugar do estragado"), File.Write(40.f) && File.Read() == 40.f);

	File.Spoil(0, [](TArray<uint8>& Bytes) { Bytes.SetNum(Bytes.Num() / 2); });
	TestEqual(TEXT("O anterior não foi tocado, e segura uma gravação cortada no meio"), File.Read(), 20.f);
	File.Spoil(1, [](TArray<uint8>& Bytes) { Bytes = { 1, 2, 3 }; });
	TestTrue(TEXT("Sem nenhum inteiro, avisa em vez de travar"), File.GetStatus() == ETDGSaveStatus::Damaged && File.Read() < 0.f);

	TDGSaveFile::Delete(File.Name);
	TestTrue(TEXT("Recomeça do zero"), File.Write(50.f));
	File.Spoil(0, [](TArray<uint8>& Bytes) { Bytes[4] = 99; }); // A versão vem logo depois da marca.
	TestTrue(TEXT("Um save de uma versão mais nova é reconhecido"), File.GetStatus() == ETDGSaveStatus::TooNew);
	TArray<uint8> Before;
	TArray<uint8> After;
	FFileHelper::LoadFileToArray(Before, *File.GetPath(0));
	TestTrue(TEXT("e o próximo vai para o outro arquivo"), File.Write(60.f) && File.Read() == 60.f && FFileHelper::LoadFileToArray(After, *File.GetPath(0)) && Before == After);

	// Uma pasta no lugar do arquivo impede a gravação, como um disco cheio ou protegido.
	AddExpectedError(TEXT("Não foi possível gravar"), EAutomationExpectedErrorFlags::Contains, 1);
	TDGSaveFile::Delete(File.Name);
	TestTrue(TEXT("Grava um"), File.Write(70.f));
	IFileManager::Get().MakeDirectory(*File.GetPath(1));
	TestFalse(TEXT("Sem poder gravar, avisa"), File.Write(80.f));
	TestEqual(TEXT("e o anterior continua valendo"), File.Read(), 70.f);
	IFileManager::Get().DeleteDirectory(*File.GetPath(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSavePlayerTest, "TerraDaGaroa.Save.PlayerComesBackWhole", TDGTestFlags)

bool FTDGSavePlayerTest::RunTest(const FString& Parameters)
{
	using namespace TDGSaveTest;
	AddExpectedMessage(TEXT("não existe mais"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 4); // Dois itens, e o papel nas duas vezes.
	AddExpectedMessage(TEXT("Não coube tudo"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	UTDGInventoryComponent& Bag = *Body.GetInventory();
	Bag.Add(Item(TEXT("Gauze")), 5);
	Bag.Add(Item(TEXT("Flashlight")), 1);
	Bag.Add(Item(TEXT("KeyArchive")), 1);
	Bag.Move(2, 6);
	Bag.SetEquipped(6, true);
	Body.GetDocuments()->Add(Paper(TEXT("Prototype.Report")));
	Body.GetDocuments()->Add(Paper(TEXT("Prototype.PhotoCode")));
	Body.GetDocuments()->MarkRead(&Paper(TEXT("Prototype.Report")));
	Body.GetHealth()->Damage(35.f);

	FTDGSavedPlayer Saved;
	Saved.Take(Body);
	ATDGCharacter& Other = *World.SpawnPlayer<ATDGPlayerController>(FVector(500, 0, 90));
	Other.GetInventory()->Add(Item(TEXT("KeyOld")), 1);
	Saved.Give(Other);

	TestEqual(TEXT("A vida"), Other.GetHealth()->GetHealth(), 65.f);
	const TArray<FTDGItemStack>& Was = Bag.GetSlots();
	const TArray<FTDGItemStack>& Is = Other.GetInventory()->GetSlots();
	for (int32 Slot = 0; Slot < Was.Num(); ++Slot)
	{
		TestTrue(FString::Printf(TEXT("O espaço %d"), Slot), Is[Slot].Item == Was[Slot].Item && Is[Slot].Quantity == Was[Slot].Quantity && Is[Slot].bEquipped == Was[Slot].bEquipped && Is[Slot].InstanceId == Was[Slot].InstanceId);
	}
	const TArray<FTDGOwnedDocument>& Papers = Other.GetDocuments()->GetDocuments();
	TestTrue(TEXT("Os papéis, na ordem, e quais já foram lidos"), Papers.Num() == 2 && Papers[0].bRead && !Papers[1].bRead && Papers[1].Document == &Paper(TEXT("Prototype.PhotoCode")));

	// Um save que não combina mais com o jogo: nada trava, e o que ainda faz sentido entra.
	FTDGSavedPlayer Old = Saved;
	Old.Items = {
		{ TEXT("Extinct"), 0, 1, false, FGuid::NewGuid() },
		{ TEXT("Gauze"), 1, -4, false, FGuid::NewGuid() },
		{ TEXT("Gauze"), 2, 7, false, FGuid(1, 1, 1, 1) },
		{ TEXT("KeyArchive"), 2, 1, false, FGuid(1, 1, 1, 1) },
		{ TEXT("KeyOld"), 400, 1, true, FGuid() },
	};
	Old.Documents.Insert({ TEXT("Extinct"), true }, 0);
	Old.Documents.Add({ TEXT("Prototype.PhotoCode"), true });
	Old.Give(Other);
	const FTDGInventoryState& State = Other.GetInventory()->GetState();
	TestTrue(TEXT("O inventário faz sentido"), State.IsSound());
	TestEqual(TEXT("Uma pilha maior que o limite se divide"), State.Count(Item(TEXT("Gauze"))), 7);
	TestTrue(TEXT("Dois itens no mesmo espaço viram dois espaços"), State.Count(Item(TEXT("KeyArchive"))) == 1 && State.Count(Item(TEXT("KeyOld"))) == 1);
	TestTrue(TEXT("Uma chave não vira algo de equipar"), !Other.GetInventory()->GetEquipped());
	TestEqual(TEXT("O papel repetido entra uma vez"), Other.GetDocuments()->GetDocuments().Num(), 2);

	Old.Items = { { TEXT("Gauze"), 0, 1000, false, FGuid::NewGuid() } };
	Old.Give(Other);
	TestTrue(TEXT("O que não cabe fica de fora, sem quebrar o resto"), State.IsSound());
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSaveWorldTest, "TerraDaGaroa.Save.WorldRemembersObjects", TDGTestFlags)

bool FTDGSaveWorldTest::RunTest(const FString& Parameters)
{
	using namespace TDGSaveTest;
	TDGExpectMissingInputAssets(*this);
	AddExpectedError(TEXT("têm o mesmo ID"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedMessage(TEXT("que não existe mais neste mapa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	const FGuid OpenId(1, 0, 0, 1), MovingId(1, 0, 0, 2), SpringId(1, 0, 0, 3), ShutId(1, 0, 0, 4), TakenId(1, 0, 0, 5), LeftId(1, 0, 0, 6), PaperId(1, 0, 0, 7);
	struct FPlace
	{
		ATDGOpening& Open;
		ATDGOpening& Moving;
		ATDGOpening& Spring;
		ATDGOpening& Shut;
		ATDGWorldItem& Taken;
		ATDGWorldItem& Left;
		ATDGWorldDocument& Paper;
	};
	const auto Build = [&](FTDGTestWorld& World)
	{
		const auto Gauze = [](ATDGWorldItem& Object) { Object.SetItem(&Item(TEXT("Gauze"))); };
		return FPlace{
			Place<ATDGOpening>(World, OpenId, FVector(1000, 0, 0)),
			Place<ATDGOpening>(World, MovingId, FVector(1000, 500, 0)),
			Place<ATDGOpening>(World, SpringId, FVector(1000, 1000, 0), [](ATDGOpening& Door) { Door.SetSpring(1.f); }),
			Place<ATDGOpening>(World, ShutId, FVector(1000, 1500, 0)),
			Place<ATDGWorldItem>(World, TakenId, FVector(0, 1000, 0), Gauze),
			Place<ATDGWorldItem>(World, LeftId, FVector(0, 1500, 0), Gauze),
			Place<ATDGWorldDocument>(World, PaperId, FVector(0, 2000, 0), [](ATDGWorldDocument& Object) { Object.SetDocument(&Paper(TEXT("Prototype.PhotoCode"))); })
		};
	};

	FTDGMapState Saved;
	{
		FTDGTestWorld World;
		const FPlace Here = Build(World);
		ATDGCharacter* Body = World.SpawnPlayer<ATDGPlayerController>();
		Here.Open.Interact(Body);
		Here.Spring.Interact(Body);
		Here.Taken.Interact(Body);
		Here.Paper.Interact(Body);
		World.Advance(0.7f);
		Here.Moving.Interact(Body);
		World.Advance(0.1f); // A folha ainda está no meio do caminho.
		Place<ATDGOpening>(World, OpenId, FVector(1000, 3000, 0));
		World.GetTestWorld()->SpawnActor<ATDGOpening>(FVector(1000, 3500, 0), FRotator::ZeroRotator);
		UTDGWorldStateSubsystem& State = *World.GetTestWorld()->GetSubsystem<UTDGWorldStateSubsystem>();
		TestEqual(TEXT("O repetido e o que não tem ID ficam de fora"), State.Num(), 7);
		Saved = State.Capture();
	}

	FTDGTestWorld World;
	const FPlace Here = Build(World);
	UTDGInteractionWitness* Witness = NewObject<UTDGInteractionWitness>();
	Witness->Watch(Here.Open);
	int32 Noises = 0;
	World.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>()->OnNoise.AddLambda([&Noises](const FTDGNoise&) { ++Noises; });
	Saved.Objects.Add(FGuid(9, 9, 9, 9));
	World.GetTestWorld()->GetSubsystem<UTDGWorldStateSubsystem>()->Apply(Saved);

	const auto GetSwing = [](const ATDGOpening& Door) { return FMath::Abs(Door.GetMesh()->GetComponentRotation().Yaw); };
	TestTrue(TEXT("A porta aberta volta aberta, na hora"), Here.Open.GetPortal()->IsOpen() && GetSwing(Here.Open) > 80.0 && Here.Open.CanInteract());
	TestTrue(TEXT("a que estava no meio do caminho já chegou"), Here.Moving.GetPortal()->IsOpen() && Here.Moving.CanInteract());
	TestTrue(TEXT("e a fechada continua fechada"), !Here.Shut.GetPortal()->IsOpen() && GetSwing(Here.Shut) < 1.0);
	TestTrue(TEXT("O que foi pego não volta"), Here.Taken.IsTaken() && Here.Taken.IsHidden() && !Here.Taken.CanInteract() && !Here.Taken.GetActorEnableCollision());
	TestTrue(TEXT("nem o papel"), Here.Paper.IsTaken() && Here.Paper.IsHidden());
	TestTrue(TEXT("e o que ficou continua lá"), !Here.Left.IsTaken() && !Here.Left.IsHidden());
	TestEqual(TEXT("Carregar não faz ruído"), Noises, 0);
	TestEqual(TEXT("nem avisa o Blueprint como se fosse agora"), Witness->Told.Num(), 0);

	World.Advance(3.f);
	TestFalse(TEXT("A porta com mola volta a contar e se fecha"), Here.Spring.GetPortal()->IsOpen());
	TestTrue(TEXT("e a comum fica como está"), Here.Open.GetPortal()->IsOpen());
	World.ForwardErrorMessages(this);
	return true;
}

namespace TDGSaveTest
{
	/** O caminho inteiro, em um mapa de verdade: registrar, perder tudo, voltar, continuar do disco, morrer e recomeçar. */
	struct FRecordScene : FTDGScreenSteps
	{
		/** Na recepção. Na rua a criatura não entra, e nada ali a faria caçar. */
		static inline const FVector ClockPlace = FVector(200.0, 250.0, 0.0);
		static inline const FTransform ReturnPoint = FTransform(FRotator(0.0, 90.0, 0.0), FVector(120.0, 0.0, 0.0));
		static inline const FVector Back = ClockPlace + ReturnPoint.GetLocation();

		ATDGCheckpoint* Clock = nullptr;
		FString File;

		UTDGSaveSubsystem& Saves() const { return *UTDGSaveSubsystem::Find(*Stage.World); }
		int32 Count(const TCHAR* Id) const { return Body().GetInventory()->GetState().Count(Item(Id)); }

		/** O relógio e o encontro só existem neste teste. O mapa da criatura tem uma partida própria no lugar deles. */
		void Prepare()
		{
			TActorIterator<ATDGPrototypeMatch>(Stage.World)->Destroy();
			Stage.Creature->SetActorLocation(FVector(1050, 650, 90), false, nullptr, ETeleportType::TeleportPhysics);
			Clock = Stage.World->SpawnActor<ATDGCheckpoint>(ClockPlace, FRotator::ZeroRotator);
			Clock->Setup(TEXT("Test"), ReturnPoint);
			Stage.World->SpawnActor<ATDGEncounter>();
		}

		void CheckRecord(FAutomationTestBase& Test, const TCHAR* When)
		{
			Test.TestEqual(FString::Printf(TEXT("%s: a vida"), When), Body().GetHealth()->GetHealth(), 70.f);
			Test.TestTrue(FString::Printf(TEXT("%s: os itens de antes, sem os de depois"), When), Count(TEXT("Gauze")) == 2 && Count(TEXT("KeyArchive")) == 0);
			Test.TestTrue(FString::Printf(TEXT("%s: o papel já lido"), When), Body().GetDocuments()->IsRead(&Paper(TEXT("Prototype.PhotoCode"))));
			Test.TestEqual(FString::Printf(TEXT("%s: a história"), When), Saves().GetProgress(TEXT("Lamp")), 2);
			Test.TestTrue(FString::Printf(TEXT("%s: de pé no ponto de volta"), When), FVector::Dist2D(Body().GetActorLocation(), Back) < 5.0 && FMath::Abs(Body().GetActorRotation().Yaw - 90.0) < 1.0);
			Test.TestTrue(FString::Printf(TEXT("%s: livre para agir"), When), !Body().GetHealth()->IsIncapacitated() && !Interface().IsBlocked() && !Stage.World->IsPaused());
		}

		virtual void Start(FAutomationTestBase& Test) override
		{
			Test.AddExpectedError(TEXT("Não foi possível gravar"), EAutomationExpectedErrorFlags::Contains, 1);
			Test.AddExpectedMessage(TEXT("Não há onde ficar de pé"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
			File = Saves().GetFileName();
			Prepare();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("Uma partida começa sem registro"), Saves().HasRecord());
				Body().GetInventory()->Add(Item(TEXT("Gauze")), 2);
				Body().GetDocuments()->Add(Paper(TEXT("Prototype.PhotoCode")));
				Body().GetDocuments()->MarkRead(&Paper(TEXT("Prototype.PhotoCode")));
				Body().GetHealth()->Damage(30.f);
				Saves().SetProgress(TEXT("Lamp"), 2);
				Test.TestTrue(TEXT("Bater o ponto registra"), Clock->Interact(&Body()).bDone && Saves().HasRecord());
				Test.TestTrue(TEXT("e está no disco"), Saves().FindSave().Status == ETDGSaveStatus::Ready);

				// Depois do registro, tudo muda.
				Body().GetInventory()->Add(Item(TEXT("KeyArchive")), 1);
				Body().GetInventory()->Discard(0);
				Body().GetHealth()->Damage(50.f);
				Saves().SetProgress(TEXT("Lamp"), 3);
				ExpectNewWorld();
				Saves().ReturnToRecord();
				Test.TestFalse(TEXT("De saída, não registra mais"), Clock->Interact(&Body()).bDone);
			}, 0.2f);
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test) { CheckRecord(Test, TEXT("Ao voltar")); Hands.HoldOnly(*Stage.Player, { EKeys::W }); });
			Until(TEXT("andar depois de voltar"), [this]() { return Speed() > 100.0; });
			Then([this](FAutomationTestBase&)
			{
				Hands.HoldOnly(*Stage.Player, {});
				Body().GetInventory()->Discard(0);
				ExpectNewWorld();
				Saves().Continue();
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test) { CheckRecord(Test, TEXT("Ao continuar do disco")); Prepare(); });

			// Quando não dá para registrar, o registro anterior continua valendo.
			Then([this](FAutomationTestBase& Test)
			{
				Body().GetInventory()->Add(Item(TEXT("KeyArchive")), 1);
				Stage.World->GetSubsystem<UTDGWorldStateSubsystem>()->BlockSaving(*Clock, FText::FromString(TEXT("Agora não")));
				Test.TestEqual(TEXT("Com alguém impedindo, diz por quê"), Clock->Interact(&Body()).Message.ToString(), FString(TEXT("Agora não")));
				Stage.World->GetSubsystem<UTDGWorldStateSubsystem>()->AllowSaving(*Clock);

				AActor* Box = Stage.World->SpawnActor<AActor>();
				UBoxComponent* Shape = NewObject<UBoxComponent>(Box);
				Shape->SetBoxExtent(FVector(30.0));
				Shape->SetCollisionProfileName(TEXT("BlockAll"));
				Box->SetRootComponent(Shape);
				Shape->RegisterComponent();
				Box->SetActorLocation(Back + FVector(0.0, 0.0, 90.0));
				Test.TestFalse(TEXT("Com algo no ponto de volta, recusa"), Clock->Interact(&Body()).bDone);
				Box->Destroy();

				IFileManager& Disk = IFileManager::Get();
				const FString Other = FPaths::ProjectSavedDir() / TEXT("SaveGames") / TDGSaveFile::GetSlots(File)[1] + TEXT(".sav");
				Disk.MakeDirectory(*Other);
				Test.TestFalse(TEXT("Sem poder gravar, recusa"), Clock->Interact(&Body()).bDone);
				Disk.DeleteDirectory(*Other);
				Test.TestEqual(TEXT("e o do disco é o de antes"), Saves().FindSave().Save->Player.Items.Num(), 1);
			});

			// Com a criatura atrás, também não.
			Then([this](FAutomationTestBase&)
			{
				Stage.Creature->SetActorLocation(Body().GetActorLocation() + FVector(64.0, 0.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
			});
			Until(TEXT("ela caçar"), [this]() { return Stage.Mind->GetState() == ETDGEnemyState::Hunt || Stage.Mind->GetState() == ETDGEnemyState::Attack; });
			Then([this](FAutomationTestBase& Test)
			{
				const FTDGInteractionResult Result = Clock->Interact(&Body());
				Test.TestTrue(TEXT("Caçado, ninguém registra"), !Result.bDone && Result.Message.ToString().Contains(TEXT("atrás de você")));
				Body().GetHealth()->Restore(10.f); // O próximo agarrão mata.
				ExpectNewWorld();
			});
			Until(TEXT("ser pego"), [this]()
			{
				Body().SetActorLocation(Stage.Creature->GetActorLocation() + Stage.Creature->GetActorForwardVector() * 64.0, false, nullptr, ETeleportType::TeleportPhysics);
				return Body().GetHealth()->IsDead();
			}, 15.f);
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("Morto, ninguém registra"), Clock->Interact(&Body()).bDone); });
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				CheckRecord(Test, TEXT("Depois de morrer"));
				ExpectNewWorld();
				Saves().StartOver();
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Começar de novo não traz nada"), Body().GetHealth()->GetHealth() == 100.f && Count(TEXT("Gauze")) == 0 && Body().GetDocuments()->GetDocuments().IsEmpty() && Saves().GetProgress(TEXT("Lamp")) == 0);
				Test.TestTrue(TEXT("nem apaga o que está no disco"), !Saves().HasRecord() && Saves().FindSave().Status == ETDGSaveStatus::Ready);

				// Outro mapa: o jogador leva o que tem, e o que registrou aqui não vale para lá.
				Body().GetInventory()->Add(Item(TEXT("KeyOld")), 1);
				ExpectNewWorld();
				Saves().Travel(TDGPhoneMapPackage, NAME_None);
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestEqual(TEXT("Chegou ao outro mapa"), UTDGSaveSubsystem::GetMapName(*Stage.World), FString(TDGPhoneMapPackage));
				Test.TestEqual(TEXT("com o que tinha"), Count(TEXT("KeyOld")), 1);
				ExpectNewWorld();
				Saves().ReturnToRecord();
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Sem registro nesta partida, morrer lá volta ao começo dela"), UTDGSaveSubsystem::GetMapName(*Stage.World) == TDGCreatureMapPackage && Count(TEXT("KeyOld")) == 0);
				TDGSaveFile::Delete(File);
			});
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGRecordTest, "TerraDaGaroa.Save.RecordAndReturn", TDGTestFlags)

bool FTDGRecordTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGSaveTest::FRecordScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
