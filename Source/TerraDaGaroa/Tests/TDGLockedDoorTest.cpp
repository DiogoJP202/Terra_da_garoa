// Terra da Garoa

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Environment/TDGLockComponent.h"
#include "Environment/TDGWorldItem.h"
#include "Misc/AutomationTest.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Persistence/TDGPersistentComponent.h"
#include "Tests/TDGFoundationScene.h"
#include "UI/TDGHudWidget.h"
#include "UI/TDGInventoryScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGLockedDoorTest
{
	UTDGItemDefinition& ItemCard(const TCHAR* Id) { return FTDGFoundationScene::Card<UTDGItemDefinition>(Id); }

	ATDGOpening& SpawnLockedDoor(FTDGTestWorld& World, const FVector& Place, ETDGLockState State, UTDGItemDefinition* Key = nullptr)
	{
		ATDGOpening& Door = *World.GetTestWorld()->SpawnActor<ATDGOpening>(Place, FRotator::ZeroRotator);
		Door.GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Door.GetLock()->Setup(State, Key);
		return Door;
	}

	FTDGObjectState SaveDoor(const ATDGOpening& Door) { return Door.FindComponentByClass<UTDGPersistentComponent>()->Save(); }
	void LoadDoor(ATDGOpening& Door, const FTDGObjectState& State) { Door.FindComponentByClass<UTDGPersistentComponent>()->Load(State); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGLockedDoorTest, "TerraDaGaroa.Environment.LockedDoorHolds", TDGTestFlags)

bool FTDGLockedDoorTest::RunTest(const FString& Parameters)
{
	using namespace TDGLockedDoorTest;
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer(FVector(-150, 0, 90));
	UTDGInventoryComponent& Bag = *Body.GetInventory();
	ATDGOpening& Door = SpawnLockedDoor(World, FVector::ZeroVector, ETDGLockState::Locked, &ItemCard(TEXT("KeyArchive")));
	UTDGPortalComponent& Way = *Door.GetPortal();
	const auto Press = [&Door, &Body]() { return Door.Interact(&Body).Message.ToString(); };
	const auto Reads = [&Door](const TCHAR* Text) { return Door.GetInteractionText().ToString() == Text; };
	const auto IsShut = [&Door, &Way]() { return !Way.IsOpen() && Door.CanInteract(); };

	TestTrue(TEXT("Antes de alguém tentar, é uma porta qualquer"), Reads(TEXT("Abrir porta")));
	const FTDGObjectState Untouched = SaveDoor(Door);
	TestTrue(TEXT("Trancada, ela diz e não se mexe"), Press() == TEXT("A porta está trancada.") && IsShut());
	TestTrue(TEXT("Agora o jogador sabe"), Reads(TEXT("Examinar porta")));
	Way.RequestOpen(nullptr, 1.f);
	TestTrue(TEXT("A criatura não a abre, nem conta com ela no caminho"), IsShut() && !Way.IsWalkable());
	TestFalse(TEXT("Quem não é ninguém também não"), Door.Interact(nullptr).bDone || !IsShut());
	const FTDGObjectState Forced = SaveDoor(Door);

	Bag.Add(ItemCard(TEXT("KeyOld")), 1);
	Bag.Add(ItemCard(TEXT("Gauze")), 1);
	const TOptional<FTDGInteractionResult> Wrong = Door.UseItem(&Body, TEXT("KeyOld"));
	TestTrue(TEXT("Com a chave errada"), Wrong && Wrong->Message.ToString() == TEXT("Essa chave não serve aqui.") && IsShut());
	TestFalse(TEXT("Gaze não é assunto dela"), Door.UseItem(&Body, TEXT("Gauze")).IsSet());

	Bag.Add(ItemCard(TEXT("KeyArchive")), 1);
	TestTrue(TEXT("Com a certa, o primeiro toque destranca"), Press() == TEXT("Você destrancou a porta.") && IsShut() && Way.IsWalkable() && Reads(TEXT("Abrir porta")));
	const FTDGObjectState Unlocked = SaveDoor(Door);
	TestTrue(TEXT("e o segundo abre"), Press().IsEmpty() && Way.IsOpen());
	World.Advance(1.f);
	const FTDGObjectState Opened = SaveDoor(Door);
	Press();
	World.Advance(1.f);
	TestTrue(TEXT("Fechada de novo, continua destrancada"), IsShut() && Press().IsEmpty() && Way.IsOpen());

	// O que um save encontra em uma porta que o mapa faz nascer trancada.
	const auto Restore = [&World](const FTDGObjectState& State, double Y) -> ATDGOpening&
	{
		ATDGOpening& Copy = SpawnLockedDoor(World, FVector(0, Y, 0), ETDGLockState::Locked, &ItemCard(TEXT("KeyArchive")));
		LoadDoor(Copy, State);
		return Copy;
	};
	const auto Is = [](const ATDGOpening& Copy, bool bOpen, bool bFree, const TCHAR* Text)
	{
		return Copy.GetPortal()->IsOpen() == bOpen && Copy.GetLock()->IsFree() == bFree && Copy.GetPortal()->IsWalkable() == bFree && Copy.GetInteractionText().ToString() == Text;
	};
	TestTrue(TEXT("Save: intocada"), Is(Restore(Untouched, 500), false, false, TEXT("Abrir porta")));
	TestTrue(TEXT("Save: já forçada"), Is(Restore(Forced, 1000), false, false, TEXT("Examinar porta")));
	TestTrue(TEXT("Save: destrancada e fechada"), Is(Restore(Unlocked, 1500), false, true, TEXT("Abrir porta")));
	TestTrue(TEXT("Save: aberta"), Is(Restore(Opened, 2000), true, true, TEXT("Fechar porta")));

	// Algo que um puzzle tira do caminho, e uma janela, por onde ninguém passa nem destrancada.
	ATDGOpening& Blocked = SpawnLockedDoor(World, FVector(0, -500, 0), ETDGLockState::Blocked);
	Blocked.GetLock()->Release();
	Blocked.GetPortal()->RequestOpen(nullptr, 0.5f);
	TestTrue(TEXT("Solta por um puzzle, até a criatura a abre"), Blocked.GetPortal()->IsWalkable() && Blocked.GetPortal()->IsOpen());
	ATDGOpening& Window = SpawnLockedDoor(World, FVector(0, -1000, 0), ETDGLockState::Bolted);
	Window.GetPortal()->Setup(false, 8.f, false);
	Window.GetLock()->Release();
	TestFalse(TEXT("Destrancar uma janela não faz dela uma porta"), Window.GetPortal()->IsWalkable());
	World.ForwardErrorMessages(this);
	return true;
}

namespace TDGLockedDoorTest
{
	/** A chave certa, o trinco e a folha que segura quem empurra. No mapa, pelo teclado, da porta do arquivo até a rua. */
	struct FKeyOpensArchiveScene : FTDGFoundationScene
	{
		ATDGOpening& Archive() const { return Find<ATDGOpening>(TEXT("Porta_Arquivo")); }
		ATDGOpening& Exit() const { return Find<ATDGOpening>(TEXT("Porta_Saida")); }
		FString Prompt() const { return Interface().GetHud()->GetPrompt().ToString(); }
		FString Message() const { return Interface().GetHud()->GetMessage().ToString(); }

		void PressE(const TCHAR* Expected, TFunction<bool()> Condition)
		{
			Tap(EKeys::E);
			Until(Expected, MoveTemp(Condition));
		}

		void Walk(const TCHAR* What, const FVector2D& Point)
		{
			Until(What, [this, Point]() { return Hands.WalkTo(*Stage.Player, Point, ETDGGait::Walk); }, 8.f);
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, {}); }, 0.f);
		}

		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			Then([this](FAutomationTestBase&) { Stage.Creature->Destroy(); StandBefore(Archive()); });
			Until(TEXT("a porta do arquivo entrar em foco"), [this]() { return Prompt() == TEXT("Abrir porta"); });
			PressE(TEXT("ela dizer que está trancada"), [this]() { return Message() == TEXT("A porta está trancada."); });
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("Sem sair do lugar, o texto da tecla já é outro"), Prompt(), FString(TEXT("Examinar porta"))); });

			// Empurrar a folha não leva ninguém para dentro.
			Then([this](FAutomationTestBase&) { Hands.WalkTowards(*Stage.Player, -90.f, ETDGGait::Run); });
			Then([this](FAutomationTestBase&) { Hands.WalkTowards(*Stage.Player, -90.f, ETDGGait::Run); });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("A folha segura quem corre contra ela"), Body().GetActorLocation().Y > 600.0);
				Hands.HoldOnly(*Stage.Player, {});
				Find<ATDGWorldItem>(TEXT("Chave_Antiga")).Interact(&Body());
			}, 1.f);

			// A chave errada só se tenta pelo inventário. "Usar" é o primeiro comando dela.
			Tap(EKeys::Tab);
			Until(TEXT("o inventário abrir"), [this]() { return Screen<UTDGInventoryScreen>() != nullptr; });
			Keys({ EKeys::Enter, EKeys::Enter });
			Until(TEXT("a chave antiga não servir"), [this]() { return Screen<UTDGInventoryScreen>()->GetFeedback().ToString() == TEXT("Essa chave não serve aqui."); });
			Keys({ EKeys::Tab });
			Until(TEXT("voltar ao jogo"), [this]() { return !Interface().IsOpen(); });
			Then([this](FAutomationTestBase&) { Find<ATDGWorldItem>(TEXT("Chave_Arquivo")).Interact(&Body()); StandBefore(Archive()); });
			Until(TEXT("a porta voltar ao foco"), [this]() { return Prompt() == TEXT("Examinar porta"); });
			PressE(TEXT("a chave certa destrancar"), [this]() { return Message() == TEXT("Você destrancou a porta.") && Prompt() == TEXT("Abrir porta"); });
			PressE(TEXT("a porta abrir"), [this]() { return Archive().GetPortal()->IsOpen() && Archive().CanInteract(); });
			Walk(TEXT("entrar no arquivo"), FVector2D(1650, 420));

			// Do lado de dentro, a saída abre com a mão.
			Walk(TEXT("chegar à saída"), FVector2D(1650, 100));
			Then([this](FAutomationTestBase&) { StandBefore(Exit()); });
			Until(TEXT("a saída entrar em foco"), [this]() { return Prompt() == TEXT("Abrir porta"); });
			PressE(TEXT("puxar o trinco"), [this]() { return Message() == TEXT("Você puxou o trinco."); });
			PressE(TEXT("a saída abrir"), [this]() { return Exit().GetPortal()->IsOpen() && Exit().CanInteract(); });
			Walk(TEXT("sair para a rua"), FVector2D(1650, -180));

			// Outra partida, chegando pela rua: o trinco está do outro lado.
			Then([this](FAutomationTestBase&) { ExpectNewWorld(); Saves().StartOver(); });
			UntilNewWorld();
			Then([this](FAutomationTestBase&) { Stage.Creature->Destroy(); Stand(1650, -86, 90); }, 0.3f);
			Until(TEXT("a saída entrar em foco pela rua"), [this]() { return Prompt() == TEXT("Abrir porta"); });
			PressE(TEXT("ela dizer que está fechada por dentro"), [this]() { return Message() == TEXT("Está fechada por dentro."); });
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("e continuar fechada"), Exit().GetPortal()->IsOpen()); });
		}
	};

	/**
	 * Trancada, a porta também segura a criatura: ela vem, escuta e volta à ronda, sem empurrar nem entrar.
	 * Destrancada, o mesmo ruído a leva para dentro. E a rota dela dá a volta por onde houver outro caminho.
	 */
	struct FLockedDoorHoldsHerScene : FTDGFoundationScene
	{
		const FVector2D InCorridor = FVector2D(1450, 750);
		const FVector2D InArchive = FVector2D(1650, 420);
		TSharedRef<int32> GaveUp = MakeShared<int32>(0);
		double Closest = 1000.0;

		ATDGOpening& Archive() const { return Find<ATDGOpening>(TEXT("Porta_Arquivo")); }
		FVector Her() const { return Stage.Creature->GetActorLocation(); }

		void Call()
		{
			Stage.Respawn(InCorridor, 1);
			Stage.Mind->OnGaveUp.AddLambda([GaveUp = GaveUp](const UTDGPortalComponent*) { ++*GaveUp; });
			Closest = 1000.0;
		}

		/** Metros a pé do corredor ao escritório. Zero sem rota. */
		double RouteToOffice() const
		{
			const UNavigationPath* Route = UNavigationSystemV1::FindPathToLocationSynchronously(Stage.World, FVector(800, 750, 20), FVector(800, 450, 20));
			return Route && Route->IsValid() && !Route->IsPartial() ? Route->GetPathLength() / 100.0 : 0.0;
		}

		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			Then([this](FAutomationTestBase&) { Stand(300, -300); Call(); });
			Then([this](FAutomationTestBase&) { Stage.MakeNoise(ETDGNoiseKind::DoorSlam, InArchive); }, 0.3f);
			Until(TEXT("ela ir atrás do barulho no arquivo"), [this]() { return Stage.Mind->GetState() == ETDGEnemyState::Investigate || Stage.Mind->GetState() == ETDGEnemyState::Hunt; });
			Until(TEXT("ela chegar, escutar e voltar à ronda"), [this]()
			{
				Closest = FMath::Min(Closest, FVector::Dist2D(Her(), Archive().GetActorLocation()));
				return Closest < 150.0 && Stage.Mind->GetState() == ETDGEnemyState::Patrol;
			}, 20.f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Trancada, a porta não abriu, e ela ficou no corredor"), !Archive().GetPortal()->IsOpen() && Her().Y > 600.0);
				Test.TestEqual(TEXT("Ela não ficou empurrando a porta"), *GaveUp, 0);
				Archive().GetLock()->Release();
				Call();
			}, 3.f);
			Then([this](FAutomationTestBase&) { Stage.MakeNoise(ETDGNoiseKind::DoorSlam, InArchive); }, 0.3f);
			Until(TEXT("destrancada, ela abrir e entrar"), [this]() { return Archive().GetPortal()->IsOpen() && Her().Y < 550.0; }, 20.f);

			// Agora a do escritório, que tem outro caminho, pela recepção.
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(FString::Printf(TEXT("Pela porta, do corredor ao escritório são uns 3 m (%.1f)"), RouteToOffice()), RouteToOffice() > 2.5 && RouteToOffice() < 4.0);
				Find<ATDGOpening>(TEXT("Porta_Escritorio")).GetLock()->Setup(ETDGLockState::Blocked);
			});
			Until(TEXT("a rota dar a volta pela recepção"), [this]() { return RouteToOffice() > 8.0; });
			Then([this](FAutomationTestBase&) { Find<ATDGOpening>(TEXT("Porta_Escritorio")).GetLock()->Release(); });
			Until(TEXT("a rota voltar a passar pela porta"), [this]() { return RouteToOffice() > 2.5 && RouteToOffice() < 4.0; });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGKeyOpensArchiveTest, "TerraDaGaroa.Foundation.KeyOpensArchive", TDGTestFlags)

bool FTDGKeyOpensArchiveTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGLockedDoorTest::FKeyOpensArchiveScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGLockedDoorHoldsHerTest, "TerraDaGaroa.Foundation.LockedDoorHoldsCreature", TDGTestFlags)

bool FTDGLockedDoorHoldsHerTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGLockedDoorTest::FLockedDoorHoldsHerScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
