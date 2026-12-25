// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/TDGCameraZone.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NavigationSystem.h"
#include "Prototype/TDGPrototypeDocument.h"
#include "Prototype/TDGPrototypeOpening.h"
#include "Prototype/TDGPrototypeTV.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"
#include "Tests/TDGCreatureStage.h"
#include "Tests/TDGKeyboardPlayer.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureMapTest
{
	struct FStop
	{
		FVector2D Location;
		/** Abertura a usar daqui, pelo nome no mapa. */
		const TCHAR* Opening = nullptr;
		bool bDocument = false;
		bool bTV = false;
		ETDGGait Gait = ETDGGait::Walk;
	};

	enum class EStep : uint8
	{
		Walk,
		Use,
		Wait
	};

	/** Situação de um percurso em andamento. */
	struct FWalk
	{
		FTDGKeyboardPlayer Hands;
		int32 Stop = 0;
		EStep Step = EStep::Walk;
		float Elapsed = 0.f;
		float Hidden = 0.f;
		float WorstHidden = 0.f;
		float SinceCut = 0.f;
		TWeakObjectPtr<AActor> View;
	};

	/**
	 * Da rua ao documento e de volta, usando as quatro portas, a janela e a TV. Duas portas de dentro
	 * são fechadas depois de atravessadas. A última fica aberta, e a da rua tem de se fechar sozinha.
	 */
	const TArray<FStop> Route = {
		{ FVector2D(300, -90), TEXT("Porta_Rua") },
		{ FVector2D(300, 100) },
		{ FVector2D(220, 420), nullptr, false, true },
		{ FVector2D(330, 250) },
		{ FVector2D(500, 200) },
		{ FVector2D(760, 180) },
		{ FVector2D(1100, 170) },
		{ FVector2D(1300, 100), TEXT("Janela_Corredor") },
		{ FVector2D(1100, 210), TEXT("Porta_Escritorio"), false, false, ETDGGait::Soft },
		{ FVector2D(1100, 400), TEXT("Porta_Escritorio"), false, false, ETDGGait::Soft },
		{ FVector2D(1340, 400) },
		{ FVector2D(1400, 660), nullptr, true },
		{ FVector2D(1200, 800) },
		{ FVector2D(990, 800), TEXT("Porta_Servico_Escritorio") },
		{ FVector2D(800, 800), TEXT("Porta_Servico_Escritorio"), false, false, ETDGGait::Run },
		{ FVector2D(420, 800) },
		{ FVector2D(300, 690), TEXT("Porta_Servico_Recepcao") },
		{ FVector2D(300, 500) },
		{ FVector2D(300, 100), TEXT("Porta_Rua") },
		{ FVector2D(300, -100) },
		{ FVector2D(700, -250) },
		{ FVector2D(1000, -250) },
	};
}

/** T31: a planta que o som conhece é a que se anda. */
DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FTDGCheckCreatureMapCommand, FAutomationTestBase*, Test);

bool FTDGCheckCreatureMapCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	const UTDGSoundSubsystem* Sound = World ? World->GetSubsystem<UTDGSoundSubsystem>() : nullptr;
	if (!Sound || !World->GetFirstPlayerController())
	{
		Test->AddError(TEXT("O mapa não abriu."));
		return true;
	}

	const TArray<const ATDGRoomVolume*> Rooms = Sound->GetRooms();
	const TArray<const UTDGPortalComponent*> Portals = Sound->GetPortals();
	Test->TestEqual(TEXT("T31: há cinco cômodos"), Rooms.Num(), 5);
	int32 InWalls = 0;
	for (const UTDGPortalComponent* Portal : Portals)
	{
		if (Portal->IsHandset())
		{
			continue; // Um fone não fica em parede. Os testes do telefone cuidam dele.
		}
		++InWalls;
		const TPair<const ATDGRoomVolume*, const ATDGRoomVolume*> Sides = Sound->GetRoomsOf(*Portal);
		Test->TestTrue(FString::Printf(TEXT("T31: %s liga dois cômodos (%s e %s)"), *Portal->GetDisplayName().ToString(), *GetNameSafe(Sides.Key), *GetNameSafe(Sides.Value)), Sides.Key && Sides.Value && Sides.Key != Sides.Value);
		Test->TestFalse(TEXT("T31: e tem nome para o painel"), Portal->GetDisplayName().IsEmpty());
	}
	Test->TestEqual(TEXT("T31: há quatro portas, um vão e uma janela"), InWalls, 6);

	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANavigationData* NavData = Navigation ? Navigation->GetDefaultNavDataInstance() : nullptr;
	if (!Test->TestNotNull(TEXT("O mapa guarda a malha de navegação"), NavData))
	{
		return true;
	}
	const FVector Reach(50.0, 50.0, 200.0);
	for (const ATDGRoomVolume* Room : Rooms)
	{
		FNavLocation Point;
		const bool bWalkable = Navigation->ProjectPointToNavigation(Room->GetBounds().GetCenter() + FVector(-150, 0, -100), Point, Reach, NavData);
		Test->TestEqual(FString::Printf(TEXT("%s: a criatura anda dentro do prédio e nunca na rua"), *Room->GetDisplayName().ToString()), bWalkable, !Room->IsOutdoors());
		if (Room->IsOutdoors())
		{
			continue;
		}
		const TArray<const ATDGRoomVolume*> Neighbors = Sound->GetNeighbors(*Room);
		int32 Interior = 0;
		for (const ATDGRoomVolume* Neighbor : Neighbors)
		{
			FNavLocation Goal;
			if (Neighbor->IsOutdoors() || !Navigation->ProjectPointToNavigation(Neighbor->GetBounds().GetCenter() + FVector(-150, 0, -100), Goal, Reach, NavData))
			{
				continue;
			}
			++Interior;
			const FPathFindingQuery Query(World, *NavData, Point.Location, Goal.Location);
			Test->TestTrue(FString::Printf(TEXT("Há rota de %s a %s com as portas fechadas"), *Room->GetDisplayName().ToString(), *Neighbor->GetDisplayName().ToString()), Navigation->TestPathSync(Query));
		}
		Test->TestTrue(FString::Printf(TEXT("T31: %s tem pelo menos duas saídas"), *Room->GetDisplayName().ToString()), Interior >= 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCreatureMapTest, "TerraDaGaroa.Creature.MapLayout", TDGTestFlags)

bool FTDGCreatureMapTest::RunTest(const FString& Parameters)
{
	TDGOpenCreatureMap();
	ADD_LATENT_AUTOMATION_COMMAND(FTDGCheckCreatureMapCommand(this));
	return true;
}

/** O mapa do telefone é o mesmo prédio com objetos a mais, então passa pelas mesmas provas. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneMapLayoutTest, "TerraDaGaroa.Phone.MapLayout", TDGTestFlags)

bool FTDGPhoneMapLayoutTest::RunTest(const FString& Parameters)
{
	TDGOpenCreatureMap(false, TDGPhoneMapPackage);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGCheckCreatureMapCommand(this));
	return true;
}

/** Anda pelo mapa inteiro por teclas e confere a cada quadro se a câmera o mostra. No fim, confere como ficou cada porta. */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGWalkCreatureMapCommand, FAutomationTestBase*, Test, TDGCreatureMapTest::FWalk, Walk);

