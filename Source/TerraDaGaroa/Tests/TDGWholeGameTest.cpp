// Terra da Garoa

#include "Environment/TDGDrawer.h"
#include "Environment/TDGLockComponent.h"
#include "Environment/TDGWorldItem.h"
#include "Health/TDGHealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Tests/TDGFoundationScene.h"
#include "Tests/TDGVisitor.h"
#include "UI/TDGCodeLockScreen.h"
#include "UI/TDGDocumentsScreen.h"
#include "UI/TDGEndScreen.h"
#include "UI/TDGHudWidget.h"
#include "UI/TDGInspectionScreen.h"
#include "UI/TDGInventoryScreen.h"
#include "UI/TDGStartScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGWholeGameTest
{
	/**
	 * A demonstração inteira, da rua à rua, só pelo teclado e com a criatura solta. Quem joga não vê
	 * onde ela está: escolhe o passo pelo que ouve dela, como uma pessoa. Tudo o que ele sabe vem da
	 * tela, até o número do cadeado.
	 */
	struct FWholeGameScene : FTDGFoundationScene
	{
		/** Deixa-se pegar depois do registro, para a partida passar pela captura e pela volta. */
		bool bGetsCaught = false;

		/** Cada semente é uma sorte. Ser pego não é defeito: quem quer terminar inteiro tenta a próxima. */
		int32 Seed = 1;
		int32 LastSeed = 16;

		FTDGCarefulEar Ear;
		FString Number;
		int32 End = 0;

		/** O que ele estava fazendo, para o relatório. */
		const TCHAR* Doing = TEXT("");

		const ATDGOpening& Archive() const { return Find<ATDGOpening>(TEXT("Porta_Arquivo")); }
		const ATDGDrawer& Drawer() const { return Find<ATDGDrawer>(TEXT("Arquivo_Escritorio")); }
		FString Message() const { return Interface().GetHud()->GetMessage().ToString(); }
		FString Room() const { return Stage.GetRoom(Body().GetActorLocation())->GetDisplayName().ToString(); }

		void Check(const TCHAR* What, TFunction<bool()> Condition)
		{
			Then([What, Condition = MoveTemp(Condition)](FAutomationTestBase& Test) { Test.TestTrue(What, Condition()); });
		}

		/** Verdadeiro ao chegar. Com ela à escuta, espera parado. */
		bool WalkByEar(const FVector2D& Point, const TCHAR* Where)
		{
			Doing = Where;
			Ear.ListenTo(*Stage.World, Body());
			bHeardHer |= Ear.Step->Time > 0.0;
			const TOptional<ETDGGait> Gait = Ear.ChooseGait();
			if (!Gait)
			{
				Hands.HoldOnly(*Stage.Player, {});
				return false;
			}
			return Hands.WalkTo(*Stage.Player, Point, *Gait);
		}

		/** Anda por estes pontos, em cm, desviando dos móveis. */
		void Go(const TCHAR* Where, std::initializer_list<FVector2D> Way)
		{
			for (const FVector2D& Point : Way)
			{
				Until(Where, [this, Point, Where]() { return WalkByEar(Point, Where); }, 90.f);
			}
			Then([this](FAutomationTestBase&) { Hands.HoldOnly(*Stage.Player, {}); }, 0.f);
		}

		/** Vira-se para o objeto, espera o texto dele e aperta E, pisando leve. */
		void Use(const TCHAR* Label, const TCHAR* Expected, TFunction<bool()> Condition)
		{
			Until(Label, [this, Label]() { Doing = Label; return Hands.Use(*Stage.Player, Find(Label), ETDGGait::Soft); }, 20.f);
			Until(Expected, MoveTemp(Condition));
		}

		/** Se ela já não a abriu. */
		void OpenDoor(const TCHAR* Label)
		{
			Until(Label, [this, Label]()
			{
				Doing = Label;
				const ATDGOpening& Door = Find<ATDGOpening>(Label);
				const bool bIsOpen = !Hands.IsPressing() && Door.GetPortal()->IsOpen();
				return bIsOpen || Hands.Use(*Stage.Player, Door, ETDGGait::Soft);
			}, 20.f);
			Until(TEXT("a porta parar"), [this, Label]() { return !Find<ATDGOpening>(Label).IsActorTickEnabled(); });
		}

		void OpenBag()
		{
			Tap(EKeys::Tab);
			Until(TEXT("o inventário abrir"), [this]() { return Screen<UTDGInventoryScreen>() != nullptr; });
		}

		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			QueueGame();
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const UTDGHealthComponent& Life = *Body().GetHealth();
			const bool bCaught = !bGetsCaught && !Saves().IsLeaving() && Life.GetHealth() < Life.GetMaxHealth();
			const bool bOver = bCaught || FTDGFoundationScene::Tick(Test);
			return bOver && !PlayAgain(Test, bCaught);
		}

		/** Uma partida acabou. Verdadeiro se começou outra. */
		virtual bool PlayAgain(FAutomationTestBase& Test, bool bCaught)
		{
			if (!bCaught)
			{
				return false;
			}
			if (Seed == LastSeed)
			{
				Test.AddError(TEXT("Jogando de ouvido, foi pego em todas as partidas."));
				return false;
			}
			StartNext();
			return true;
		}

		void StartNext()
		{
			++Seed;
			DropSteps();
			ExpectNewWorld();
			Saves().StartOver();
			UntilNewWorld();
			QueueGame();
		}

		void QueueGame()
		{
			QueueSeed();
			QueuePhoto();
			QueueKey();
			QueueRecord();
			if (bGetsCaught)
			{
				QueueCaptures();
			}
			QueueReturn();
		}

		/** Tira toda a sorte da semente, até o lugar onde ela começa. Ainda parada, ela não sorteou nada. */
		void QueueSeed()
		{
			Then([this](FAutomationTestBase&)
			{
				static const TCHAR* const Starts[] = { TEXT("Inicio_Deposito"), TEXT("Inicio_Escritorio"), TEXT("Inicio_Corredor") };
				Stage.Creature->SetActorLocation(Find(Starts[Seed % 3]).GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
				Stage.Mind->SetSeed(Seed);
				Stage.Sound->SetSeed(Seed);
			});
		}

		/** Passos 1 a 8. */
		void QueuePhoto()
		{
			Check(TEXT("1. Começa na rua, sabendo o que procurar"), [this]() { return Room() == TEXT("rua") && Message().Contains(TEXT("Encontre a pasta")); });
			Go(TEXT("chegar à porta"), { FVector2D(300, -110) });
			OpenDoor(TEXT("Porta_Rua"));
			Go(TEXT("entrar"), { FVector2D(300, 120), FVector2D(240, 330) });
			Check(TEXT("2. Entrou no prédio"), [this]() { return Room() == TEXT("recepção"); });
			Use(TEXT("Aviso_Balcao"), TEXT("3. o aviso abrir"), [this]() { return Screen<UTDGDocumentsScreen>() != nullptr; });
			Keys({ EKeys::Escape });
			OpenBag();
			Keys({ EKeys::Q });
			Check(TEXT("4. O aviso está nos documentos"), [this]() { return Screen<UTDGDocumentsScreen>() && Screen<UTDGDocumentsScreen>()->GetShown() == &Card<UTDGDocumentDefinition>(TEXT("Foundation.Notice")); });
			Keys({ EKeys::Tab });
			Go(TEXT("ir à outra ponta do balcão"), { FVector2D(340, 330) });
			Use(TEXT("Foto_Esquerda"), TEXT("5. pegar a primeira metade"), [this]() { return Count(TEXT("PhotoLeft")) == 1; });
			Go(TEXT("ir ao depósito"), { FVector2D(450, 340), FVector2D(450, 520), FVector2D(450, 740), FVector2D(1000, 740), FVector2D(1000, 800) });
			OpenDoor(TEXT("Porta_Deposito"));
			Go(TEXT("chegar às caixas"), { FVector2D(1000, 1000), FVector2D(960, 1060), FVector2D(705, 1060) });
			Use(TEXT("Foto_Direita"), TEXT("5. pegar a segunda metade"), [this]() { return Count(TEXT("PhotoRight")) == 1; });

			OpenBag();
			Keys({ EKeys::Enter, EKeys::D, EKeys::Enter, EKeys::D, EKeys::Enter });
			Check(TEXT("6. As metades viraram uma foto"), [this]() { return Count(TEXT("Photo")) == 1 && Count(TEXT("PhotoLeft")) + Count(TEXT("PhotoRight")) == 0; });
			Keys({ EKeys::Enter, EKeys::Enter });
			Check(TEXT("7. Olha a foto de perto"), [this]() { return Screen<UTDGInspectionScreen>() != nullptr; });
			Hold(EKeys::D, 1.38f); // Meia-volta.
			Keys({ EKeys::E, EKeys::E, EKeys::E, EKeys::Enter });
			Then([this](FAutomationTestBase& Test)
			{
				Number = Screen<UTDGInspectionScreen>() ? FindDigits(Screen<UTDGInspectionScreen>()->GetFinding()) : FString();
				Test.TestTrue(TEXT("8. O verso tem um número, e ele fica anotado"), Number.Len() == 4 && HasPaper(TEXT("Prototype.PhotoCode")));
			});
			Keys({ EKeys::Escape, EKeys::Tab });
		}

		/** Passos 9 a 11. No caminho, a janela do 14. */
		void QueueKey()
		{
			Go(TEXT("ir ao escritório"), { FVector2D(960, 1060), FVector2D(1000, 1000), FVector2D(1000, 740), FVector2D(800, 740), FVector2D(800, 700) });
			OpenDoor(TEXT("Porta_Escritorio"));
			Go(TEXT("chegar à gaveta"), { FVector2D(800, 480), FVector2D(740, 300), FVector2D(735, 130) });
			Use(TEXT("Arquivo_Escritorio"), TEXT("o cadeado aparecer"), [this]() { return Screen<UTDGCodeLockScreen>() != nullptr; });
			Then([this](FAutomationTestBase&)
			{
				for (const TCHAR Digit : Number)
				{
					Press(GetDigitKey(Digit));
				}
				Press(EKeys::Enter);
			});
			Check(TEXT("9. O número abriu o cadeado"), [this]() { return Drawer().GetLock()->IsFree() && !Interface().IsOpen(); });
			Use(TEXT("Arquivo_Escritorio"), TEXT("a gaveta abrir"), [this]() { return Drawer().IsOpen(); });
			Use(TEXT("Chave_Arquivo"), TEXT("10. pegar a chave"), [this]() { return Count(TEXT("KeyArchive")) == 1; });

			Go(TEXT("ir à janela"), { FVector2D(840, 110) });
			Then([this](FAutomationTestBase&) { Dry = Stage.Sound->GetBackground(Body().GetActorLocation()); });
			OpenDoor(TEXT("Janela_Escritorio"));
			Check(TEXT("14. Com a janela aberta, a chuva entra e abafa os passos"), [this]() { return Stage.Sound->GetBackground(Body().GetActorLocation()) > Dry + 1.f; });

			Go(TEXT("ir ao arquivo"), { FVector2D(760, 200), FVector2D(760, 480), FVector2D(800, 520), FVector2D(800, 740), FVector2D(1650, 740), FVector2D(1650, 700) });
			Use(TEXT("Porta_Arquivo"), TEXT("11. a chave destrancar o arquivo"), [this]() { return Archive().GetLock()->IsFree() && Message() == TEXT("Você destrancou a porta."); });
		}

		/** Passo 12. Com ela atrás do jogador, o relógio recusa, e ele tenta de novo. */
		void QueueRecord()
		{
			Go(TEXT("ir à copa"), { FVector2D(1650, 740), FVector2D(300, 740), FVector2D(300, 800) });
			OpenDoor(TEXT("Porta_Copa"));
			if (bGetsCaught)
			{
				Go(TEXT("chegar à pia"), { FVector2D(300, 1000), FVector2D(430, 1020), FVector2D(420, 1280) });
				Use(TEXT("Curativo_Copa"), TEXT("pegar o curativo"), [this]() { return Count(TEXT("Gauze")) == 1; });
				Go(TEXT("voltar da pia"), { FVector2D(430, 1020) });
			}
			Go(TEXT("chegar ao relógio"), { FVector2D(300, 1000), FVector2D(445, 1010) });
			Until(TEXT("12. bater o ponto"), [this]()
			{
				const bool bPressed = Hands.Use(*Stage.Player, Clock(), ETDGGait::Soft);
				return bPressed && Saves().HasRecord();
			}, 60.f);
		}

		/** Passos 15 e 16: faz barulho no corredor, sem fugir, até ela o derrubar, e volta do relógio. */
		void QueueCaptures()
		{
			Go(TEXT("voltar ao corredor"), { FVector2D(300, 1000), FVector2D(300, 740) });
			Then([this](FAutomationTestBase&) { HealthBefore = Body().GetHealth()->GetHealth(); });
			Until(TEXT("15. ela pegá-lo"), [this]()
			{
				RunAround();
				return Body().GetHealth()->GetHealth() < HealthBefore;
			}, 90.f);
			Check(TEXT("15. Ser pego custa 40"), [this]() { return Body().GetHealth()->GetHealth() == HealthBefore - 40.f; });
			Until(TEXT("ela soltá-lo"), [this]() { return !Interface().IsBlocked(); });
			OpenBag();
			Until(TEXT("escolher o curativo"), [this]() { return Choose(TEXT("Gauze")); });
			Keys({ EKeys::Enter, EKeys::Enter });
			Check(TEXT("16. O curativo devolve parte da vida, e se gasta"), [this]() { return Body().GetHealth()->GetHealth() > HealthBefore - 40.f && Count(TEXT("Gauze")) == 0; });
			Keys({ EKeys::Tab }); // Curar não fecha o inventário: o efeito se vê no monitor.
			Check(TEXT("16. e o jogo volta"), [this]() { return !Interface().IsOpen() && !Interface().IsBlocked(); });
			Until(TEXT("ela derrubá-lo"), [this]()
			{
				RunAround();
				return Body().GetHealth()->IsDead();
			}, 150.f);
			Then([this](FAutomationTestBase&)
			{
				Hands.HoldOnly(*Stage.Player, {});
				ExpectNewWorld();
			}, 0.f);
			UntilNewWorld();
			QueueSeed();
			Check(TEXT("16. Volta do relógio, inteiro e livre"), [this]()
			{
				return Body().GetHealth()->GetHealth() == HealthBefore && !Interface().IsBlocked() && FVector::Dist2D(Body().GetActorLocation(), Clock().GetReturnPoint().GetLocation()) < 5.0;
			});
			Check(TEXT("16. com o que tinha, e o arquivo destrancado"), [this]()
			{
				return Count(TEXT("Photo")) == 1 && Count(TEXT("Gauze")) == 1 && HasPaper(TEXT("Prototype.PhotoCode")) && Drawer().IsOpen() && Drawer().IsEmpty() && Archive().GetLock()->IsFree();
			});
		}

		/** Leva a seleção até este item, uma tecla por quadro. Verdadeiro ao chegar. */
		bool Choose(const TCHAR* Id)
		{
			const int32 Now = Screen<UTDGInventoryScreen>()->GetSelectedSlot();
			const int32 Wanted = SlotOf(Id);
			if (Now != Wanted)
			{
				const bool bSameColumn = Now % 2 == Wanted % 2;
				Press(!bSameColumn ? (Wanted % 2 ? EKeys::D : EKeys::A) : Wanted > Now ? EKeys::S : EKeys::W);
			}
			return Now == Wanted;
		}

		void RunAround()
		{
			static const FVector2D Ends[] = { FVector2D(500, 740), FVector2D(1100, 740) };
			End += Hands.WalkTo(*Stage.Player, Ends[End % 2], ETDGGait::Run, 60.0) ? 1 : 0;
		}

		/** Passos 17 e 18, e o fim. */
		void QueueReturn()
		{
			Go(TEXT("sair da copa"), { FVector2D(300, 1010) });
			OpenDoor(TEXT("Porta_Copa"));
			Go(TEXT("voltar ao arquivo"), { FVector2D(300, 740), FVector2D(1650, 740), FVector2D(1650, 700) });
			OpenDoor(TEXT("Porta_Arquivo"));
			Go(TEXT("chegar à mesa"), { FVector2D(1650, 480), FVector2D(1645, 300) });
			Use(TEXT("Pasta_32"), TEXT("17. a pasta abrir"), [this]() { return Screen<UTDGDocumentsScreen>() != nullptr; });
			Keys({ EKeys::Escape });
			Check(TEXT("17. Com a pasta, o objetivo é outro"), [this]() { return HasPaper(TEXT("Foundation.Folder")) && Message().Contains(TEXT("Volte para a rua")); });
			Go(TEXT("ir à saída"), { FVector2D(1650, 110) });
			Use(TEXT("Porta_Saida"), TEXT("o trinco correr"), [this]() { return Find<ATDGOpening>(TEXT("Porta_Saida")).GetLock()->IsFree(); });
			OpenDoor(TEXT("Porta_Saida"));
			Until(TEXT("18. o final aparecer na rua"), [this]() { return Screen<UTDGEndScreen>() || (Hands.WalkTo(*Stage.Player, FVector2D(1650, -300), ETDGGait::Walk), false); }, 20.f);
			Then([this](FAutomationTestBase& Test)
			{
				const UTDGHealthComponent& Life = *Body().GetHealth();
				Test.TestTrue(TEXT("13. Ouviu a criatura no caminho"), bHeardHer);
				Test.TestTrue(TEXT("Quem não quer ser pego pode terminar inteiro"), bGetsCaught || Life.GetHealth() == Life.GetMaxHealth());
				TDGSaveFile::Delete(Saves().GetFileName());
			});
		}

		bool bHeardHer = false;
		float Dry = 0.f;
		float HealthBefore = 0.f;
	};

	struct FCaughtScene : FWholeGameScene
	{
		FCaughtScene() { bGetsCaught = true; }
	};

	/**
	 * Quantas partidas de ouvido terminam sem um arranhão, e onde as outras param. É a medida de dificuldade
	 * do mapa, e por isso fica fora da suíte. Uso: -TDGFrom=1 -TDGCount=10, em mais de um processo.
	 */
	struct FUnseenRateScene : FWholeGameScene
	{
		FString Cause;

		virtual void Start(FAutomationTestBase& Test) override
		{
			int32 Count = 10;
			FParse::Value(FCommandLine::Get(), TEXT("TDGFrom="), Seed);
			FParse::Value(FCommandLine::Get(), TEXT("TDGCount="), Count);
			LastSeed = Seed + Count - 1;
			FWholeGameScene::Start(Test);
			Watch();
		}

		virtual bool ArriveInNewWorld() override
		{
			Watch();
			return FWholeGameScene::ArriveInNewWorld();
		}

		/** O último ruído dele que ela ouviu. */
		void Watch()
		{
			Cause = TEXT("nada");
			Stage.Sound->OnJudged.AddLambda([this](const FTDGNoise& Noise, const FTDGSoundSum& Sum)
			{
				if (Sum.GetMargin() > 0.f && Noise.Kind != ETDGNoiseKind::EnemyStep)
				{
					Cause = FString::Printf(TEXT("%s@%.0f"), *StaticEnum<ETDGNoiseKind>()->GetNameStringByValue(static_cast<int64>(Noise.Kind)), Stage.World->GetTimeSeconds());
				}
			});
		}

		virtual bool PlayAgain(FAutomationTestBase& Test, bool bCaught) override
		{
			Test.AddInfo(FString::Printf(TEXT("PARTIDA semente=%d fim=%s tempo=%.0f lugar=%s fazendo=%s ouviu=%s"), Seed, bCaught ? TEXT("pego") : Screen<UTDGEndScreen>() ? TEXT("inteiro") : TEXT("parado"),
				Stage.World->GetTimeSeconds(), *Room(), Doing, *Cause));
			if (Seed == LastSeed)
			{
				return false;
			}
			StartNext();
			return true;
		}
	};

	/** Sem a pasta não há final, e com ela, quem chega preso só o vê depois de solto. Dele se sai para a tela de início. */
	struct FEndScene : FTDGFoundationScene
	{
		virtual void Start(FAutomationTestBase&) override
		{
			NewGame();
			Then([this](FAutomationTestBase& Test)
			{
				Stage.Creature->Destroy();
				Test.TestTrue(TEXT("Ao começar, a tela diz o que procurar"), Interface().GetHud()->GetMessage().ToString().Contains(TEXT("Encontre a pasta")));
				Stand(300, 300);
			});
			Then([this](FAutomationTestBase&) { Stand(300, -300); }, 0.2f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("Sem a pasta, a rua é só a rua"), Interface().IsOpen());
				Stand(1650, 200);
				Find<ATDGInteractableActor>(TEXT("Pasta_32")).Interact(&Body());
			}, 0.2f);
			Then([this](FAutomationTestBase&) { Stand(300, -75); }, 0.2f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("O alcance das mãos chega antes do corpo, e não conta"), Interface().IsOpen());
				Interface().Block(Body());
				Stand(300, -300);
			}, 0.2f);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestFalse(TEXT("Preso na chegada, o final espera"), Interface().IsOpen());
				Interface().Unblock(Body());
				Test.TestTrue(TEXT("e aparece quando ele é solto"), Screen<UTDGEndScreen>() && Stage.World->IsPaused());
				Test.TestEqual(TEXT("Daqui, ou se volta ao início, ou se sai"), ReadChoices(), TArray<FString>{ TEXT("Voltar ao início"), TEXT("Sair do jogo") });
			}, 0.2f);
			Keys({ EKeys::Escape, EKeys::Tab, EKeys::P });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestNotNull(TEXT("Não há jogo atrás desta tela para onde voltar"), Screen<UTDGEndScreen>());
				ExpectNewWorld();
				Press(EKeys::Enter);
			});
			UntilNewWorld();
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("De novo na tela de início, sem nada da outra partida"), Screen<UTDGStartScreen>() && !Saves().HasStarted() && Body().GetDocuments()->GetDocuments().IsEmpty());
			}, 0.3f);
		}
	};

	/** Do orelhão da rua, o telefone do depósito chama a criatura. As telas novas acompanham a ligação. */
	struct FPhoneScene : FTDGFoundationScene
	{
		FString Prompt() const { return Interface().GetHud()->GetPrompt().ToString(); }
		const ATDGPrototypePayphone& Payphone() const { return Find<ATDGPrototypePayphone>(TEXT("Orelhao")); }

		/** O ramal deste lugar, lido no bilhete da recepção. */
		FString ReadExtension(const TCHAR* Place) const
		{
			TArray<FString> Lines;
			Card<UTDGDocumentDefinition>(TEXT("Foundation.Extensions")).Pages[0].ToString().ParseIntoArrayLines(Lines);
			const FString* Line = Lines.FindByPredicate([Place](const FString& Text) { return Text.Contains(Place); });
			return Line ? FindDigits(FText::FromString(*Line)) : FString();
		}

		virtual void Start(FAutomationTestBase& Test) override
		{
			NewGame();
			Then([this](FAutomationTestBase&)
			{
				Stage.Respawn(FVector2D(960, 460), 1);
				StandBefore(Payphone());
			});
			Until(TEXT("o orelhão entrar em foco"), [this]() { return Prompt() == TEXT("Usar o orelhão"); });
			Tap(EKeys::E);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Com o fone na mão, a tela ensina a discar e a largar"), Prompt() == TEXT("Largar o fone") && Interface().GetHud()->GetMessage().ToString().Contains(TEXT("discam o ramal")));
			}, 0.2f);
			Tap(EKeys::Tab);
			Then([this](FAutomationTestBase& Test) { Test.TestTrue(TEXT("Nenhum menu abre por cima da ligação"), !Interface().IsOpen() && Payphone().IsInUse()); }, 0.2f);
			const FString Extension = ReadExtension(TEXT("Depósito"));
			Test.TestEqual(TEXT("O bilhete traz o ramal do depósito"), Extension.Len(), ATDGPrototypePayphone::ExtensionDigits);
			for (const TCHAR Digit : Extension)
			{
				Tap(GetDigitKey(Digit));
			}
			Then([this, Extension](FAutomationTestBase& Test) { Test.TestEqual(TEXT("A tela mostra o que foi discado"), Interface().GetHud()->GetMessage().ToString(), TEXT("Ramal ") + Extension); });
			Until(TEXT("o telefone do depósito tocar"), [this]() { return Payphone().GetCall().GetState() == ETDGCallState::Ringing; }, 20.f);
			Until(TEXT("ela ir atender"), [this]() { return FVector::Dist2D(Stage.Creature->GetActorLocation(), Find(TEXT("Telefone_Servico")).GetActorLocation()) < 200.0; }, 40.f);
			Tap(EKeys::E);
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Largar o fone devolve a câmera, o texto e os menus"), !Payphone().IsInUse() && Stage.Player->GetViewTarget() == &Find(TEXT("Cam_Rua_A")) && !Prompt().IsEmpty() && Interface().OpenItems());
				Interface().Close();
			}, 0.3f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWholeGameTest, "TerraDaGaroa.Foundation.WholeGameUnseen", TDGTestFlags)

bool FTDGWholeGameTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGWholeGameTest::FWholeGameScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWholeGameCaughtTest, "TerraDaGaroa.Foundation.WholeGameCaught", TDGTestFlags)

bool FTDGWholeGameCaughtTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGWholeGameTest::FCaughtScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGUnseenRateTest, "TDGLong.Foundation.UnseenRate", TDGTestFlags)

bool FTDGUnseenRateTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGWholeGameTest::FUnseenRateScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGEndTest, "TerraDaGaroa.Foundation.EndNeedsTheFolder", TDGTestFlags)

bool FTDGEndTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGWholeGameTest::FEndScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFoundationPhoneTest, "TerraDaGaroa.Foundation.PhoneCallsCreature", TDGTestFlags)

bool FTDGFoundationPhoneTest::RunTest(const FString& Parameters)
{
	TDGPlayFoundation<TDGWholeGameTest::FPhoneScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
