// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Data/TDGCatalog.h"
#include "Documents/TDGDocumentDefinition.h"
#include "Documents/TDGDocumentsComponent.h"
#include "Health/TDGHealthComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Tests/TDGScreenSteps.h"
#include "UI/TDGDocumentsScreen.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGInventoryScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGInterfaceTest
{
	UTDGItemDefinition& Item(const TCHAR* Id)
	{
		UTDGItemDefinition* Found = TDGCatalog::Find<UTDGItemDefinition>(Id);
		check(Found);
		return *Found;
	}

	UTDGDocumentDefinition& Paper(const TCHAR* Id)
	{
		UTDGDocumentDefinition* Found = TDGCatalog::Find<UTDGDocumentDefinition>(Id);
		check(Found);
		return *Found;
	}

	/** Abrir no meio de tudo o que o jogador pode estar fazendo, e voltar sem nenhuma tecla presa. */
	struct FControlsScene : FTDGScreenSteps
	{
		virtual void Start(FAutomationTestBase&) override
		{
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, { EKeys::W, EKeys::LeftShift }); }, 0.3f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("O jogador está correndo"), Speed() > 200.0);
				Hands.HoldOnly(*Stage.Player, { EKeys::W, EKeys::LeftShift, EKeys::Tab });
			}, 0.8f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestNotNull(TEXT("Tab abriu o inventário"), Screen<UTDGInventoryScreen>());
				Test.TestTrue(TEXT("O mundo parou"), Stage.World->IsPaused());
				Test.TestTrue(TEXT("Há um cursor"), Stage.Player->bShowMouseCursor);
				Place = Body().GetActorLocation();
			}, 0.1f);
			Keys({ EKeys::W, EKeys::W });
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Com o inventário aberto, ninguém anda"), Body().GetActorLocation().Equals(Place, 0.1)); }, 0.4f);
			Keys({ EKeys::Tab });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("Tab também fecha"), Interface().IsOpen());
				Test.TestFalse(TEXT("O mundo voltou"), Stage.World->IsPaused());
				Test.TestFalse(TEXT("O cursor sumiu"), Stage.Player->bShowMouseCursor);
			});
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("A corrida não ficou presa"), Speed() < 1.0);
				Hands.HoldOnly(*Stage.Player, {});
				Hands.HoldOnly(*Stage.Player, { EKeys::W });
			}, 0.7f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("As teclas voltam a valer"), Speed() > 50.0);
				Test.TestTrue(TEXT("E o jogador anda, não corre"), Body().GetLocomotion()->GetGait() == ETDGGait::Walk);
				Hands.HoldOnly(*Stage.Player, {});
				Body().GetCombat()->SetAiming(true); // Este mapa não tem a tecla de mirar.
			}, 0.5f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("O jogador está mirando"), Body().GetCombat()->IsAiming());
				Interface().OpenItems();
				Test.TestFalse(TEXT("Abrir abaixa a arma"), Body().GetCombat()->IsAiming());
			}, 0.3f);
			Keys({ EKeys::Escape });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("Esc fecha"), Interface().IsOpen());
				Test.TestFalse(TEXT("A mira não voltou sozinha"), Body().GetCombat()->IsAiming());

				Interface().Block(*Stage.Player);
				Test.TestFalse(TEXT("Bloqueado, não abre"), Interface().OpenItems() || Interface().IsOpen());
				Interface().Unblock(*Stage.Player);
				Test.TestTrue(TEXT("Liberado, abre"), Interface().OpenItems());
				Interface().Block(*Stage.Player);
				Test.TestFalse(TEXT("Um bloqueio fecha a tela aberta e solta o mundo"), Interface().IsOpen() || Stage.World->IsPaused());
				Interface().Unblock(*Stage.Player);
			}, 0.3f);
		}

		FVector Place = FVector::ZeroVector;
	};

	/** O que as cenas do inventário têm em comum. */
	struct FBagScene : FTDGScreenSteps
	{
		UTDGInventoryScreen& Items() const { return *CastChecked<UTDGInventoryScreen>(Interface().GetScreen()); }
		UTDGInventoryComponent& Bag() const { return *Body().GetInventory(); }

		/** O que estes passos esperam da tela. Sem a tela, falha em vez de derrubar o teste. */
		void Expect(const TCHAR* What, TFunction<bool()> Check)
		{
			Then([this, What, Check](FAutomationTestBase& Test) { Test.TestTrue(What, Screen<UTDGInventoryScreen>() && Check()); });
		}

		void Pick(std::initializer_list<const TCHAR*> Ids)
		{
			const TArray<const TCHAR*> List(Ids);
			Then([this, List](FAutomationTestBase& Test)
			{
				for (const TCHAR* Id : List)
				{
					Test.TestTrue(FString::Printf(TEXT("Pegou %s"), Id), Bag().Add(Item(Id)));
				}
				Interface().OpenItems();
			}, 0.3f);
		}
	};

	/** O caminho inteiro do inventário, só pelo teclado. */
	struct FItemsScene : FBagScene
	{
		virtual void Start(FAutomationTestBase&) override
		{
			Pick({ TEXT("Flashlight"), TEXT("PhotoLeft"), TEXT("Gauze"), TEXT("PhotoRight"), TEXT("KeyOld") });

			Keys({ EKeys::Enter });
			Expect(TEXT("A lanterna se equipa, se examina e pode ser descartada, mas não se usa nem combina"), [this]()
			{
				return Items().GetCommands() == TArray<ETDGItemCommand>({ ETDGItemCommand::Equip, ETDGItemCommand::Examine, ETDGItemCommand::Move, ETDGItemCommand::Sort, ETDGItemCommand::Discard });
			});
			Keys({ EKeys::Enter });
			Expect(TEXT("Equipou"), [this]() { return Bag().GetEquipped() == &Item(TEXT("Flashlight")); });

			Keys({ EKeys::D, EKeys::Enter });
			Expect(TEXT("Metade de foto: combina, e não se descarta"), [this]()
			{
				return Items().GetSelectedSlot() == 1 && Items().GetCommands() == TArray<ETDGItemCommand>({ ETDGItemCommand::Examine, ETDGItemCommand::Combine, ETDGItemCommand::Move, ETDGItemCommand::Sort });
			});
			Keys({ EKeys::D, EKeys::Enter, EKeys::S, EKeys::A, EKeys::Enter });
			Expect(TEXT("Foto com gaze não combina, a tela diz, e nada foi gasto"), [this]()
			{
				return Items().GetFeedback().ToString().Contains(TEXT("não combinam")) && Bag().Has(Item(TEXT("PhotoLeft"))) && Bag().Has(Item(TEXT("Gauze")));
			});
			Keys({ EKeys::W, EKeys::D, EKeys::Enter, EKeys::D, EKeys::Enter, EKeys::S, EKeys::Enter });
			Expect(TEXT("As metades viram uma foto, e a seleção vai para ela"), [this]()
			{
				return !Bag().Has(Item(TEXT("PhotoLeft"))) && !Bag().Has(Item(TEXT("PhotoRight"))) && Bag().GetItem(Items().GetSelectedSlot()) == &Item(TEXT("Photo"));
			});

			// A foto ficou no lugar da segunda metade. A chave está na linha de baixo, à esquerda.
			Keys({ EKeys::A, EKeys::S, EKeys::Enter });
			Expect(TEXT("A chave enferrujada está escolhida"), [this]() { return Bag().GetItem(Items().GetSelectedSlot()) == &Item(TEXT("KeyOld")); });
			Keys({ EKeys::Enter });
			Expect(TEXT("Usar a chave onde não há porta não a gasta, e a tela diz por quê"), [this]() { return Bag().Has(Item(TEXT("KeyOld"))) && !Items().GetFeedback().IsEmpty(); });

			// À esquerda do primeiro comando está o último, Descartar.
			Keys({ EKeys::Enter, EKeys::A, EKeys::Enter });
			Expect(TEXT("Descartar pede confirmação"), [this]() { return Items().GetMode() == ETDGInventoryMode::Discarding && Bag().Has(Item(TEXT("KeyOld"))); });
			Keys({ EKeys::Enter });
			Expect(TEXT("A resposta que já vem escolhida é não"), [this]() { return Items().GetMode() == ETDGInventoryMode::Slots && Bag().Has(Item(TEXT("KeyOld"))); });
			Keys({ EKeys::Enter, EKeys::A, EKeys::Enter, EKeys::D, EKeys::Enter });
			Expect(TEXT("Confirmado, a chave se foi"), [this]() { return !Bag().Has(Item(TEXT("KeyOld"))); });

			Keys({ EKeys::Q });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Q vai aos documentos, e ainda não há nenhum"), Screen<UTDGDocumentsScreen>() && !Screen<UTDGDocumentsScreen>()->GetShown());
			});
			Keys({ EKeys::Q });
			Expect(TEXT("E volta aos pertences"), []() { return true; });
			Keys({ EKeys::I });
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("I também fecha"), Interface().IsOpen() || Stage.World->IsPaused()); });

			Then([this](FAutomationTestBase&)
			{
				Body().GetDocuments()->Add(Paper(TEXT("Prototype.Report")));
				Body().GetDocuments()->Add(Paper(TEXT("Prototype.Extensions")));
				Interface().ShowResult(FTDGInteractionResult::Done(FText::GetEmpty(), &Paper(TEXT("Prototype.Extensions"))));
			});
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("O papel lido abre na hora"), Shown() == &Paper(TEXT("Prototype.Extensions")));
				Test.TestTrue(TEXT("Mostrar conta como ler, e o outro continua novo"), Body().GetDocuments()->IsRead(Shown()) && Body().GetDocuments()->CountUnread() == 1);
			});
			Keys({ EKeys::W });
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("W mostra o papel de cima"), Shown() == &Paper(TEXT("Prototype.Report")) && Body().GetDocuments()->CountUnread() == 0); });
			Keys({ EKeys::Escape });
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("Esc volta ao jogo"), Interface().IsOpen() || Stage.World->IsPaused()); });
		}

		const UTDGDocumentDefinition* Shown() const { return Screen<UTDGDocumentsScreen>() ? Screen<UTDGDocumentsScreen>()->GetShown() : nullptr; }
	};

	/** O mesmo, só pelo mouse. Um clique precisa saber onde cada coisa está, e isso só existe com imagem: TDGLong. */
	struct FMouseScene : FBagScene
	{
		void ClickOn(const TCHAR* What, TFunction<const UWidget*()> Find)
		{
			Then([What, Find](FAutomationTestBase& Test)
			{
				const UWidget* Widget = Find();
				if (Test.TestTrue(What, Widget && Widget->GetCachedGeometry().GetAbsoluteSize().X > 8.0))
				{
					Point(*Widget, true);
				}
			}, 0.15f);
		}

		/** As abas também são linhas de texto, com os mesmos números, mas têm nome. */
		const UTDGTextEntry* FindCommand(ETDGItemCommand Command) const
		{
			const int32 Index = Screen<UTDGInventoryScreen>() ? Items().GetCommands().IndexOfByKey(Command) : INDEX_NONE;
			for (TObjectIterator<UTDGTextEntry> It; It; ++It)
			{
				if (It->Index == Index && It->IsVisible() && It->GetTypedOuter<UTDGScreen>() == Interface().GetScreen() && !It->GetName().StartsWith(TEXT("Tab")))
				{
					return *It;
				}
			}
			return nullptr;
		}

		virtual void Start(FAutomationTestBase&) override
		{
			Pick({ TEXT("Flashlight"), TEXT("KeyOld"), TEXT("Gauze") });
			ClickOn(TEXT("Os espaços estão na tela"), [this]() { return FindEntry<UTDGSlotEntry>(2); });
			Expect(TEXT("Um clique escolhe a gaze"), [this]() { return Items().GetSelectedSlot() == 2 && Items().GetMode() == ETDGInventoryMode::Slots; });
			ClickOn(TEXT("Ela continua lá"), [this]() { return FindEntry<UTDGSlotEntry>(2); });
			Expect(TEXT("Outro clique abre os comandos dela"), [this]() { return Items().GetMode() == ETDGInventoryMode::Commands; });
			ClickOn(TEXT("Mover está na tela"), [this]() { return FindCommand(ETDGItemCommand::Move); });
			Expect(TEXT("Clicar em Mover espera o destino"), [this]() { return Items().GetMode() == ETDGInventoryMode::Moving; });
			ClickOn(TEXT("O último espaço está na tela"), [this]() { return FindEntry<UTDGSlotEntry>(7); });
			Expect(TEXT("A gaze foi para lá"), [this]() { return Bag().GetItem(7) == &Item(TEXT("Gauze")) && !Bag().GetItem(2); });
			ClickOn(TEXT("Examinar está na tela, sem abrir os comandos antes"), [this]() { return FindCommand(ETDGItemCommand::Examine); });
			Then([this](FAutomationTestBase& Test) { Test.TestNotNull(TEXT("E mostra a gaze de perto"), Screen<UTDGInspectionScreen>()); });
			Keys({ EKeys::Escape });
			Expect(TEXT("Depois do mouse, o teclado ainda vale: Esc volta ao inventário, no mesmo item"), [this]() { return Items().GetSelectedSlot() == 7; });
			ClickOn(TEXT("A aba Voltar está na tela"), [this]() { return Items().GetWidgetFromName(TEXT("TabBack")); });
			Then([this](FAutomationTestBase& Test) { Test.TestFalse(TEXT("E volta ao jogo"), Interface().IsOpen() || Stage.World->IsPaused()); });

			// Quem joga pelo teclado deixa o cursor em qualquer lugar.
			const auto PointAtExamine = [this](FAutomationTestBase&) { Point(*FindCommand(ETDGItemCommand::Examine), false); };
			Then([this](FAutomationTestBase&) { Interface().OpenItems(); }, 0.2f);
			Then(PointAtExamine, 0.2f);
			Expect(TEXT("Passar o mouse por um comando o escolhe"), [this]() { return Items().GetMode() == ETDGInventoryMode::Commands; });
			Then([this](FAutomationTestBase&) { Interface().Close(); }, 0.2f);
			Then([this](FAutomationTestBase&) { Interface().OpenItems(); }, 0.2f);
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Aberta debaixo do mouse parado, a tela começa nos espaços"), Items().GetMode() == ETDGInventoryMode::Slots); }, 0.3f);
			Then(PointAtExamine, 0.2f);
			Expect(TEXT("e o mouse volta a escolher quando se mexe"), [this]() { return Items().GetMode() == ETDGInventoryMode::Commands; });
		}
	};

	/** Todas as capturas do inventário e dos documentos. Precisa de GPU: TDGLong e -TDGShots. */
	struct FShotsScene : FTDGScreenSteps
	{
		void Shot(const TCHAR* Which, TFunction<void()> Prepare = {}, float After = 0.4f)
		{
			if (Prepare)
			{
				Then([Prepare](FAutomationTestBase&) { Prepare(); }, 0.2f);
			}
			FString Size;
			FParse::Value(FCommandLine::Get(), TEXT("TDGShotName="), Size);
			Then([Name = FString::Printf(TEXT("ui%s-%s"), *Size, Which)](FAutomationTestBase&) { TDGTakeShot(Name, true); }, After);
		}

		virtual void Start(FAutomationTestBase&) override
		{
			const auto Add = [this](const TCHAR* Id, int32 Quantity) { Body().GetInventory()->Add(Item(Id), Quantity); };
			Shot(TEXT("empty"), [this]() { Interface().OpenItems(); });
			Then([this, Add](FAutomationTestBase&)
			{
				Interface().Close();
				Add(TEXT("PhotoLeft"), 1);
				Add(TEXT("Gauze"), 2);
				Add(TEXT("Flashlight"), 1);
				Interface().OpenItems();
			}, 0.2f);
			UntilObjectIsSeen(); // É a primeira malha que o estúdio mostra. No pacote, ela demora alguns quadros.
			Shot(TEXT("partial"));
			Shot(TEXT("full"), [this, Add]()
			{
				Interface().Close();
				Add(TEXT("PhotoRight"), 1);
				Add(TEXT("KeyArchive"), 1);
				Add(TEXT("KeyOld"), 1);
				Add(TEXT("Photo"), 1);
				Add(TEXT("Gauze"), 4);
				Body().GetInventory()->SetEquipped(2, true);
				Interface().OpenItems();
			});
			Keys({ EKeys::S });
			Shot(TEXT("selected"));
			Keys({ EKeys::Enter });
			Shot(TEXT("commands"));
			Keys({ EKeys::Escape, EKeys::W, EKeys::Enter, EKeys::D, EKeys::Enter, EKeys::S, EKeys::D });
			Shot(TEXT("combine"));
			Keys({ EKeys::Enter });
			Shot(TEXT("combined"));
			Shot(TEXT("document"), [this]()
			{
				Body().GetDocuments()->Add(Paper(TEXT("Prototype.Report")));
				Body().GetDocuments()->Add(Paper(TEXT("Prototype.Extensions")));
				Interface().OpenDocuments(&Paper(TEXT("Prototype.Extensions")));
			});
			Shot(TEXT("inspect-key"), [this]() { Interface().OpenInspection(Item(TEXT("KeyArchive"))); });
			Shot(TEXT("inspect-flashlight"), [this]() { Interface().OpenInspection(Item(TEXT("Flashlight"))); });
			Shot(TEXT("inspect-photo"), [this]() { Interface().OpenInspection(Item(TEXT("Photo"))); });
			Hold(EKeys::D, 1.33f);
			Shot(TEXT("inspect-back"));
			Keys({ EKeys::E, EKeys::E, EKeys::E });
			Shot(TEXT("inspect-code"));
			Keys({ EKeys::Enter });
			Shot(TEXT("inspect-noted"));
			Hold(EKeys::W, 0.35f);
			Shot(TEXT("inspect-tilted"));
			Shot(TEXT("critical"), [this]()
			{
				Interface().Close();
				Body().GetHealth()->Damage(85.f);
				Interface().OpenItems();
			});
			Then([this](FAutomationTestBase&) { Interface().Close(); }, 0.5f);
			Shot(TEXT("before-hurt"), [this]() { Body().GetHealth()->Restore(100.f); }, 1.f);
			Shot(TEXT("hurt"), [this]() { Body().GetHealth()->Damage(30.f); }, 0.1f);
			Shot(TEXT("dying"), [this]() { Body().GetHealth()->Damage(500.f); }, 0.6f);
			Then([](FAutomationTestBase&) {}, 0.3f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInterfaceControlsTest, "TerraDaGaroa.Interface.NoStuckControls", TDGTestFlags)

bool FTDGInterfaceControlsTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGInterfaceTest::FControlsScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInterfaceItemsTest, "TerraDaGaroa.Interface.InventoryByKeyboard", TDGTestFlags)

bool FTDGInterfaceItemsTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGInterfaceTest::FItemsScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInterfaceMouseTest, "TDGLong.Interface.InventoryByMouse", TDGTestFlags)

bool FTDGInterfaceMouseTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGInterfaceTest::FMouseScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGInterfaceShotsTest, "TDGLong.Interface.InventoryShots", TDGTestFlags)

bool FTDGInterfaceShotsTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGInterfaceTest::FShotsScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