bool FTDGWalkCreatureMapCommand::Update()
{
	using namespace TDGCreatureMapTest;

	UWorld* World = AutomationCommon::GetAnyGameWorld();
	ATDGPlayerController* Player = World ? Cast<ATDGPlayerController>(World->GetFirstPlayerController()) : nullptr;
	const ATDGCharacter* Body = Player ? Player->GetPawn<ATDGCharacter>() : nullptr;
	if (!Body)
	{
		Test->AddError(TEXT("O mapa abriu sem o controller ou o personagem."));
		return true;
	}
	if (Walk.Elapsed == 0.f)
	{
		// Aqui só o cenário está em teste. Com ela solta, o percurso acabaria antes.
		for (TActorIterator<ATDGEnemy> It(World); It; ++It)
		{
			It->Destroy();
		}
	}
	const float Delta = World->GetDeltaSeconds();
	Walk.Elapsed += Delta;
	Walk.Hands.Tick(Delta);

	const FVector Location = Body->GetActorLocation();
	if (Walk.Elapsed > 100.f)
	{
		Test->AddError(FString::Printf(TEXT("O percurso travou em X=%.0f Y=%.0f, antes do ponto %d."), Location.X, Location.Y, Walk.Stop));
		return true;
	}

	// O peito precisa estar no quadro e sem nada na frente. Um instante no batente passa.
	const FTDGFrameView Frame = Player->GetFrameView();
	const FVector Chest = Location + FVector(0, 0, 40);
	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, Frame.Location, Chest, ECC_Visibility, FCollisionQueryParams(NAME_None, false, Body));
	Walk.Hidden = bBlocked || !Frame.Project(Chest).bInside ? Walk.Hidden + Delta : 0.f;
	Walk.WorstHidden = FMath::Max(Walk.WorstHidden, Walk.Hidden);
	if (Walk.Hidden > 0.4f)
	{
		Test->AddError(FString::Printf(TEXT("%s não mostra o jogador em X=%.0f Y=%.0f. Na frente: %s."), *GetNameSafe(Player->GetViewTarget()), Location.X, Location.Y,
			Hit.GetActor() ? *Hit.GetActor()->GetActorNameOrLabel() : TEXT("nada, ele está fora do quadro")));
		return true;
	}

	// Uma captura por enquadramento, para conferir a composição. Só com -TDGShots.
	Walk.SinceCut += Delta;
	if (Walk.View != Player->GetViewTarget())
	{
		Walk.View = Player->GetViewTarget();
		Walk.SinceCut = 0.f;
	}
	static const bool bTakeShots = FParse::Param(FCommandLine::Get(), TEXT("TDGShots"));
	if (bTakeShots && Walk.SinceCut > 0.7f && Walk.SinceCut < 100.f)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") /
			FString::Printf(TEXT("criatura_%02d_%s.png"), Walk.Stop, *Walk.View->GetActorNameOrLabel())), true, false);
		Walk.SinceCut = 1000.f;
	}

	const FStop& Point = Route[Walk.Stop];
	if (Walk.Step == EStep::Walk)
	{
		if (!Walk.Hands.WalkTo(*Player, Point.Location, Point.Gait))
		{
			return false;
		}
		Walk.Step = EStep::Use;
	}

	ATDGPrototypeOpening* Opening = Point.Opening ? TDGFindOpening(*World, Point.Opening) : nullptr;
	const AActor* Target = Opening;
	if (Point.bDocument)
	{
		Target = *TActorIterator<ATDGPrototypeDocument>(World);
	}
	else if (Point.bTV)
	{
		Target = *TActorIterator<ATDGPrototypeTV>(World);
	}
	if (!Target && (Point.Opening || Point.bDocument || Point.bTV))
	{
		Test->AddError(FString::Printf(TEXT("O ponto %d usa um objeto que não está no mapa."), Walk.Stop));
		return true;
	}

	if (Target && Walk.Step == EStep::Use)
	{
		if (!Walk.Hands.Use(*Player, *Target, Point.Gait))
		{
			return false;
		}
		Walk.Step = EStep::Wait;
	}
	if (Opening && Opening->IsActorTickEnabled())
	{
		return false; // Espera a folha parar.
	}

	Walk.Step = EStep::Walk;
	if (++Walk.Stop < Route.Num())
	{
		return false;
	}

	Walk.Hands.HoldOnly(*Player, {});
	Test->TestTrue(TEXT("O documento foi pego"), TActorIterator<ATDGPrototypeDocument>(World)->IsTaken());
	Test->TestTrue(TEXT("A TV ficou ligada"), TActorIterator<ATDGPrototypeTV>(World)->IsOn());
	for (TActorIterator<ATDGPrototypeOpening> It(World); It; ++It)
	{
		const FString Label = It->GetActorNameOrLabel();
		const bool bLeftOpen = Label == TEXT("Porta_Servico_Recepcao") || Label == TEXT("Janela_Corredor");
		Test->TestEqual(FString::Printf(TEXT("%s, aberta no fim"), *Label), It->GetPortal()->IsOpen(), bLeftOpen);
	}
	Test->AddInfo(FString::Printf(TEXT("Percurso em %.0f s. Maior tempo fora da vista da câmera: %.2f s."), Walk.Elapsed, Walk.WorstHidden));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCreatureMapRouteTest, "TerraDaGaroa.Creature.MapRoute", TDGTestFlags)

bool FTDGCreatureMapRouteTest::RunTest(const FString& Parameters)
{
	TDGOpenCreatureMap();
	ADD_LATENT_AUTOMATION_COMMAND(FTDGWalkCreatureMapCommand(this, TDGCreatureMapTest::FWalk()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneMapRouteTest, "TerraDaGaroa.Phone.MapRoute", TDGTestFlags)

bool FTDGPhoneMapRouteTest::RunTest(const FString& Parameters)
{
	TDGOpenCreatureMap(false, TDGPhoneMapPackage);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGWalkCreatureMapCommand(this, TDGCreatureMapTest::FWalk()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
