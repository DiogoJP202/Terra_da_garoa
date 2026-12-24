// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "Combat/TDGCombatComponent.h"
#include "Combat/TDGWeaponConfig.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeSwitch.h"
#include "Prototype/TDGPrototypeTarget.h"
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
		World.GetTestWorld()->SpawnActor<ATDGPrototypeSwitch>(FVector(0, 3000, 0), FRotator::ZeroRotator);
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

		// Desta vez, a mira.
		Character->GetLocomotion()->SetMoveInput(FVector2D::ZeroVector, 0.f);
		World.Advance(0.5f);
		Player->RestartRun();
		Player->SetLockOn(true);
		TestTrue(TEXT("Antes de andar, trocar a mira só muda o que será medido"), Recorder->GetState() == ETDGRunState::Ready);
		Character->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
		World.Advance(0.5f);
		Player->SetLockOn(false);
		TestTrue(TEXT("No meio, também interrompe"), Recorder->GetState() == ETDGRunState::Interrupted);
		World.ForwardErrorMessages(this);
	}

	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *File);
	if (TestEqual(TEXT("Cabeçalho e uma linha por percurso"), Lines.Num(), 4))
	{
		TArray<FString> Completed;
		Lines[1].ParseIntoArray(Completed, TEXT(";"), false);
		TestEqual(TEXT("Todas as colunas estão presentes"), Completed.Num(), 19);
		TestEqual(TEXT("A opção medida foi a B"), Completed[2], TEXT("B"));
		TestEqual(TEXT("O percurso foi concluído"), Completed[3], TEXT("1"));
		TestEqual(TEXT("Empurrar a parede conta como um contato"), Completed[5], TEXT("1"));
		TestEqual(TEXT("Sem nenhum acerto, o tempo até o acerto fica vazio"), Completed[13], TEXT(""));

		TArray<FString> Interrupted;
		Lines[2].ParseIntoArray(Interrupted, TEXT(";"), false);
		TestEqual(TEXT("O percurso interrompido não conta como concluído"), Interrupted[3], TEXT("0"));
		TestEqual(TEXT("A mira padrão é a do corpo"), Interrupted[16], TEXT("corpo"));
		TArray<FString> LockOn;
		Lines[3].ParseIntoArray(LockOn, TEXT(";"), false);
		TestEqual(TEXT("E a linha guarda a mira usada, não a nova"), LockOn[16], TEXT("trava"));
	}
	IFileManager::Get().Delete(*File);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPlaytestOffTest, "TerraDaGaroa.Playtest.IgnoresMapsWithoutFinish", TDGTestFlags)

bool FTDGPlaytestOffTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	const FString File = FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("playtest_off_test.csv");
	IFileManager::Get().Delete(*File);

	FTDGTestWorld World;
	const ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
	ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());
	Player->GetRecorder()->SetOutputFile(File);
	Character->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
	World.Advance(0.5f);
	Player->SetSetup(ETDGPrototypeSetup::B);
	Player->RestartRun();
	World.Advance(0.5f);
	TestTrue(TEXT("Sem chegada, nada começa a ser medido"), Player->GetRecorder()->GetState() == ETDGRunState::Off);
	TestFalse(TEXT("E o arquivo do playtest não ganha linhas"), IFileManager::Get().FileExists(*File));
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPlaytestAimTest, "TerraDaGaroa.Playtest.CountsAiming", TDGTestFlags)

