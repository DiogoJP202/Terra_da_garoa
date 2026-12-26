// Terra da Garoa

#include "AssetCompilingManager.h"
#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Environment/TDGDrawer.h"
#include "Environment/TDGLockComponent.h"
#include "Environment/TDGWorldItem.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGFoundationScene.h"
#include "Tests/TDGInteractionWitness.h"
#include "UI/TDGCodeLockScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPuzzleTest
{
	template <typename T>
	T& Add(AActor& Owner)
	{
		T* Component = NewObject<T>(&Owner);
		Component->RegisterComponent();
		return *Component;
	}

	template <typename T>
	T& Card(const TCHAR* Id) { return FTDGFoundationScene::Card<T>(Id); }

	UTDGItemDefinition& Item(const TCHAR* Id) { return Card<UTDGItemDefinition>(Id); }

	/** O que uma parte guardaria em um save. */
	FTDGObjectState Save(const ITDGPersistent& Part)
	{
		FTDGObjectState State;
		Part.SaveState(State);
		return State;
	}

	/** Um arquivo de aço de verdade, com um pacote de gaze na gaveta. A frente dele olha para +X. */
	struct FFilledDrawer
	{
		ATDGDrawer* Drawer = nullptr;
		ATDGWorldItem* Gauze = nullptr;

		FFilledDrawer(FTDGTestWorld& World, const FVector& Place)
		{
			UClass* Class = LoadClass<ATDGDrawer>(nullptr, TEXT("/Game/TDG/Prototypes/Foundation/BP_FilingCabinet.BP_FilingCabinet_C"));
			UTDGItemDefinition& Bandage = Item(TEXT("Gauze"));
#if WITH_EDITOR
			FAssetCompilingManager::Get().FinishAllCompilation(); // O editor prepara as malhas em segundo plano, e até lá elas não têm colisão.
#endif
			const FTransform Inside(Place + FVector(10, 0, 122));
			Gauze = World.GetTestWorld()->SpawnActorDeferred<ATDGWorldItem>(ATDGWorldItem::StaticClass(), Inside);
			Gauze->SetItem(&Bandage);
			Gauze->FinishSpawning(Inside);
			Drawer = World.GetTestWorld()->SpawnActorDeferred<ATDGDrawer>(Class, FTransform(Place));
			Drawer->SetContents({ Gauze });
			Drawer->FinishSpawning(FTransform(Place));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPuzzleSolveTest, "TerraDaGaroa.Puzzles.ConsequencesHappenOnce", TDGTestFlags)

bool FTDGPuzzleSolveTest::RunTest(const FString& Parameters)
{
	using namespace TDGPuzzleTest;
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer();
	AActor& Box = *World.SpawnBlock(FVector(300, 0, 50), FVector(20));
	AActor& Door = *World.SpawnBlock(FVector(300, 300, 50), FVector(20));
	UTDGLockComponent& BoxLock = Add<UTDGLockComponent>(Box);
	UTDGLockComponent& DoorLock = Add<UTDGLockComponent>(Door);
	BoxLock.Setup(ETDGLockState::Locked);
	DoorLock.Setup(ETDGLockState::Blocked);
	ATDGWorldItem& Fuse = *World.GetTestWorld()->SpawnActor<ATDGWorldItem>(FVector(0, 300, 50), FRotator::ZeroRotator);
	Fuse.SetItem(&Item(TEXT("KeyOld")));

	FTDGPuzzleCondition Light;
	Light.Owned = &Item(TEXT("Flashlight"));
	Light.Missing = FText::FromString(TEXT("Está escuro demais."));
	FTDGPuzzleCondition Power;
	Power.Object = &Fuse;
	Power.Name = TDGState::Taken;
	UTDGDocumentDefinition& Clue = Card<UTDGDocumentDefinition>(TEXT("Prototype.PhotoCode"));
	UTDGPuzzleComponent& Puzzle = Add<UTDGPuzzleComponent>(Box);
	Puzzle.Setup(TEXT("Test"), TEXT("Fuse-7"), { Light, Power }, { &Door }, &Clue);
	UTDGInteractionWitness& Witness = *NewObject<UTDGInteractionWitness>();
	Witness.Watch(Puzzle);

	FText WhyNot;
	TestTrue(TEXT("Falta algo, e ele diz o quê"), Puzzle.GetState(&Body) == ETDGPuzzleState::Inactive && !Puzzle.CanTry(&Body, WhyNot) && WhyNot.ToString() == TEXT("Está escuro demais."));
	TestFalse(TEXT("A resposta certa ainda não vale"), Puzzle.Submit(TEXT("Fuse-7"), &Body).bDone);
	Body.GetInventory()->Add(Item(TEXT("Flashlight")), 1);
	TestTrue(TEXT("Falta mexer em um objeto"), !Puzzle.CanTry(&Body, WhyNot) && !WhyNot.IsEmpty());
	Fuse.Interact(&Body);
	TestTrue(TEXT("Agora dá para tentar"), Puzzle.GetState(&Body) == ETDGPuzzleState::Available && Witness.Told.IsEmpty());

	const FTDGInteractionResult Wrong = Puzzle.Submit(TEXT("Fuse-8"), &Body);
	TestTrue(TEXT("Errar tem resposta e não solta nada"), !Wrong.bDone && !Wrong.Message.IsEmpty() && !BoxLock.IsFree() && !DoorLock.IsFree());
	TestTrue(TEXT("Alguém já mexeu nele"), Puzzle.GetState(&Body) == ETDGPuzzleState::InProgress && Puzzle.GetLastGiven() == TEXT("Fuse-8"));
	const FTDGObjectState Halfway = Save(Puzzle);

	Puzzle.SetEnabled(false);
	TestTrue(TEXT("Fora de uso, nem a certa resolve"), Puzzle.GetState(&Body) == ETDGPuzzleState::Disabled && !Puzzle.Submit(TEXT("Fuse-7"), &Body).bDone);
	Puzzle.SetEnabled(true);

	TestTrue(TEXT("Acertar resolve, com maiúscula ou sem"), Puzzle.Submit(TEXT("fuse-7"), &Body).bDone && Puzzle.GetState(&Body) == ETDGPuzzleState::Solved);
	TestTrue(TEXT("Solta o próprio objeto e o outro"), BoxLock.IsFree() && DoorLock.IsFree());
	TestTrue(TEXT("e entrega a pista"), Body.GetDocuments()->Has(&Clue));
	BoxLock.Setup(ETDGLockState::Locked);
	TestFalse(TEXT("De novo, não acontece nada"), Puzzle.Submit(TEXT("Fuse-7"), &Body).bDone || BoxLock.IsFree());
	Puzzle.SetEnabled(false);
	TestTrue(TEXT("Resolvido é para sempre"), Puzzle.GetState(&Body) == ETDGPuzzleState::Solved);
	TestEqual(TEXT("Cada aviso veio uma vez"), Witness.Told, TArray<FString>{ TEXT("errou Fuse-8"), TEXT("resolvido agora") });

	// O mesmo puzzle, ao carregar um save.
	AActor& Copy = *World.SpawnBlock(FVector(300, 600, 50), FVector(20));
	UTDGLockComponent& CopyLock = Add<UTDGLockComponent>(Copy);
	CopyLock.Setup(ETDGLockState::Locked);
	UTDGPuzzleComponent& Loaded = Add<UTDGPuzzleComponent>(Copy);
	Loaded.Setup(TEXT("Test"), TEXT("Fuse-7"), {}, {}, nullptr);
	Witness.Told.Reset();
	Witness.Watch(Loaded);
	Loaded.LoadState(Halfway);
	TestTrue(TEXT("Tentado e não resolvido continua assim"), Loaded.GetState(&Body) == ETDGPuzzleState::InProgress && !CopyLock.IsFree() && Witness.Told.IsEmpty());
	Loaded.LoadState(Save(Puzzle));
	TestTrue(TEXT("Resolvido volta resolvido, com tudo solto"), Loaded.GetState(&Body) == ETDGPuzzleState::Solved && CopyLock.IsFree());
	TestEqual(TEXT("e a cena sabe que não foi agora"), Witness.Told, TArray<FString>{ TEXT("já resolvido") });
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGLockTest, "TerraDaGaroa.Environment.LockSaysWhyItHolds", TDGTestFlags)

bool FTDGLockTest::RunTest(const FString& Parameters)
{
	using namespace TDGPuzzleTest;
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer(FVector(-100, 0, 90));
	UTDGInventoryComponent& Bag = *Body.GetInventory();
	UTDGLockComponent& Lock = Add<UTDGLockComponent>(*World.SpawnBlock(FVector(0, 0, 100), FVector(5, 45, 100)));
	TArray<ETDGNoiseKind> Heard;
	World.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>()->OnNoise.AddLambda([&Heard](const FTDGNoise& Noise) { Heard.Add(Noise.Kind); });
	const auto Says = [&Body, &Lock](const TCHAR* Text, bool bOpens)
	{
		const FTDGInteractionResult Result = Lock.Try(Body);
		return Result.bDone == bOpens && Result.Message.ToString() == Text && Lock.IsFree() == bOpens;
	};

	Lock.Setup(ETDGLockState::Locked, &Item(TEXT("KeyArchive")));
	Bag.Add(Item(TEXT("KeyOld")), 1);
	Bag.Add(Item(TEXT("Gauze")), 1);
	TestTrue(TEXT("Sem a chave"), Says(TEXT("A porta está trancada."), false));
	const TOptional<FTDGInteractionResult> Wrong = Lock.UseItem(Body, TEXT("KeyOld"));
	TestTrue(TEXT("Com a chave errada"), Wrong && !Wrong->bDone && Wrong->Message.ToString() == TEXT("Essa chave não serve aqui.") && !Lock.IsFree());
	TestFalse(TEXT("Gaze não é assunto de fechadura"), Lock.UseItem(Body, TEXT("Gauze")).IsSet());
	Bag.Add(Item(TEXT("KeyArchive")), 1);
	TestTrue(TEXT("Com a certa na bolsa, a mão já a usa"), Says(TEXT("Você destrancou a porta."), true));
	TestTrue(TEXT("e ela continua com quem abriu"), Bag.Has(Item(TEXT("KeyArchive"))));
	TestTrue(TEXT("Livre, não diz mais nada"), Says(TEXT(""), true) && !Lock.UseItem(Body, TEXT("KeyOld")).IsSet());
	TestTrue(TEXT("Forçar e girar a chave fazem ruído"), Heard == TArray<ETDGNoiseKind>{ ETDGNoiseKind::LockRattle, ETDGNoiseKind::LockRattle, ETDGNoiseKind::LockTurn });

	Lock.Setup(ETDGLockState::Locked, &Item(TEXT("KeyArchive")), true);
	const TOptional<FTDGInteractionResult> Right = Lock.UseItem(Body, TEXT("KeyArchive"));
	TestTrue(TEXT("Uma chave de uso único some, e só ela"), Right && Right->bDone && Lock.IsFree() && !Bag.Has(Item(TEXT("KeyArchive"))) && Bag.Has(Item(TEXT("KeyOld"))));

	Lock.Setup(ETDGLockState::Bolted);
	Body.SetActorLocation(FVector(100, 0, 90));
	TestTrue(TEXT("Do lado sem trinco"), Says(TEXT("Está fechada por dentro."), false));
	Body.SetActorLocation(FVector(-100, 0, 90));
	TestTrue(TEXT("Do lado do trinco"), Says(TEXT("Você puxou o trinco."), true));

	Lock.Setup(ETDGLockState::Blocked);
	TestTrue(TEXT("Com algo do outro lado"), Says(TEXT("Há alguma coisa bloqueando o outro lado."), false));
	const FTDGObjectState Blocked = Save(Lock);
	Lock.Release();
	TestTrue(TEXT("que um puzzle pode tirar"), Says(TEXT(""), true));
	Lock.LoadState(Blocked);
	TestTrue(TEXT("Um save de antes a encontra bloqueada"), Lock.GetState() == ETDGLockState::Blocked);

	Lock.Setup(ETDGLockState::Inoperable);
	Lock.Release();
	TestTrue(TEXT("Quebrada, nada a solta"), Says(TEXT("A fechadura está quebrada. Não abre."), false) && Lock.UseItem(Body, TEXT("KeyOld")).IsSet());
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDrawerTest, "TerraDaGaroa.Environment.DrawerGivesWhatItHolds", TDGTestFlags)

bool FTDGDrawerTest::RunTest(const FString& Parameters)
{
	using namespace TDGPuzzleTest;
	FTDGTestWorld World;
	const FFilledDrawer Filled(World, FVector::ZeroVector);
	ATDGDrawer& Drawer = *Filled.Drawer;
	ATDGWorldItem& Gauze = *Filled.Gauze;
	ATDGCharacter& Body = *World.SpawnPlayer(FVector(85, 0, 90), 180.f);
	UTDGInventoryComponent& Bag = *Body.GetInventory();
	UTDGInteractionComponent& Hand = *Body.GetInteraction();
	int32 Noises = 0;
	World.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>()->OnNoise.AddLambda([&Noises](const FTDGNoise& Noise) { Noises += Noise.Kind == ETDGNoiseKind::Drawer ? 1 : 0; });

	World.Advance(0.3f);
	TestTrue(TEXT("Fechada, só se vê a gaveta"), Hand.GetFocus() == &Drawer && Gauze.IsHidden() && Drawer.GetInteractionText().ToString() == TEXT("Abrir gaveta"));
	const FVector Closed = Gauze.GetActorLocation();
	Hand.TryInteract();
	World.Advance(0.1f);
	TestTrue(TEXT("Enquanto corre, o que está dentro já aparece, e ela não responde"), !Gauze.IsHidden() && !Drawer.CanInteract());
	World.Advance(1.f);
	TestTrue(TEXT("O que está dentro vem junto"), FMath::IsNearlyEqual(Gauze.GetActorLocation().X - Closed.X, 38.0, 0.1) && Noises == 1);
	TestTrue(TEXT("Quem abriu, sem dar um passo, já o alcança"), Hand.GetFocus() == &Gauze);

	while (Bag.Add(Item(TEXT("KeyOld")), 1)) {}
	Hand.TryInteract();
	TestTrue(TEXT("Sem espaço, fica onde está"), !Gauze.IsTaken() && !Gauze.IsHidden() && Hand.GetFocus() == &Gauze);
	Bag.Remove(Item(TEXT("KeyOld")));
	Hand.TryInteract();
	TestTrue(TEXT("Com espaço, vai para a bolsa"), Gauze.IsTaken() && Bag.Has(Item(TEXT("Gauze"))));
	TestTrue(TEXT("e sobra a gaveta, vazia"), Hand.GetFocus() == &Drawer && Drawer.IsEmpty() && Drawer.GetInteractionText().ToString() == TEXT("Fechar gaveta"));
	TestTrue(TEXT("Fechar não diz nada"), Drawer.Interact(&Body).Message.IsEmpty());
	World.Advance(1.f);
	TestEqual(TEXT("Abrir uma vazia avisa"), Drawer.Interact(&Body).Message.ToString(), FString(TEXT("A gaveta está vazia.")));
	World.Advance(1.f);
	TestTrue(TEXT("O que foi levado não volta com ela"), Gauze.IsHidden() && !Gauze.GetActorEnableCollision());

	// Outra, que um save encontra aberta e ainda cheia.
	const FFilledDrawer Other(World, FVector(0, 500, 0));
	Body.SetActorLocation(FVector(85, 500, 90));
	Other.Drawer->LoadState(Save(Drawer));
	World.Advance(0.3f);
	TestTrue(TEXT("Carregada aberta: sem correr, sem ruído, e ao alcance"), Other.Drawer->IsOpen() && Other.Drawer->CanInteract() && Noises == 3 && Hand.GetFocus() == Other.Gauze);
	Other.Drawer->Interact(&Body);
	World.Advance(0.1f);
	TestTrue(TEXT("Fechando, ninguém pega mais nada dela"), !Other.Gauze->IsHidden() && Hand.GetFocus() != Other.Gauze);
	World.Advance(1.f);
	TestTrue(TEXT("Fechada, some"), Other.Gauze->IsHidden() && !Other.Gauze->IsTaken());

	// Com fechadura, vale a mesma regra das portas, com as frases dela.
	Other.Drawer->GetLock()->Setup(ETDGLockState::Locked, &Item(TEXT("KeyArchive")));
	TestTrue(TEXT("Trancada"), Other.Drawer->Interact(&Body).Message.ToString() == TEXT("A gaveta está trancada.") && !Other.Drawer->IsOpen());
	Bag.Remove(Item(TEXT("KeyOld")));
	TestTrue(TEXT("Há espaço para a chave"), Bag.Add(Item(TEXT("KeyArchive")), 1));
	TestTrue(TEXT("O primeiro toque destranca"), Other.Drawer->Interact(&Body).Message.ToString() == TEXT("Você destrancou a gaveta.") && !Other.Drawer->IsOpen());
	TestTrue(TEXT("e o segundo abre"), Other.Drawer->Interact(&Body).bDone && Other.Drawer->IsOpen());
	World.ForwardErrorMessages(this);
	return true;
}

namespace TDGPuzzleTest
{
	/** Da fotografia à chave: errar, largar, registrar no meio, voltar, acertar e abrir. No mapa, pelo teclado. */
	struct FPhotoToKeyScene : FTDGFoundationScene
	{
		FString Number;

		ATDGDrawer& Drawer() const { return Find<ATDGDrawer>(TEXT("Arquivo_Escritorio")); }
		UTDGPuzzleComponent& Puzzle() const { return *Drawer().FindComponentByClass<UTDGPuzzleComponent>(); }
		FString GetPrompt() const
		{
			const ITDGInteractable* Focus = Cast<ITDGInteractable>(Body().GetInteraction()->GetFocus());
			return Focus ? Focus->GetInteractionText().ToString() : FString();
		}

		void OpenPadlock()
		{
			Until(TEXT("o cadeado entrar em foco"), [this]() { return GetPrompt() == TEXT("Mexer no cadeado"); });
			Tap(EKeys::E);
			Until(TEXT("o cadeado abrir na tela"), [this]() { return Screen<UTDGCodeLockScreen>() != nullptr; });
		}

		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			Then([this](FAutomationTestBase& Test)
			{
				Stage.Creature->Destroy();
				for (const TCHAR* Label : { TEXT("Foto_Esquerda"), TEXT("Foto_Direita") })
				{
					Find<ATDGWorldItem>(Label).Interact(&Body());
				}
				Body().GetInventory()->Combine(SlotOf(TEXT("PhotoLeft")), SlotOf(TEXT("PhotoRight")));
				for (const TCHAR Letter : Card<UTDGItemDefinition>(TEXT("Photo")).Points[0].Finding.ToString())
				{
					Number += FChar::IsDigit(Letter) ? FString::Chr(Letter) : FString();
				}
				Test.TestEqual(TEXT("O verso da foto dá um número para cada roda"), Number.Len(), Puzzle().GetLength());
				Test.TestTrue(TEXT("Ninguém mexeu no cadeado"), Puzzle().GetState(&Body()) == ETDGPuzzleState::Available);
				StandBefore(Drawer());
			});
			OpenPadlock();
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("O jogo para, com as rodas em zero"), Stage.World->IsPaused() && Screen<UTDGCodeLockScreen>()->GetCode() == TEXT("0000")); });
			Keys({ EKeys::W, EKeys::D, EKeys::S, EKeys::S, EKeys::Right, EKeys::Up, EKeys::A, EKeys::A, EKeys::A });
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("W e S giram, A e D trocam de roda"), Screen<UTDGCodeLockScreen>()->GetCode(), FString(TEXT("1810"))); });
			Keys({ EKeys::Five });
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("Escolher dá a volta, e um algarismo escreve na roda escolhida"), Screen<UTDGCodeLockScreen>()->GetCode(), FString(TEXT("1815"))); });
			Keys({ EKeys::Enter });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Errar avisa e deixa tentar de novo"), Screen<UTDGCodeLockScreen>() && Screen<UTDGCodeLockScreen>()->GetNote().ToString() == TEXT("Não é este número."));
				Test.TestTrue(TEXT("Nada abriu"), !Drawer().GetLock()->IsFree() && Puzzle().GetState(&Body()) == ETDGPuzzleState::InProgress);
			});
			Keys({ EKeys::Escape });
			Until(TEXT("largar o cadeado"), [this]() { return !Interface().IsOpen() && !Stage.World->IsPaused(); });
			OpenPadlock();
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("Ele fica como foi deixado"), Screen<UTDGCodeLockScreen>()->GetCode(), FString(TEXT("1815"))); });
			Keys({ EKeys::Escape });

			// Registra com ele errado, e volta.
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Registrou"), Clock().Interact(&Body()).bDone);
				ExpectNewWorld();
				Saves().ReturnToRecord();
			}, 0.2f);
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Stage.Creature->Destroy();
				Test.TestTrue(TEXT("De volta, continua tentado e trancado, com a foto na bolsa"), Puzzle().GetState(&Body()) == ETDGPuzzleState::InProgress && !Drawer().GetLock()->IsFree() && Count(TEXT("Photo")) == 1);
				StandBefore(Drawer());
			}, 0.2f);
			OpenPadlock();
			Then([this](FAutomationTestBase&)
			{
				static const FKey Row[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
				for (const TCHAR Digit : Number)
				{
					Press(Row[Digit - TEXT('0')]);
				}
				Press(EKeys::Enter);
			});
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("O número do verso abre o cadeado, e o jogo volta"), Drawer().GetLock()->IsFree() && !Interface().IsOpen() && !Stage.World->IsPaused());
				Test.TestTrue(TEXT("e o save já sabe"), Saves().GetProgress(Puzzle().GetPuzzleId()) == 1);
			});
			Until(TEXT("a gaveta oferecer abrir"), [this]() { return GetPrompt() == TEXT("Abrir gaveta"); });
			Tap(EKeys::E);
			Until(TEXT("a chave aparecer ao alcance"), [this]() { return GetPrompt().StartsWith(TEXT("Pegar: Chave do arquivo")); });
			Tap(EKeys::E);
			Until(TEXT("a chave ir para a bolsa"), [this]() { return Count(TEXT("KeyArchive")) == 1; });
			Then([this](FAutomationTestBase&)
			{
				Clock().Interact(&Body());
				ExpectNewWorld();
				Saves().ReturnToRecord();
			}, 0.2f);
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Depois do registro: resolvido, aberta e sem a chave"), Puzzle().IsSolved() && Drawer().GetLock()->IsFree() && Drawer().IsOpen() && Drawer().IsEmpty());
				Test.TestEqual(TEXT("que continua com o jogador, uma só"), Count(TEXT("KeyArchive")), 1);
				TDGSaveFile::Delete(Saves().GetFileName());
			}, 0.2f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhotoToKeyTest, "TerraDaGaroa.Foundation.PhotoLeadsToKey", TDGTestFlags)

bool FTDGPhotoToKeyTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGPuzzleTest::FPhotoToKeyScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
