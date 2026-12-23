// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGReversalDetector.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGReversalDetectorTest, "TerraDaGaroa.Playtest.ReversalAfterCut", TDGTestFlags)

bool FTDGReversalDetectorTest::RunTest(const FString& Parameters)
{
	const FVector Forward(200, 0, 0);
	const FVector Side(0, 200, 0);

	FTDGReversalDetector Detector;
	TestFalse(TEXT("Sem corte não há inversão a contar"), Detector.Update(0.0, -Forward));

	Detector.OnCut(1.0, Forward);
	TestFalse(TEXT("Seguir em frente não é inversão"), Detector.Update(1.1, Forward));
	TestFalse(TEXT("Virar 90° não é inversão"), Detector.Update(1.2, Side));
	TestTrue(TEXT("Dar meia-volta é"), Detector.Update(1.5, -Forward));
	TestFalse(TEXT("O mesmo corte conta uma vez só"), Detector.Update(1.6, -Forward));

	Detector.OnCut(5.0, Forward);
	TestFalse(TEXT("Depois de um segundo não conta mais"), Detector.Update(6.1, -Forward));

	Detector.OnCut(9.0, FVector::ZeroVector);
	TestFalse(TEXT("Quem estava parado no corte não inverteu"), Detector.Update(9.2, -Forward));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPlaytestRowTest, "TerraDaGaroa.Playtest.WritesOneRowPerRun", TDGTestFlags)

bool FTDGPlaytestRowTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	const FString File = FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("playtest_test.csv");
	IFileManager::Get().Delete(*File);

	{
		FTDGTestWorld World;
		World.SpawnBlock(FVector(300, 0, 100), FVector(10, 300, 100));
		const ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
		ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());
		UTDGPlaytestRecorder* Recorder = Player->GetRecorder();
		Recorder->SetOutputFile(File);
		Player->SetSetup(ETDGPrototypeSetup::B);
		World.Advance(0.5f);
		TestTrue(TEXT("Parado, a medição ainda não começou"), Recorder->GetState() == ETDGRunState::Ready);

		// Anda até encostar na parede e continua empurrando.
		Character->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
		World.Advance(3.f);
		TestTrue(TEXT("Andar inicia a medição"), Recorder->GetState() == ETDGRunState::Running);
		Recorder->Complete();

		Player->RestartRun();
		TestTrue(TEXT("R devolve o personagem ao início"), Character->GetActorLocation().Size2D() < 1.0);
		World.Advance(0.5f);
		Player->SetSetup(ETDGPrototypeSetup::A);
		TestTrue(TEXT("Trocar a opção no meio interrompe a medição"), Recorder->GetState() == ETDGRunState::Interrupted);
		World.ForwardErrorMessages(this);
	}

	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *File);
	if (TestEqual(TEXT("Cabeçalho e uma linha por percurso"), Lines.Num(), 3))
	{
		TArray<FString> Completed;
		Lines[1].ParseIntoArray(Completed, TEXT(";"), false);
		TestEqual(TEXT("Todas as colunas estão presentes"), Completed.Num(), 8);
		TestEqual(TEXT("A opção medida foi a B"), Completed[2], TEXT("B"));
		TestEqual(TEXT("O percurso foi concluído"), Completed[3], TEXT("1"));
		TestEqual(TEXT("Empurrar a parede conta como um contato"), Completed[5], TEXT("1"));

		TArray<FString> Interrupted;
		Lines[2].ParseIntoArray(Interrupted, TEXT(";"), false);
		TestEqual(TEXT("O percurso interrompido não conta como concluído"), Interrupted[3], TEXT("0"));
	}
	IFileManager::Get().Delete(*File);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