bool FTDGPlaytestAimTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	const FString File = FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("playtest_aim_test.csv");
	IFileManager::Get().Delete(*File);

	FTDGTestWorld World;
	World.GetTestWorld()->SpawnActor<ATDGPrototypeSwitch>(FVector(0, 3000, 0), FRotator::ZeroRotator);
	ATDGPrototypeTarget* Target = World.GetTestWorld()->SpawnActor<ATDGPrototypeTarget>(FVector(500, 0, 87), FRotator::ZeroRotator);
	World.GetTestWorld()->SpawnActor<ATDGPrototypeTarget>(FVector(900, 0, 87), FRotator::ZeroRotator);
	const ATDGCharacter* Character = World.SpawnPlayer<ATDGPrototypeController>();
	UTDGWeaponConfig* Knife = NewObject<UTDGWeaponConfig>();
	Knife->Range = 100.f;
	UTDGWeaponConfig* Heavy = NewObject<UTDGWeaponConfig>();
	Heavy->Range = 100.f;
	Heavy->ChargeTime = 0.5f;
	Character->GetCombat()->SetWeapons(NewObject<UTDGWeaponConfig>(), Knife, Heavy);
	ATDGPrototypeController* Player = CastChecked<ATDGPrototypeController>(Character->GetController());
	UTDGPlaytestRecorder* Recorder = Player->GetRecorder();
	Recorder->SetOutputFile(File);
	World.LookFrom(*Player, FVector(-300, 350, 380), FVector(400, 0, 100));
	World.Advance(0.5f);

	Player->SetAiming(true);
	TestTrue(TEXT("Erguer a arma, mesmo parado, inicia a medição"), Recorder->GetState() == ETDGRunState::Running);
	World.Advance(0.45f);
	World.PointAt(*Player, *Character->GetCombat(), Target->GetActorLocation() + FVector(0, 0, 70));
	Character->GetCombat()->Attack();	// acerta a cabeça
	World.Advance(0.8f);
	World.PointAt(*Player, *Character->GetCombat(), FVector(900, 0, 87));
	Character->GetCombat()->Attack();	// acerta o de trás, sem baixar a arma
	World.Advance(0.8f);
	Character->GetCombat()->Attack();	// não há mais ninguém
	World.Advance(0.8f);
	Player->SetAiming(false);
	Character->GetCombat()->Attack();	// facada no vazio
	Character->GetCombat()->ReleaseAttack();
	World.Advance(1.f);
	Character->GetCombat()->Attack();	// e uma forte
	World.Advance(0.6f);
	Character->GetCombat()->ReleaseAttack();
	World.Advance(1.f);
	Recorder->Complete();

	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *File);
	if (TestEqual(TEXT("Uma linha"), Lines.Num(), 2))
	{
		TArray<FString> Row;
		Lines[1].ParseIntoArray(Row, TEXT(";"), false);
		TestEqual(TEXT("Três disparos"), Row[8], TEXT("3"));
		TestEqual(TEXT("Dois acertos"), Row[9], TEXT("2"));
		TestEqual(TEXT("Duas facadas"), Row[10], TEXT("2"));
		TestEqual(TEXT("Que não pegaram em ninguém"), Row[11], TEXT("0"));
		TestEqual(TEXT("Um acerto na cabeça"), Row[17], TEXT("1"));
		TestEqual(TEXT("Uma das facadas foi forte"), Row[18], TEXT("1"));
		TestEqual(TEXT("Dois alvos no chão"), Row[12], TEXT("2"));
		const int32 AimToHit = FCString::Atoi(*Row[13]);
		TestTrue(FString::Printf(TEXT("Meio segundo entre erguer a arma e o primeiro acerto; o segundo não entra (%d ms)"), AimToHit), AimToHit > 450 && AimToHit < 600);
		TestEqual(TEXT("Ninguém encostou no jogador"), Row[15], TEXT("0"));
	}

	Player->RestartRun();
	TestTrue(TEXT("R põe o alvo de pé"), Target->CanBeTargeted());
	TestTrue(TEXT("E zera a contagem"), Recorder->GetCounters().Shots == 0 && Recorder->GetCounters().TargetsDown == 0);

	Character->GetLocomotion()->SetMoveInput(FVector2D(0, 1), 0.f);
	World.Advance(3.f);
	const double Reached = Character->GetActorLocation().X;
	TestTrue(FString::Printf(TEXT("O alvo de pé barra a passagem (parou em %.0f)"), Reached), Reached > 300.0 && Reached < 480.0);
	TestEqual(TEXT("Mas esbarrar nele não conta como parede"), Recorder->GetCounters().WallContacts, 0);

	World.ForwardErrorMessages(this);
	IFileManager::Get().Delete(*File);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
