// Terra da Garoa

#include "Camera/TDGCameraDirectorComponent.h"
#include "Environment/TDGDrawer.h"
#include "Environment/TDGLockComponent.h"
#include "Environment/TDGOpening.h"
#include "Environment/TDGWorldItem.h"
#include "Health/TDGHealthComponent.h"
#include "Inventory/TDGCarriedLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Puzzles/TDGPuzzleComponent.h"
#include "TerraDaGaroa.h"
#include "Tests/TDGFoundationScene.h"
#include "UI/TDGCodeLockScreen.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGPauseScreen.h"
#include "UI/TDGStartScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGFoundationTest
{
	/** Abrir o jogo, pausar, bater o ponto, voltar a ele, fechar o jogo e continuar. Só pelo teclado. */
	struct FRecordByKeyboardScene : FTDGFoundationScene
	{
		FString File;
		FVector Left = FVector::ZeroVector;

		void CheckArrival(FAutomationTestBase& Test, const TCHAR* When)
		{
			Test.TestFalse(FString::Printf(TEXT("%s: sem nenhuma tela na frente"), When), Interface().IsOpen() || Stage.World->IsPaused());
			Test.TestTrue(FString::Printf(TEXT("%s: diante do relógio"), When), FVector::Dist2D(Body().GetActorLocation(), Clock().GetReturnPoint().GetLocation()) < 5.0);
			Test.TestTrue(FString::Printf(TEXT("%s: já na câmera deste cômodo"), When), Stage.Player->GetViewTarget() == &Find(TEXT("Cam_Copa")));
			Test.TestTrue(FString::Printf(TEXT("%s: longe da criatura"), When), FVector::Dist2D(Stage.Creature->GetActorLocation(), Body().GetActorLocation()) > 750.0);
			Test.TestTrue(FString::Printf(TEXT("%s: com o curativo que pegou, e sem ele no mapa"), When), Body().GetInventory()->GetSlots()[0].Quantity == 1 && Find<ATDGWorldItem>(TEXT("Curativo_Copa")).IsTaken());
			Test.TestFalse(FString::Printf(TEXT("%s: o que pegou depois do registro voltou para o lugar"), When), Find<ATDGWorldItem>(TEXT("Lanterna")).IsTaken());
			Test.TestEqual(FString::Printf(TEXT("%s: com a vida de quando registrou"), When), Body().GetHealth()->GetHealth(), 80.f);
		}

		virtual void Start(FAutomationTestBase&) override
		{
			Then([this](FAutomationTestBase& Test)
			{
				File = Saves().GetFileName();
				Test.TestTrue(TEXT("O jogo abre parado na tela de início"), Screen<UTDGStartScreen>() && Stage.World->IsPaused());
				Test.TestEqual(TEXT("Sem save, não oferece continuar"), ReadChoices(), TArray<FString>{ TEXT("Novo jogo"), TEXT("Sair do jogo") });
			}, 0.3f);
			Keys({ EKeys::Escape, EKeys::P });
			Then([this](FAutomationTestBase& Test) { Test.TestNotNull(TEXT("Dela só se sai escolhendo"), Screen<UTDGStartScreen>()); });
			NewGame();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Ela começa longe da entrada"), FVector::Dist2D(Stage.Creature->GetActorLocation(), Body().GetActorLocation()) > 750.0);
				Hands.HoldOnly(*Stage.Player, { EKeys::W });
			});
			Until(TEXT("andar"), [this]() { return Speed() > 100.0; });

			// A pausa, no meio de um passo.
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, { EKeys::W, EKeys::P }); });
			Until(TEXT("a pausa abrir"), [this]() { return Screen<UTDGPauseScreen>() != nullptr; });
			Then([this](FAutomationTestBase& Test)
			{
				Hands.HoldOnly(*Stage.Player, {});
				Left = Body().GetActorLocation();
				Test.TestTrue(TEXT("O jogo parou"), Stage.World->IsPaused());
				Test.TestEqual(TEXT("Sem registro, não oferece voltar a ele"), ReadChoices(), TArray<FString>{ TEXT("Voltar ao jogo"), TEXT("Começar de novo"), TEXT("Sair do jogo") });
			}, 0.2f);
			Keys({ EKeys::P });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("A mesma tecla fecha, e ninguém saiu do lugar"), !Interface().IsOpen() && !Stage.World->IsPaused() && FVector::Dist(Left, Body().GetActorLocation()) < 5.0);
				Body().GetHealth()->Damage(20.f);
				Find<ATDGWorldItem>(TEXT("Curativo_Copa")).Interact(&Body());
				const FTransform Return = Clock().GetReturnPoint();
				Test.TestTrue(TEXT("Cabe alguém no ponto de volta"), UTDGSaveSubsystem::IsSafePlace(*Stage.World, Body(), Return.GetLocation()));
				Stand(Return.GetLocation().X, Return.GetLocation().Y, Return.Rotator().Yaw);
			});
			Tap(EKeys::E);
			Until(TEXT("bater o ponto"), [this]() { return Saves().HasRecord(); });

			// Pela pausa, de volta ao registro. A resposta que não perde nada vem acesa.
			Then([this](FAutomationTestBase&) { Find<ATDGWorldItem>(TEXT("Lanterna")).Interact(&Body()); Stand(300, 300); });
			Tap(EKeys::P);
			Until(TEXT("a pausa abrir de novo"), [this]() { return Screen<UTDGPauseScreen>() != nullptr; });
			Keys({ EKeys::S, EKeys::Enter });
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Pergunta antes"), ReadChoices() == TArray<FString>{ TEXT("Não"), TEXT("Sim") } && Screen<UTDGPauseScreen>()->GetSelected().ToString() == TEXT("Não")); });
			Keys({ EKeys::Enter });
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("Não desiste, na mesma linha"), Screen<UTDGPauseScreen>()->GetSelected().ToString(), FString(TEXT("Voltar ao último registro"))); });
			Keys({ EKeys::Enter, EKeys::S });
			Then([this](FAutomationTestBase&) { ExpectNewWorld(); Press(EKeys::Enter); });
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test) { CheckArrival(Test, TEXT("De volta ao registro")); });

			// Como fechar o jogo e abrir outra vez. Que o arquivo serve a outro processo, um teste à parte confere.
			Then([this](FAutomationTestBase&)
			{
				Saves().Forget();
				ExpectNewWorld();
				UGameplayStatics::OpenLevel(Stage.World, FName(TDGFoundationMapPackage));
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Com save, a primeira resposta é continuar"), Screen<UTDGStartScreen>() && Screen<UTDGStartScreen>()->GetSelected().ToString() == TEXT("Continuar"));
				Test.TestTrue(TEXT("e a tela diz de quando ele é"), Screen<UTDGStartScreen>()->GetNote().ToString().Contains(TEXT("Último registro")));
			}, 0.3f);
			Keys({ EKeys::S, EKeys::Enter });
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Novo jogo, com um save, pergunta antes"), Screen<UTDGStartScreen>()->GetSelected().ToString() == TEXT("Não") && !Saves().HasStarted()); });
			Keys({ EKeys::Escape, EKeys::W });
			Then([this](FAutomationTestBase&) { ExpectNewWorld(); Press(EKeys::Enter); });
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				CheckArrival(Test, TEXT("Ao continuar"));
				Hands.HoldOnly(*Stage.Player, { EKeys::S });
			});
			Until(TEXT("andar depois de continuar"), [this]() { return Speed() > 100.0; });
			Then([this](FAutomationTestBase&)
			{
				Hands.HoldOnly(*Stage.Player, {});
				TDGSaveFile::Delete(File);
			});
		}
	};

	/**
	 * Fechar o jogo e continuar em outro processo. Rode duas vezes com o mesmo -TDGSave=Nome:
	 * a primeira joga e registra, e a segunda acha o registro, confere tudo e o apaga.
	 */
	struct FQuitAndComeBackScene : FTDGFoundationScene
	{
		virtual void Start(FAutomationTestBase&) override
		{
			Then([this](FAutomationTestBase& Test)
			{
				FString Name;
				if (!FParse::Value(FCommandLine::Get(), TEXT("TDGSave="), Name))
				{
					Test.AddError(TEXT("Falta -TDGSave=Nome, igual nas duas vezes."));
				}
				else if (Saves().FindSave().Save)
				{
					QueueReturn();
				}
				else
				{
					QueueFirstVisit();
				}
			}, 0.3f);
		}

		void QueueFirstVisit()
		{
			NewGame();
			Then([this](FAutomationTestBase&)
			{
				Body().GetHealth()->Damage(35.f);
				for (const TCHAR* Label : { TEXT("Foto_Esquerda"), TEXT("Foto_Direita"), TEXT("Chave_Arquivo"), TEXT("Lanterna"), TEXT("Bilhete_Copa") })
				{
					Find<ATDGInteractableActor>(Label).Interact(&Body());
				}
				Interface().OpenDocuments(&Card<UTDGDocumentDefinition>(TEXT("Foundation.Warning")));
				Interface().Close();
				Body().GetInventory()->Combine(SlotOf(TEXT("PhotoLeft")), SlotOf(TEXT("PhotoRight")));
				Body().GetInventory()->SetEquipped(SlotOf(TEXT("Flashlight")), true);
				Body().GetDocuments()->Add(Card<UTDGDocumentDefinition>(TEXT("Prototype.PhotoCode")));
				Find<ATDGOpening>(TEXT("Porta_Deposito")).Interact(&Body());
				Find<ATDGOpening>(TEXT("Porta_Arquivo")).Interact(&Body()); // Com a chave, este toque só destranca.
				ATDGDrawer& Drawer = Find<ATDGDrawer>(TEXT("Arquivo_Escritorio"));
				Drawer.FindComponentByClass<UTDGPuzzleComponent>()->Submit(TEXT("3816"), &Body());
				Drawer.Interact(&Body());
			});
			Then([this](FAutomationTestBase& Test)
			{
				Clock().Interact(&Body());
				Test.TestTrue(TEXT("Registrou"), Saves().HasRecord());
				UE_LOG(LogTDG, Display, TEXT("TDG_SAVE gravou"));
			}, 1.5f);
		}

		void QueueReturn()
		{
			Then([this](FAutomationTestBase&) { ExpectNewWorld(); Press(EKeys::Enter); });
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("A foto já combinada"), Count(TEXT("Photo")) == 1 && Count(TEXT("PhotoLeft")) == 0);
				Test.TestEqual(TEXT("A chave"), Count(TEXT("KeyArchive")), 1);
				Test.TestTrue(TEXT("A lanterna acesa"), Body().GetInventory()->GetEquipped() == &Card<UTDGItemDefinition>(TEXT("Flashlight")) && Body().FindComponentByClass<UTDGCarriedLightComponent>()->IsVisible());
				Test.TestTrue(TEXT("O bilhete já lido, e a pista"), Body().GetDocuments()->IsRead(&Card<UTDGDocumentDefinition>(TEXT("Foundation.Warning"))) && HasPaper(TEXT("Prototype.PhotoCode")));
				Test.TestEqual(TEXT("A vida"), Body().GetHealth()->GetHealth(), 65.f);
				Test.TestTrue(TEXT("A porta que ficou aberta"), Find<ATDGOpening>(TEXT("Porta_Deposito")).GetPortal()->IsOpen());
				Test.TestTrue(TEXT("A que foi destrancada, fechada"), Find<ATDGOpening>(TEXT("Porta_Arquivo")).GetLock()->IsFree() && !Find<ATDGOpening>(TEXT("Porta_Arquivo")).GetPortal()->IsOpen());
				Test.TestFalse(TEXT("e a que ninguém tocou, com o trinco"), Find<ATDGOpening>(TEXT("Porta_Saida")).GetLock()->IsFree());
				const ATDGDrawer& Drawer = Find<ATDGDrawer>(TEXT("Arquivo_Escritorio"));
				Test.TestTrue(TEXT("O cadeado resolvido, com a gaveta aberta"), Drawer.FindComponentByClass<UTDGPuzzleComponent>()->IsSolved() && Drawer.GetLock()->IsFree() && Drawer.IsOpen());
				Test.TestTrue(TEXT("Nada do que foi pego reaparece"), Find<ATDGWorldItem>(TEXT("Chave_Arquivo")).IsTaken() && Find<ATDGWorldItem>(TEXT("Lanterna")).IsTaken());
				Test.TestTrue(TEXT("Diante do relógio"), FVector::Dist2D(Body().GetActorLocation(), Clock().GetReturnPoint().GetLocation()) < 5.0);
				TDGSaveFile::Delete(Saves().GetFileName());
				UE_LOG(LogTDG, Display, TEXT("TDG_SAVE continuou"));
			});
		}
	};

	/** Cada câmera com o jogador nela, a ligação e as telas de início, pausa, registro e fim. Precisa de GPU e de -TDGShots. */
	struct FShotsOfMapScene : FTDGFoundationScene
	{
		void Shot(const FString& Which, float After = 0.4f)
		{
			FString Size;
			FParse::Value(FCommandLine::Get(), TEXT("TDGShotName="), Size);
			Then([Name = FString::Printf(TEXT("map%s-%s"), *Size, *Which)](FAutomationTestBase&) { TDGTakeShot(Name, true); }, After);
		}

		virtual void Start(FAutomationTestBase&) override
		{
			Shot(TEXT("start"), 1.5f);
			NewGame();
			Then([this](FAutomationTestBase&) { Stage.Creature->Destroy(); });
			Shot(TEXT("objective"), 0.5f);
			Then([this](FAutomationTestBase&) { StandBefore(Find(TEXT("Orelhao"))); });
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, { EKeys::E }); }, 0.5f);
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, {}); }, 0.1f);
			Tap(EKeys::Two);
			Shot(TEXT("phone"), 0.2f); // A frase dura pouco: com imagem, o jogo corre mais que o relógio.
			Tap(EKeys::E);
			struct FView { const TCHAR* Name; double X; double Y; float Yaw; };
			for (const FView& View : { FView{ TEXT("street-a"), 300, -200, 90 }, FView{ TEXT("street-b"), 1500, -250, 0 }, FView{ TEXT("reception"), 320, 260, 90 }, FView{ TEXT("office"), 830, 420, 180 },
				FView{ TEXT("archive"), 1580, 420, 0 }, FView{ TEXT("corridor-a"), 480, 750, 0 }, FView{ TEXT("corridor-b"), 1400, 740, 180 }, FView{ TEXT("deposit"), 1080, 1050, 180 }, FView{ TEXT("copa"), 445, 1010, -90 } })
			{
				Then([this, View](FAutomationTestBase&) { Stand(View.X, View.Y, View.Yaw); }, 0.2f);
				Shot(View.Name, 0.8f);
			}
			Tap(EKeys::E);
			Shot(TEXT("record"), 0.3f);

			// O cadeado: em foco, na tela, errado pelo mouse e aberto.
			Then([this](FAutomationTestBase&) { StandBefore(Find(TEXT("Arquivo_Escritorio"))); }, 3.f);
			Shot(TEXT("padlock"), 0.8f);
			Tap(EKeys::E);
			Shot(TEXT("puzzle"), 0.5f);

			// O cadeado abre no meio da tela, onde o cursor costuma estar: a roda do mouse vale sem mexer nele.
			Then([this](FAutomationTestBase&) { Point(*FindEntry<UTDGWheelEntry>(3), false); });
			Keys({ EKeys::Escape });
			Tap(EKeys::E);
			Then([this](FAutomationTestBase&) { Spin(*FindEntry<UTDGWheelEntry>(3), -1.f); }, 0.4f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestEqual(TEXT("Com o cursor parado, a roda do mouse gira o número debaixo dele"), Screen<UTDGCodeLockScreen>()->GetCode(), FString(TEXT("0009")));
				Spin(*FindEntry<UTDGWheelEntry>(3), 1.f);
			}, 0.1f);
			Then([this](FAutomationTestBase&) { Point(*FindEntry<UTDGWheelEntry>(2), true); });
			Then([this](FAutomationTestBase&) { Point(*FindEntry<UTDGWheelEntry>(2), true); }, 0.1f);
			Then([this](FAutomationTestBase&) { Roll(*FindEntry<UTDGWheelEntry>(0), 1.f); }, 0.1f);
			Then([this](FAutomationTestBase&) { Roll(*FindEntry<UTDGWheelEntry>(3), -1.f); }, 0.1f);
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("O clique e a roda do mouse giram a roda debaixo do cursor"), Screen<UTDGCodeLockScreen>()->GetCode(), FString(TEXT("1029"))); }, 0.1f);
			Then([this](FAutomationTestBase&) { Point(*Screen<UTDGCodeLockScreen>()->GetWidgetFromName(TEXT("PullCommand")), true); }, 0.1f);
			Shot(TEXT("puzzle-wrong"), 0.2f);
			Then([this](FAutomationTestBase& Test) { Test.TestEqual(TEXT("O clique em Puxar testa o número"), Screen<UTDGCodeLockScreen>()->GetNote().ToString(), FString(TEXT("Não é este número."))); });
			Keys({ EKeys::A, EKeys::A, EKeys::A, EKeys::Three, EKeys::Eight, EKeys::One, EKeys::Six, EKeys::Enter });
			Shot(TEXT("puzzle-solved"), 0.3f);
			Tap(EKeys::E);
			Shot(TEXT("drawer"), 1.2f);

			// A porta do arquivo, trancada e aberta.
			Then([this](FAutomationTestBase&) { StandBefore(Find(TEXT("Porta_Arquivo"))); }, 0.3f);
			Tap(EKeys::E);
			Shot(TEXT("door-locked"), 0.5f);
			Then([this](FAutomationTestBase&) { Find<ATDGWorldItem>(TEXT("Chave_Arquivo")).Interact(&Body()); Interface().OpenItems(); }, 0.3f);
			UntilObjectIsSeen();
			Shot(TEXT("items"));
			Then([this](FAutomationTestBase&) { Interface().Close(); StandBefore(Find(TEXT("Porta_Arquivo"))); }, 0.3f);
			Tap(EKeys::E);
			Shot(TEXT("door-unlocked"), 0.8f);
			Tap(EKeys::E);
			Shot(TEXT("door-open"), 1.2f);
			Tap(EKeys::P);
			Shot(TEXT("pause"), 0.5f);
			Keys({ EKeys::S, EKeys::Enter });
			Shot(TEXT("pause-ask"));
			Then([this](FAutomationTestBase&)
			{
				Saves().Forget();
				ExpectNewWorld();
				UGameplayStatics::OpenLevel(Stage.World, FName(TDGFoundationMapPackage));
			}, 0.4f);
			UntilNewWorld();
			Shot(TEXT("start-continue"), 1.5f);
			Then([this](FAutomationTestBase&) { ExpectNewWorld(); Press(EKeys::Enter); }, 0.4f);
			UntilNewWorld();
			Then([this](FAutomationTestBase&) { Find<ATDGInteractableActor>(TEXT("Pasta_32")).Interact(&Body()); Stand(1500, -300); }, 0.5f);
			Shot(TEXT("end"), 1.f);
			Then([this](FAutomationTestBase&) { TDGSaveFile::Delete(Saves().GetFileName()); }, 0.4f);
		}
	};

	/**
	 * Quanto custa cada tela, gravar e voltar. O modo de medição do jogo para quando ele pausa, por isso os
	 * quadros são gravados daqui, um CSV por momento em Saved/Benchmarks/telas. Precisa de GPU e não reprova nada.
	 */
	struct FScreenCostScene : FTDGFoundationScene
	{
		double StartedAt = 0.0;

		void Measure(const TCHAR* What)
		{
			Then([File = FString(What) + TEXT(".csv")](FAutomationTestBase&) { FCsvProfiler::Get()->BeginCapture(-1, FPaths::ProjectSavedDir() / TEXT("Benchmarks/telas"), File); }, 2.f);
			Then([](FAutomationTestBase&) { FCsvProfiler::Get()->EndCapture(); }, 5.f);
			Then([](FAutomationTestBase&) {}, 1.f); // O arquivo é escrito depois do último quadro.
		}

		static void LogMemory(const TCHAR* When)
		{
			UE_LOG(LogTDG, Display, TEXT("TDG_CUSTO %s: %d objetos, %.0f MB"), When, GUObjectArray.GetObjectArrayNumMinusAvailable(), FPlatformMemory::GetStats().UsedPhysical / 1048576.0);
		}

		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			Then([this](FAutomationTestBase&)
			{
				Stage.Player->ConsoleCommand(TEXT("t.MaxFPS 0"));
				Stage.Player->ConsoleCommand(TEXT("r.VSync 0"));
				Stage.Creature->Destroy();
				Stand(320, 260, 90);
				Body().GetHealth()->Damage(35.f);
				for (const TCHAR* Id : { TEXT("Photo"), TEXT("Flashlight"), TEXT("KeyArchive"), TEXT("KeyOld"), TEXT("Gauze") })
				{
					Body().GetInventory()->Add(Card<UTDGItemDefinition>(Id), 1);
				}
			});
			Measure(TEXT("1_fechado"));
			Then([this](FAutomationTestBase&) { Interface().OpenItems(); });
			Measure(TEXT("2_inventario"));
			Then([this](FAutomationTestBase&) { Interface().OpenInspection(Card<UTDGItemDefinition>(TEXT("Photo"))); });
			Measure(TEXT("3_inspecao_parada"));
			Then([](FAutomationTestBase&) { FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::D, FModifierKeysState(), 0, false, 0, 0)); });
			Measure(TEXT("4_inspecao_girando"));
			Then([this](FAutomationTestBase&) { FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::D, FModifierKeysState(), 0, false, 0, 0)); Interface().Close(); });
			Measure(TEXT("5_fechado_de_novo"));

			Then([](FAutomationTestBase&) { CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS); LogMemory(TEXT("antes de abrir 100 vezes")); });
			for (int32 Time = 0; Time < 100; ++Time)
			{
				Then([this](FAutomationTestBase&) { Interface().OpenItems(); Interface().OpenInspection(Card<UTDGItemDefinition>(TEXT("Photo"))); }, 0.02f);
				Then([this](FAutomationTestBase&) { Interface().Close(); }, 0.02f);
			}
			Then([](FAutomationTestBase&) { CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS); LogMemory(TEXT("depois")); });

			Then([this](FAutomationTestBase& Test)
			{
				const double Before = FPlatformTime::Seconds();
				Test.TestTrue(TEXT("Registrou"), Clock().Interact(&Body()).bDone);
				StartedAt = FPlatformTime::Seconds();
				UE_LOG(LogTDG, Display, TEXT("TDG_CUSTO gravar: %.1f ms"), (StartedAt - Before) * 1000.0);
				ExpectNewWorld();
				Saves().ReturnToRecord();
			}, 0.5f);
			UntilNewWorld();
			Then([this](FAutomationTestBase&)
			{
				UE_LOG(LogTDG, Display, TEXT("TDG_CUSTO voltar ao registro: %.1f s"), FPlatformTime::Seconds() - StartedAt);
				TDGSaveFile::Delete(Saves().GetFileName());
			}, 0.f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFoundationRecordTest, "TerraDaGaroa.Foundation.RecordByKeyboard", TDGTestFlags)

bool FTDGFoundationRecordTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGFoundationTest::FRecordByKeyboardScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFoundationQuitTest, "TDGLong.Foundation.QuitAndComeBack", TDGTestFlags)

bool FTDGFoundationQuitTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGFoundationTest::FQuitAndComeBackScene>(*this, TDGFoundationMapPackage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFoundationCostTest, "TDGLong.Foundation.ScreenCost", TDGTestFlags)

bool FTDGFoundationCostTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGFoundationTest::FScreenCostScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFoundationShotsTest, "TDGLong.Foundation.MapShots", TDGTestFlags)

bool FTDGFoundationShotsTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGFoundationTest::FShotsOfMapScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
