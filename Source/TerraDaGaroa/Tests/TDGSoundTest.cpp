// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Sound/TDGEarComponent.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundPath.h"
#include "Sound/TDGSoundRules.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGSoundTestTypes.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGSoundTest
{
	/** Um ponto da planta em metros, na altura do ouvido. */
	FVector At(double X, double Y)
	{
		return FVector(X, Y, 1.0) * 100.0;
	}

	/** A planta de Docs/AI/PROTOTYPE.md, só com o que o som usa, e um ouvinte parado escutando. */
	struct FBuilding : public FTDGTestWorld
	{
		UTDGSoundSubsystem* Sound = nullptr;
		UTDGPortalComponent* OfficeDoor = nullptr;
		UTDGPortalComponent* Window = nullptr;
		UTDGTestListener* Listener = nullptr;

		explicit FBuilding(const FVector& Ear = At(9, 2))
		{
			Sound = GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>();
			SpawnRoom(0, 16, -6, 0, true);	// rua
			SpawnRoom(0, 6, 0, 6);			// recepção
			SpawnRoom(6, 16, 0, 3);			// corredor
			SpawnRoom(9, 16, 3, 10);		// escritório
			SpawnRoom(0, 9, 6, 10);			// área de serviço
			SpawnPortal(3, 0, 90.f, false);
			SpawnPortal(6, 2, 0.f, true);
			OfficeDoor = SpawnPortal(11, 3, 90.f, false);
			SpawnPortal(9, 8, 0.f, false);
			SpawnPortal(3, 6, 90.f, false);
			Window = SpawnPortal(13, 0, 90.f, false);
			Window->Setup(false, 8.f, false);

			Listener = NewObject<UTDGTestListener>(GetTestWorld());
			Listener->Ear = SpawnBlock(Ear, FVector(1));
			Sound->AddListener(Listener);
		}

		ATDGRoomVolume* SpawnRoom(double X0, double X1, double Y0, double Y1, bool bOutdoors = false)
		{
			ATDGRoomVolume* Room = GetTestWorld()->SpawnActor<ATDGRoomVolume>(FVector((X0 + X1) * 50.0, (Y0 + Y1) * 50.0, 150.0), FRotator::ZeroRotator);
			Room->Setup(FVector((X1 - X0) * 50.0, (Y1 - Y0) * 50.0, 150.0), bOutdoors);
			return Room;
		}

		UTDGPortalComponent* SpawnPortal(double X, double Y, float Yaw, bool bOpen)
		{
			AActor* Owner = GetTestWorld()->SpawnActor<AActor>();
			UTDGPortalComponent* Portal = NewObject<UTDGPortalComponent>(Owner);
			Portal->Setup(true, 6.f, bOpen);
			Owner->SetRootComponent(Portal);
			Portal->SetWorldLocationAndRotation(At(X, Y), FRotator(0, Yaw, 0));
			Portal->RegisterComponent();
			return Portal;
		}

		/** Faz um ruído e devolve a margem com que o ouvinte o ouviu, ou zero. */
		float Hear(ETDGNoiseKind Kind, const FVector& Location)
		{
			Listener->Heard.Reset();
			Sound->MakeNoise(Kind, Location, nullptr);
			return Listener->Heard.IsEmpty() ? 0.f : Listener->Heard.Last().Sum.GetMargin();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundMarginTest, "TerraDaGaroa.Sound.MarginRule", TDGTestFlags)

bool FTDGSoundMarginTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		const TCHAR* What;
		float Reach;
		float Hearing;
		float Path;
		float Barriers;
		float Background;
		float Expected;
	};

	// Contas prontas de Docs/AI/SOUND.md. Ela está parada escutando, com audição 1,5.
	const FCase Cases[] = {
		{ TEXT("T02: correr atrás de uma porta fechada, 12 x 1,5 - 5,4 - 6 - 0"), 12.f, 1.5f, 5.4f, 6.f, 0.f, 6.6f },
		{ TEXT("T03: correr com a porta aberta, 12 x 1,5 - 5,4 - 0 - 0"), 12.f, 1.5f, 5.4f, 0.f, 0.f, 12.6f },
		{ TEXT("T04: andar perto dela com a janela fechada, 5 x 1,5 - 2,5 - 0 - 0"), 5.f, 1.5f, 2.5f, 0.f, 0.f, 5.f },
		{ TEXT("T04: o mesmo, com a chuva entrando pela janela, 5 x 1,5 - 2,5 - 0 - 7"), 5.f, 1.5f, 2.5f, 0.f, 7.f, -2.f },
		{ TEXT("T05: bater uma porta, 18 x 1,5 - 7,6 - 6 - 0"), 18.f, 1.5f, 7.6f, 6.f, 0.f, 13.4f },
		{ TEXT("T05: bater a porta durante o trovão, 18 x 1,5 - 7,6 - 6 - 20"), 18.f, 1.5f, 7.6f, 6.f, 20.f, -6.6f },
	};
	for (const FCase& Case : Cases)
	{
		TestNearlyEqual(Case.What, TDGSoundRules::Margin(Case.Reach, Case.Hearing, Case.Path, Case.Barriers, Case.Background), Case.Expected, 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundPathTest, "TerraDaGaroa.Sound.CheapestPath", TDGTestFlags)

bool FTDGSoundPathTest::RunTest(const FString& Parameters)
{
	// Dois cômodos lado a lado, 0 e 1, com uma porta em frente e uma volta por um terceiro.
	TArray<FTDGOpening> Openings;
	Openings.Add({ FVector(500, 0, 0), 0, 1, 6.f });
	Openings.Add({ FVector(0, 300, 0), 0, 2, 0.f });
	Openings.Add({ FVector(1000, 300, 0), 2, 1, 0.f });
	const int32 Left[] = { 0 };
	const int32 Right[] = { 1 };
	const int32 Alone[] = { 3 };
	const FVector From(0, 0, 0);
	const FVector To(1000, 0, 0);

	TOptional<FTDGSoundPath> Path = TDGSoundPath::Find(Openings, Left, From, Right, To);
	TestTrue(TEXT("Com a porta fechada, dar a volta custa 16 e a porta também"), Path && FMath::IsNearlyEqual(Path->GetCost(), 16.f, 0.01f));

	Openings[0].Loss = 7.f;
	Path = TDGSoundPath::Find(Openings, Left, From, Right, To);
	TestTrue(TEXT("Uma porta mais pesada faz o som dar a volta"), Path && Path->LastOpening == 2 && Path->LastRoom == 2);
	TestTrue(TEXT("A volta soma 3 + 10 + 3 m de caminho, sem barreira"), Path && FMath::IsNearlyEqual(Path->Length, 16.f, 0.01f) && Path->Barriers == 0.f);

	Openings[0].Loss = 0.f;
	Path = TDGSoundPath::Find(Openings, Left, From, Right, To);
	TestTrue(TEXT("Aberta, a porta volta a ser o caminho"), Path && Path->LastOpening == 0 && FMath::IsNearlyEqual(Path->GetCost(), 10.f, 0.01f));

	TestFalse(TEXT("Sem ligação, não há caminho"), TDGSoundPath::Find(Openings, Left, From, Alone, To).IsSet());
	Path = TDGSoundPath::Find(Openings, Left, From, Left, To);
	TestTrue(TEXT("No mesmo cômodo, vale a linha reta"), Path && Path->LastOpening == INDEX_NONE && FMath::IsNearlyEqual(Path->Length, 10.f, 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundRoomsTest, "TerraDaGaroa.Sound.DoorsBlockNoise", TDGTestFlags)

bool FTDGSoundRoomsTest::RunTest(const FString& Parameters)
{
	using namespace TDGSoundTest;
	FBuilding Building;
	UTDGTestListener& Listener = *Building.Listener;

	const float Closed = Building.Hear(ETDGNoiseKind::RunStep, At(12, 6));
	TestNearlyEqual(TEXT("T02: correr no escritório, com a porta fechada, chega com 6,6 m"), Closed, 6.6f, 0.1f);
	if (TestEqual(TEXT("T02: um ruído, um aviso"), Listener.Heard.Num(), 1))
	{
		const FTDGHeardNoise& Heard = Listener.Heard[0];
		TestEqual(TEXT("T02: o lugar é a porta, não o jogador"), Heard.Place, At(11, 3));
		TestEqual(TEXT("T02: e ela sabe que veio do escritório"), Heard.Room.Get(), Building.Sound->GetRoomAt(At(12, 6)));
		TestEqual(TEXT("T02: com esta margem, reconhece uma corrida"), Heard.Kind, ETDGNoiseKind::RunStep);
	}

	Building.OfficeDoor->SetOpen(true);
	TestNearlyEqual(TEXT("T03: abrir a porta rende exatamente 6 m a mais"), Building.Hear(ETDGNoiseKind::RunStep, At(12, 6)) - Closed, 6.f, 0.001f);
	Building.OfficeDoor->SetOpen(false);

	TestNearlyEqual(TEXT("T04: andar a 2,5 m dela chega com 5 m"), Building.Hear(ETDGNoiseKind::Step, At(11.5, 2)), 5.f, 0.1f);
	const float Error = FVector::Dist(Listener.Heard.Last().Place, At(11.5, 2)) / 100.f;
	TestTrue(FString::Printf(TEXT("No mesmo cômodo, ela erra o lugar por até %.1f m (errou %.1f)"), Listener.Heard.Last().Uncertainty, Error), Error <= Listener.Heard.Last().Uncertainty + 0.01f && Error > 0.f);

	// O vão pertence aos dois cômodos: a porta que bate não abafa a si mesma.
	TestNearlyEqual(TEXT("T05: a outra porta do escritório batendo chega com 13,4 m"), Building.Hear(ETDGNoiseKind::DoorSlam, At(9, 8)), 13.4f, 0.1f);
	Listener.Ear->SetActorLocation(At(8, 8));
	TestNearlyEqual(TEXT("Do outro lado da porta que bate, só conta a distância"), Building.Hear(ETDGNoiseKind::DoorSlam, At(9, 8)), 26.f, 0.1f);
	Listener.Ear->SetActorLocation(At(9, 2));

	TestEqual(TEXT("Passo leve do outro lado da porta não chega"), Building.Hear(ETDGNoiseKind::SoftStep, At(11, 3.8)), 0.f);
	Listener.Heard.Reset();
	Building.Sound->MakeNoise(ETDGNoiseKind::DoorSlam, At(9, 2), Listener.Ear);
	TestTrue(TEXT("Ela não ouve a si mesma"), Listener.Heard.IsEmpty());

	Building.Hear(ETDGNoiseKind::SoftStep, At(9, 3.0 - 0.2));
	TestTrue(TEXT("Um ruído fraco é só algum barulho"), Listener.Heard.Num() == 1 && Listener.Heard[0].Kind == ETDGNoiseKind::Unknown);

	// Parada no vão entre o corredor e a recepção, ela está nos dois ao mesmo tempo.
	Listener.Ear->SetActorLocation(At(6.1, 2));
	Building.Hear(ETDGNoiseKind::DoorSlam, At(3, 8));
	TestTrue(TEXT("De um vão, ela ainda sabe de que cômodo o som veio"), Listener.Heard.Num() == 1 && Listener.Heard[0].Room == Building.Sound->GetRoomAt(At(3, 8)));

	// Quem ouve uma porta do próprio cômodo vai pensar em quem está atrás dela.
	struct FDoorway
	{
		const TCHAR* What;
		FVector Ear;
		FVector Door;
		FVector Behind;
	};
	const FDoorway Doorways[] = {
		{ TEXT("Da recepção, a porta da rua parece vir da rua"), At(3, 3), At(3, 0), At(3, -3) },
		{ TEXT("Do corredor, a do escritório parece vir do escritório"), At(9, 2), At(11, 3), At(12, 6) },
		{ TEXT("Do escritório, a mesma porta parece vir do corredor"), At(12, 6), At(11, 3), At(9, 2) },
		{ TEXT("Do corredor, a janela parece vir da rua"), At(9, 2), At(13, 0), At(13, -3) },
	};
	for (const FDoorway& Doorway : Doorways)
	{
		Listener.Ear->SetActorLocation(Doorway.Ear);
		Building.Hear(ETDGNoiseKind::Door, Doorway.Door);
		TestTrue(Doorway.What, Listener.Heard.Num() == 1 && Listener.Heard[0].Room == Building.Sound->GetRoomAt(Doorway.Behind) && Listener.Heard[0].Place.Equals(Doorway.Door, 1.0));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundSourceTest, "TerraDaGaroa.Sound.SourceMasksNoise", TDGTestFlags)

bool FTDGSoundSourceTest::RunTest(const FString& Parameters)
{
	using namespace TDGSoundTest;
	FBuilding Building(At(2, 4));
	UTDGTestListener& Listener = *Building.Listener;

	TestNearlyEqual(TEXT("Sem TV, correr no corredor chega à recepção com 11,5 m"), Building.Hear(ETDGNoiseKind::RunStep, At(8, 2)), 11.5f, 0.2f);

	Listener.Heard.Reset();
	const int32 TV = Building.Sound->StartSource(ETDGNoiseKind::TV, At(1, 5), nullptr);
	TestTrue(TEXT("Ligar a TV chama a atenção, sem encobrir a si mesma"), Listener.Heard.Num() == 1 && Listener.Heard[0].Kind == ETDGNoiseKind::TV && Listener.Heard[0].Sum.Background == 0.f);
	TestNearlyEqual(TEXT("Perto da TV, a mesma corrida chega com 2,9 m"), Building.Hear(ETDGNoiseKind::RunStep, At(8, 2)), 2.9f, 0.2f);

	Listener.Heard.Reset();
	Building.Sound->ListenToSources(Listener);
	TestTrue(TEXT("Ao parar para escutar, ela repara na TV, com o mesmo número"), Listener.Heard.Num() == 1 && Listener.Heard[0].OriginId == TV);

	Building.Sound->StopSource(TV);
	TestNearlyEqual(TEXT("Desligada, a TV não encobre mais nada"), Building.Hear(ETDGNoiseKind::RunStep, At(8, 2)), 11.5f, 0.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundEarTest, "TerraDaGaroa.Sound.PlayerHearsTheSameSum", TDGTestFlags)

bool FTDGSoundEarTest::RunTest(const FString& Parameters)
{
	using namespace TDGSoundTest;
	FBuilding Building;
	Building.Listener->Hearing = 1.f;

	// T29: a criatura e quem joga escutam do mesmo lugar.
	AActor& Body = *Building.Listener->Ear;
	UTDGEarComponent* Ear = NewObject<UTDGEarComponent>(&Body);
	Ear->RegisterComponent();
	FTDGCue Cue;
	FTDGSoundSum Creature;
	Building.Sound->OnNoise.AddLambda([&Cue, Ear](const FTDGNoise& Noise) { Cue = Ear->MakeCue(Noise); });
	Building.Sound->OnJudged.AddLambda([&Creature](const FTDGNoise&, const FTDGSoundSum& Sum) { Creature = Sum; });

	struct FPair
	{
		const TCHAR* What;
		FVector Ear;
		FVector Noise;
		float Path;
		float Barriers;
	};

	// Caminho e portas fechadas medidos à mão na planta.
	const FPair Pairs[] = {
		{ TEXT("Os próprios passos"), At(9, 2), At(9, 2), 0.f, 0.f },
		{ TEXT("No mesmo corredor"), At(9, 2), At(14, 2), 5.f, 0.f },
		{ TEXT("Da recepção, pelo vão aberto"), At(9, 2), At(3, 2), 6.f, 0.f },
		{ TEXT("De ponta a ponta, pelo vão"), At(1, 1), At(15, 1), 14.2f, 0.f },
		{ TEXT("Do escritório, pela porta"), At(9, 2), At(12, 6), 5.4f, 6.f },
		{ TEXT("Da área de serviço para a recepção"), At(3, 4), At(3, 8), 4.f, 6.f },
		{ TEXT("Da área de serviço para o escritório"), At(12, 6), At(6, 8), 6.6f, 6.f },
		{ TEXT("Da rua, pela janela"), At(13, 2), At(13, -3), 5.f, 8.f },
		{ TEXT("Da rua, pela porta"), At(3, 3), At(3, -3), 6.f, 6.f },
		{ TEXT("Da rua ao fundo do escritório"), At(14, 8), At(3, -3), 17.5f, 12.f },
	};
	for (const FPair& Pair : Pairs)
	{
		Body.SetActorLocation(Pair.Ear);
		Building.Sound->MakeNoise(ETDGNoiseKind::DoorSlam, Pair.Noise, nullptr);
		TestNearlyEqual(FString::Printf(TEXT("%s: caminho"), Pair.What), Cue.Sum.Path, Pair.Path, 0.1f);
		TestEqual(FString::Printf(TEXT("%s: portas"), Pair.What), Cue.Sum.Barriers, Pair.Barriers);
		TestEqual(FString::Printf(TEXT("%s: a mesma margem da criatura"), Pair.What), Cue.Sum.GetMargin(), Creature.GetMargin());

		// Uma porta batendo vai até 18 m. O volume máximo é o de 28 m de sobra.
		const float Expected = FMath::Max(0.f, (18.f - Pair.Path - Pair.Barriers) / 28.f);
		TestNearlyEqual(FString::Printf(TEXT("%s: volume"), Pair.What), Cue.Volume, Expected, 0.01f);
		TestEqual(FString::Printf(TEXT("%s: porta fechada abafa"), Pair.What), Cue.Cutoff < 2000.f, Pair.Barriers > 0.f);
	}

	Body.SetActorLocation(At(9, 2));
	Building.Sound->MakeNoise(ETDGNoiseKind::DoorSlam, At(12, 6), nullptr);
	TestEqual(TEXT("De outro cômodo, o som vem da porta"), Cue.Place, At(11, 3));
	Building.Sound->MakeNoise(ETDGNoiseKind::DoorSlam, At(14, 2), nullptr);
	TestEqual(TEXT("No mesmo cômodo, vem de onde foi"), Cue.Place, At(14, 2));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGSoundSidesTest, "TerraDaGaroa.Sound.SidesFollowTheScreen", TDGTestFlags)

bool FTDGSoundSidesTest::RunTest(const FString& Parameters)
{
	TDGExpectMissingInputAssets(*this);
	FTDGTestWorld World;
	const ATDGCharacter* Body = World.SpawnPlayer<ATDGPlayerController>();
	ATDGPlayerController& Player = *Body->GetController<ATDGPlayerController>();
	const FVector Beside = Body->GetActorLocation() + FVector(0, 200, 0);

	// O mesmo ponto troca de lado na tela quando a câmera passa para o outro lado da sala.
	for (const double CameraX : { -600.0, 600.0 })
	{
		World.LookFrom(Player, FVector(CameraX, 100, 300), Body->GetActorLocation());
		FVector Listener, Front, Right;
		Player.GetAudioListenerPosition(Listener, Front, Right);

		const double OnScreen = Player.GetFrameView().Project(Beside).Position.X - Player.GetFrameView().Project(Body->GetActorLocation()).Position.X;
		const double InEar = (Beside - Listener).GetSafeNormal() | Right;
		TestEqual(TEXT("Quem escuta é o personagem, e não a câmera"), Listener, Body->GetActorLocation());
		TestTrue(FString::Printf(TEXT("Na tela a %.2f, no ouvido a %.2f: o mesmo lado"), OnScreen, InEar), OnScreen * InEar > 0.0 && FMath::Abs(InEar) > 0.9);
	}
	return true;
}

#endif
