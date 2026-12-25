// Terra da Garoa

#include "Camera/CameraActor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Prototype/TDGMatchRecorder.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Prototype/TDGPrototypeTV.h"
#include "Tests/TDGCreatureSeries.h"
#include "Tests/TDGKeyboardPlayer.h"
#include "Weather/TDGWeatherActor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureRecordTest
{
	/**
	 * Os dois arquivos que o teste com jogadores usa. Três partidas com um fim cada, sabendo de
	 * antemão o que precisa estar escrito: ganhou na chuva, foi pego no seco e recomeçou no meio.
	 */
	struct FRecordSeries : public FTDGMatchSeries
	{
		// Uma pasta por processo, porque a suíte roda em vários ao mesmo tempo.
		const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir()) / FString::Printf(TEXT("criatura-%u"), FPlatformProcess::GetCurrentProcessId());
		FString SummaryFile;
		FString EventsFile;
		TWeakObjectPtr<ATDGPrototypeMatch> Now;
		FTDGKeyboardPlayer Hands;
		int32 Step = 0;
		int32 Frame = 0;
		int32 Events = 0;

		FRecordSeries()
		{
			Seeds = { 7, 7, 7, 7 }; // Na quarta, os arquivos são conferidos.
			bRaining = true;
		}

		void GoTo(int32 Next)
		{
			Step = Next;
			Frame = 0;
		}

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Now != &Match)
			{
				Now = &Match;
				GoTo(0);
				if (Current < 3)
				{
					Match.GetRecorder().SetFolder(Folder);
					SummaryFile = Match.GetRecorder().GetSummaryFile();
					EventsFile = Match.GetRecorder().GetEventsFile();
				}
			}
			++Frame;
			Hands.Tick(Match.GetWorld()->GetDeltaSeconds());

			bool bDone = false;
			switch (Current)
			{
			case 0:
				bDone = WinInTheRain(Test, Match, Player);
				TDGSetNextWeather(false);
				break;
			case 1:
				bDone = GetCaught(Test, Match, *Player.GetPawn());
				break;
			case 2:
				if (Frame == 1)
				{
					Match.GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::EnemyAlert, FVector(300, 9000, 90), nullptr);
				}
				bDone = Match.GetSeconds() > 1.f; // A série recomeça a partida, como a tecla R.
				Events += bDone ? 1 : 0; // A linha do fim, que só entra ao recomeçar.
				break;
			default:
				CheckFiles(Test);
				return true;
			}
			Events += bDone ? Match.GetRecorder().GetEvents().Num() : 0;
			return bDone;
		}

		bool WinInTheRain(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player)
		{
			UWorld& World = *Match.GetWorld();
			UTDGSoundSubsystem& Sound = *World.GetSubsystem<UTDGSoundSubsystem>();
			APawn* Body = Player.GetPawn();
			ATDGPrototypeOpening& Window = *TDGFindOpening(World, TEXT("Janela_Corredor"));
			const FTDGMatchCounters& Counters = Match.GetRecorder().GetCounters();
			const auto Teleport = [Body](double Y) { Body->SetActorLocation(FVector(300, Y, 90), false, nullptr, ETeleportType::TeleportPhysics); };
			if (Match.GetSeconds() > 40.f)
			{
				Test.AddError(FString::Printf(TEXT("A partida na chuva parou no passo %d."), Step));
				return true;
			}

			switch (Step)
			{
			case 0:
				// Ela no corredor. A janela que ele abre põe 7 m de chuva ali.
				Match.GetMind()->GetPawn()->SetActorLocation(FVector(900, 200, 90), false, nullptr, ETeleportType::TeleportPhysics);
				Sound.MakeNoise(ETDGNoiseKind::SoftStep, FVector(300, -500, 90), Body);
				Test.TestTrue(TEXT("Longe demais não é encoberto nem ouvido"), Counters.NoisesCovered == 0 && Counters.NoisesHeard == 0);
				Sound.MakeNoise(ETDGNoiseKind::Door, TDGFindOpening(World, TEXT("Porta_Escritorio"))->GetPortal()->GetComponentLocation(), Match.GetMind()->GetPawn());
				Test.TestTrue(TEXT("A porta que ela abre não conta para ele"), Counters.DoorsOpened + Counters.DoorsClosed == 0);
				Window.Interact(Body);
				Sound.MakeNoise(ETDGNoiseKind::Step, FVector(1150, 200, 90), Body);
				Test.TestTrue(TEXT("A chuva encobriu a janela e o passo dele"), Counters.NoisesCovered == 2 && Counters.NoisesHeard == 0);
				Sound.MakeNoise(ETDGNoiseKind::RunStep, FVector(1150, 200, 90), Body);
				Test.TestTrue(TEXT("mas não a corrida"), Counters.NoisesCovered == 2 && Counters.NoisesHeard == 1);
				TActorIterator<ATDGPrototypeTV>(&World)->Interact(Body);
				GoTo(1);
				break;
			case 1:
				// Anda um pouco no passo leve e, ainda nele, fecha a janela.
				Hands.WalkTowards(Player, 0.f, ETDGGait::Soft);
				if (Counters.Soft > 0.2f && Window.CanInteract())
				{
					Window.Interact(Body);
					Hands.HoldOnly(Player, {});
					GoTo(2);
				}
				break;
			case 2:
			{
				// Corre um pouco antes do trovão e mais um pouco durante ele. Aí bate a porta, ainda correndo.
				const bool bThunder = Match.GetWeather()->IsThundering();
				if (bThunder ? Counters.RunInThunder < 0.5f : Counters.Run < 0.3f)
				{
					Hands.WalkTowards(Player, bThunder ? 0.f : 180.f, ETDGGait::Run);
					break;
				}
				if (bThunder)
				{
					TDGFindOpening(World, TEXT("Porta_Rua"))->Interact(Body);
					GoTo(3);
				}
				Hands.HoldOnly(Player, {});
				break;
			}
			case 3:
				// Espera o trovão acabar e a porta se fechar sozinha, para os dois ficarem no registro. Entra, já com o documento, e volta à rua.
				if (Match.GetWeather()->IsThundering() || TDGFindOpening(World, TEXT("Porta_Rua"))->GetPortal()->IsOpen())
				{
					Frame = 0;
				}
				else if (Frame == 1)
				{
					Match.GetDocument()->Interact(Body);
					Teleport(200.0);
				}
				else if (Frame == 5)
				{
					Teleport(-200.0);
				}
				break;
			}
			return Match.GetState() == ETDGMatchState::Won;
		}

		bool GetCaught(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, APawn& Body)
		{
			const FVector Her = Match.GetMind()->GetPawn()->GetActorLocation();
			if (Frame == 1)
			{
				Match.GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(ETDGNoiseKind::RunStep, Her + FVector(100, 0, 0), &Body);
			}
			if (Match.GetState() == ETDGMatchState::Playing && Match.GetMind()->GetState() != ETDGEnemyState::Attack)
			{
				Body.SetActorLocation(Her + Match.GetMind()->GetPawn()->GetActorForwardVector() * 64.0, false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Match.GetSeconds() > 20.f)
			{
				Test.AddError(TEXT("Colado nela por 20 s, e ela não o pegou."));
				return true;
			}
			return Match.GetState() == ETDGMatchState::Caught;
		}

		static TArray<TArray<FString>> Load(const FString& File)
		{
			TArray<FString> Lines;
			FFileHelper::LoadFileToStringArray(Lines, *File);
			TArray<TArray<FString>> Rows;
			for (const FString& Line : Lines)
			{
				if (!Line.IsEmpty())
				{
					Line.ParseIntoArray(Rows.AddDefaulted_GetRef(), TEXT(";"), false);
				}
			}
			return Rows;
		}

		void CheckFiles(FAutomationTestBase& Test)
		{
			const TArray<TArray<FString>> Rows = Load(SummaryFile);
			const TArray<TArray<FString>> EventRows = Load(EventsFile);
			IFileManager::Get().DeleteDirectory(*Folder, false, true);

			if (!Test.TestEqual(TEXT("Um cabeçalho e uma linha por partida"), Rows.Num(), 4))
			{
				return;
			}
			for (const TArray<FString>& Row : Rows)
			{
				Test.TestEqual(TEXT("Toda linha tem as colunas do cabeçalho"), Row.Num(), Rows[0].Num());
			}
			const auto Cell = [&Rows](int32 Match, const TCHAR* Column)
			{
				const int32 Index = Rows[0].Find(Column);
				return Rows[Match].IsValidIndex(Index) ? Rows[Match][Index] : TEXT("não existe");
			};
			const auto Number = [&Cell](int32 Match, const TCHAR* Column) { return FCString::Atoi(*Cell(Match, Column)); };

			struct FExpected
			{
				int32 Match;
				const TCHAR* Column;
				const TCHAR* Value;
			};
			const FExpected Cells[] = {
				{ 1, TEXT("build"), TEXT("editor") },
				{ 1, TEXT("semente"), TEXT("7") },
				{ 1, TEXT("clima"), TEXT("chuva") },
				{ 1, TEXT("fim"), TEXT("ganhou") },
				{ 1, TEXT("documento"), TEXT("1") },
				{ 1, TEXT("portas_abertas"), TEXT("1") },
				{ 1, TEXT("portas_fechadas"), TEXT("0") },
				{ 1, TEXT("janela_aberta"), TEXT("1") },
				{ 1, TEXT("janela_fechada"), TEXT("1") },
				{ 1, TEXT("com_cuidado"), TEXT("1") },
				{ 1, TEXT("batidas"), TEXT("1") },
				{ 1, TEXT("tv_ligada"), TEXT("1") },
				{ 1, TEXT("trovoes"), TEXT("1") },
				{ 1, TEXT("aberturas_no_trovao"), TEXT("1") },
				{ 2, TEXT("clima"), TEXT("seco") },
				{ 2, TEXT("fim"), TEXT("pego") },
				{ 2, TEXT("documento"), TEXT("0") },
				{ 2, TEXT("encontroes"), TEXT("2") },
				{ 2, TEXT("trovoes"), TEXT("0") },
				{ 3, TEXT("fim"), TEXT("recomeçou") },
			};
			for (const FExpected& Expected : Cells)
			{
				Test.TestEqual(FString::Printf(TEXT("Partida %d, %s"), Expected.Match, Expected.Column), Cell(Expected.Match, Expected.Column), FString(Expected.Value));
			}
			Test.TestTrue(TEXT("As partidas são numeradas em ordem"), Number(2, TEXT("partida")) == Number(1, TEXT("partida")) + 1 && Number(3, TEXT("partida")) == Number(2, TEXT("partida")) + 1);
			Test.TestTrue(TEXT("e na mesma sessão"), Cell(1, TEXT("sessao")).Len() == 15 && Cell(3, TEXT("sessao")) == Cell(1, TEXT("sessao")));

			const int32 Gaits = Number(1, TEXT("parado_ms")) + Number(1, TEXT("leve_ms")) + Number(1, TEXT("andando_ms")) + Number(1, TEXT("correndo_ms"));
			Test.TestTrue(FString::Printf(TEXT("Parado e andando somam a partida (%d de %d ms)"), Gaits, Number(1, TEXT("tempo_ms"))), FMath::Abs(Gaits - Number(1, TEXT("tempo_ms"))) < 100);
			Test.TestTrue(FString::Printf(TEXT("O passo leve tem a sua coluna (%s ms)"), *Cell(1, TEXT("leve_ms"))), Number(1, TEXT("leve_ms")) >= 200);
			const int32 Before = Number(1, TEXT("correndo_ms")) - Number(1, TEXT("correndo_no_trovao_ms"));
			Test.TestTrue(FString::Printf(TEXT("Correu meio segundo durante o trovão (%s ms), e um pouco antes dele (%d ms)"), *Cell(1, TEXT("correndo_no_trovao_ms")), Before),
				Number(1, TEXT("correndo_no_trovao_ms")) >= 500 && Before >= 290 && Before < 400);
			Test.TestTrue(TEXT("Sobra o que ela ouviu e o que a chuva encobriu"), Number(1, TEXT("ruidos_ouvidos")) >= 1 && Number(1, TEXT("ruidos_encobertos")) >= 2);

			// As duas respostas que a entrevista precisa: por que ela veio, e se avisou antes.
			Test.TestTrue(TEXT("De quem foi pego, fica o que ela seguia"), !Cell(2, TEXT("ultimo_indicio")).IsEmpty() && !Cell(2, TEXT("ultimo_indicio_lugar")).IsEmpty() && Number(2, TEXT("ultimo_indicio_margem_cm")) > 0);
			const int32 Warning = Number(2, TEXT("ultimo_aviso_antes_ms"));
			Test.TestTrue(FString::Printf(TEXT("e que o aviso soou mais de meio segundo antes (%d ms)"), Warning), Warning >= 500 && Warning < 1000);
			Test.TestTrue(TEXT("Sem aviso que ele pudesse ouvir, a coluna fica vazia, e não com zero"), Cell(3, TEXT("ultimo_aviso_antes_ms")).IsEmpty());

			Test.TestEqual(TEXT("No outro arquivo, uma linha por acontecimento"), EventRows.Num(), 1 + Events);
			Test.TestTrue(TEXT("A primeira diz como a partida começou"), EventRows[1].Num() == 5 && EventRows[1][3] == TEXT("partida") && EventRows[1][4].StartsWith(TEXT("semente 7, chuva, criatura em")));
			const auto Times = [&EventRows](const TCHAR* Sky) { return EventRows.FilterByPredicate([Sky](const TArray<FString>& Row) { return Row[3] == TEXT("clima") && Row[4] == Sky; }).Num(); };
			Test.TestTrue(TEXT("com os acentos inteiros, e o trovão do começo ao fim"), Times(TEXT("trovão")) == 1 && Times(TEXT("fim do trovão")) == 1);
			Test.TestTrue(TEXT("a porta que se fechou sozinha, com esse nome"), EventRows.ContainsByPredicate([](const TArray<FString>& Row) { return Row[4].StartsWith(TEXT("porta se fechando sozinha")); }));
			Test.TestTrue(TEXT("e a última, como acabou"), EventRows.Last()[4] == TEXT("recomeçou"));
		}
	};

	/**
	 * T21 e T24: ela não usa a câmera. A mesma partida três vezes, com ela sempre no quadro, sempre
	 * fora dele e trocando a cada segundo. Para a imagem contar também, rode uma vez com a GPU.
	 */
	struct FCameraSeries : public FTDGMatchSeries
	{
		TWeakObjectPtr<ATDGPrototypeMatch> Now;
		TWeakObjectPtr<ACameraActor> Camera;
		FRandomStream Script;
		float NextNoise = 0.f;
		float NextDoor = 0.f;
		int32 Frames = 0;
		int32 Seen = 0;
		TArray<FString> First;

		FCameraSeries() { Seeds = { 21, 21, 21 }; }

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			UWorld& World = *Match.GetWorld();
			const float Seconds = Match.GetSeconds();
			const FVector Her = Match.GetMind()->GetPawn()->GetActorLocation();
			if (Now != &Match)
			{
				Now = &Match;
				Camera = World.SpawnActor<ACameraActor>();
				Script.Initialize(8);
				NextNoise = 1.f;
				NextDoor = 2.f;
				Frames = 0;
				Seen = 0;
			}
			else
			{
				++Frames;
				Seen += Player.GetFrameView().Project(Her).bInside ? 1 : 0; // O que valeu no quadro anterior.
			}

			const bool bShow = Current == 0 || (Current == 2 && FMath::FloorToInt32(Seconds) % 2 == 0);
			Camera->SetActorLocationAndRotation(bShow ? Her + FVector(0, 0, 180) : FVector(0, 0, 50000), FRotator(bShow ? -90 : 90, 0, 0));
			Player.SetViewTarget(Camera.Get());

			// Ruídos e portas ao acaso, os mesmos nas três. O jogador fica na rua, onde ela não vai.
			if (Seconds > NextNoise)
			{
				NextNoise = Seconds + Script.FRandRange(0.5f, 4.f);
				const ETDGNoiseKind Kinds[] = { ETDGNoiseKind::Step, ETDGNoiseKind::RunStep, ETDGNoiseKind::Door, ETDGNoiseKind::DoorSlam };
				World.GetSubsystem<UTDGSoundSubsystem>()->MakeNoise(Kinds[Script.RandHelper(4)], FVector(Script.FRandRange(20.f, 1580.f), Script.FRandRange(20.f, 980.f), 90), Player.GetPawn());
			}
			if (Seconds > NextDoor)
			{
				NextDoor = Seconds + Script.FRandRange(2.f, 6.f);
				const TCHAR* Openings[] = { TEXT("Porta_Rua"), TEXT("Porta_Escritorio"), TEXT("Janela_Corredor") };
				ATDGPrototypeOpening* Opening = TDGFindOpening(World, Openings[Script.RandHelper(3)]);
				if (Opening->CanInteract())
				{
					Opening->Interact(Player.GetPawn());
				}
			}
			if (Seconds < 30.f)
			{
				return false;
			}

			const TArray<FString>& Record = Match.GetRecorder().GetEvents();
			const float Share = static_cast<float>(Seen) / Frames;
			switch (Current)
			{
			case 0:
				First = Record;
				Test.TestTrue(FString::Printf(TEXT("Na primeira, ela está sempre no quadro (%.0f%%)"), Share * 100.f), Share > 0.95f);
				Test.TestTrue(FString::Printf(TEXT("e acontece o bastante para comparar (%d linhas)"), First.Num()), First.Num() > 60);
				break;
			case 1:
				Test.TestTrue(FString::Printf(TEXT("Na segunda, nunca (%.0f%%)"), Share * 100.f), Share < 0.05f);
				TDGCompareRecords(Test, TEXT("T24: fora do quadro, ela faz o mesmo"), First, Record);
				break;
			case 2:
				Test.TestTrue(FString::Printf(TEXT("Na terceira, metade do tempo (%.0f%%)"), Share * 100.f), Share > 0.35f && Share < 0.65f);
				TDGCompareRecords(Test, TEXT("T21: trocar de câmera a cada segundo não muda nada"), First, Record);
				break;
			}
			return true;
		}
	};
}

TDG_MATCH_SERIES(FTDGMatchRecordTest, "TerraDaGaroa.Creature.Match.RecordsThePlaytest", TDGCreatureRecordTest::FRecordSeries)
TDG_MATCH_SERIES(FTDGMatchCameraTest, "TerraDaGaroa.Creature.Match.IgnoresTheCamera", TDGCreatureRecordTest::FCameraSeries)

#endif // WITH_DEV_AUTOMATION_TESTS
