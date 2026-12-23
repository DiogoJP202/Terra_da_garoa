// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Camera/TDGCameraZone.h"
#include "Components/LocalLightComponent.h"
#include "Engine/Level.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeDoor.h"
#include "Tests/TDGTestWorld.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPrototypeMapTest
{
	const TCHAR* const MapPackage = TEXT("/Game/TDG/Prototypes/Camera/L_Prototype_Camera");

	/** Um percurso do início ao interruptor, jogado por teclas simuladas. */
	struct FRun
	{
		ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;
		FKey SetupKey;
		bool bStarted = false;
		int32 Waypoint = 0;
		float Elapsed = 0.f;
		float SinceCut = 0.f;
		/** Já interagiu no ponto atual. */
		bool bInteracted = false;
		FKey TappedKey;
		float TapEnd = 0.f;
		TWeakObjectPtr<AActor> LastView;
		TArray<FKey> HeldKeys;
	};

	struct FPoint
	{
		FVector2D Location;
		/** Neste ponto há uma porta ou o interruptor. */
		bool bInteract = false;
	};

	const TArray<FPoint> Route = {
		{ FVector2D(740, 300), true },	// porta P1
		{ FVector2D(1000, 310) },
		{ FVector2D(1880, 310) },
		{ FVector2D(1880, 960), true },	// porta P2
		{ FVector2D(1880, 1130) },
		{ FVector2D(1550, 1600), true },	// interruptor
	};

	void SendKey(APlayerController& Player, const FKey& Key, EInputEvent Event)
	{
		Player.InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Released ? 0.f : 1.f));
	}

	/**
	 * Toque de 0,1 s, como o de uma pessoa. A Unreal 5.7 ignora uma tecla apertada
	 * e solta no mesmo quadro.
	 */
	void Tap(APlayerController& Player, FRun& Run, const FKey& Key)
	{
		SendKey(Player, Key, IE_Pressed);
		Run.TappedKey = Key;
		Run.TapEnd = Run.Elapsed + 0.1f;
	}

	void HoldOnly(APlayerController& Player, FRun& Run, const TArray<FKey>& Wanted)
	{
		for (const FKey& Key : Run.HeldKeys)
		{
			if (!Wanted.Contains(Key))
			{
				SendKey(Player, Key, IE_Released);
			}
		}
		for (const FKey& Key : Wanted)
		{
			if (!Run.HeldKeys.Contains(Key))
			{
				SendKey(Player, Key, IE_Pressed);
			}
		}
		Run.HeldKeys = Wanted;
	}

	/** Teclas que uma pessoa apertaria para ir a uma direção do mundo. */
	TArray<FKey> ChooseKeys(ETDGPrototypeSetup Setup, float TargetYaw, float BodyYaw, float ViewYaw)
	{
		TArray<FKey> Keys;
		if (Setup == ETDGPrototypeSetup::A)
		{
			const float Error = FMath::FindDeltaAngleDegrees(BodyYaw, TargetYaw);
			if (FMath::Abs(Error) > 4.f)
			{
				Keys.Add(Error > 0.f ? EKeys::D : EKeys::A);
			}
			if (FMath::Abs(Error) < 25.f)
			{
				Keys.Add(EKeys::W);
			}
			return Keys;
		}

		// O teclado só tem oito direções: escolhe a mais próxima da desejada.
		const int32 Octant = FMath::RoundToInt32(FRotator::ClampAxis(TargetYaw - ViewYaw) / 45.0) % 8;
		if (Octant == 7 || Octant <= 1) { Keys.Add(EKeys::W); }
		if (Octant >= 1 && Octant <= 3) { Keys.Add(EKeys::D); }
		if (Octant >= 3 && Octant <= 5) { Keys.Add(EKeys::S); }
		if (Octant >= 5 && Octant <= 7) { Keys.Add(EKeys::A); }
		return Keys;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPrototypeMapSetupTest, "TerraDaGaroa.Prototype.MapSetup", TDGTestFlags)

bool FTDGPrototypeMapSetupTest::RunTest(const FString& Parameters)
{
	const UWorld* World = LoadObject<UWorld>(nullptr, *FString::Printf(TEXT("%s.L_Prototype_Camera"), TDGPrototypeMapTest::MapPackage));
	if (!TestNotNull(TEXT("O mapa do protótipo carrega"), World))
	{
		return false;
	}

	TArray<const ATDGCameraZone*> Zones;
	TArray<const ATDGPrototypeDoor*> Doors;
	TArray<const ULocalLightComponent*> ShadowLights;
	for (const AActor* Actor : World->PersistentLevel->Actors)
	{
		if (!Actor)
		{
			continue;
		}
		Actor->ForEachComponent<ULocalLightComponent>(false, [&ShadowLights](ULocalLightComponent* Light)
		{
			if (Light->CastShadows && Light->Mobility == EComponentMobility::Movable)
			{
				Light->ConditionalUpdateComponentToWorld();
				ShadowLights.Add(Light);
			}
		});

		if (const ATDGCameraZone* Zone = Cast<ATDGCameraZone>(Actor))
		{
			Zone->GetRootComponent()->ConditionalUpdateComponentToWorld();
			Zones.Add(Zone);
			TestNotNull(FString::Printf(TEXT("%s tem câmera"), *Zone->GetName()), Zone->GetCamera());
		}
		else if (const ATDGPrototypeDoor* Door = Cast<ATDGPrototypeDoor>(Actor))
		{
			Door->GetRootComponent()->ConditionalUpdateComponentToWorld();
			Doors.Add(Door);
		}
	}
	TestTrue(FString::Printf(TEXT("Há pelo menos cinco zonas (há %d)"), Zones.Num()), Zones.Num() >= 5);
	TestEqual(TEXT("Há duas portas"), Doors.Num(), 2);

	// Uma porta onde duas zonas se sobrepõem cortaria a câmera bem no batente.
	constexpr double BodyRadius = 32.0;
	for (const ATDGPrototypeDoor* Door : Doors)
	{
		int32 Covering = 0;
		for (const ATDGCameraZone* Zone : Zones)
		{
			// A dobradiça fica na lateral do vão; o centro está meia folha adiante.
			const FVector Center = Door->GetActorTransform().TransformPosition(FVector(0, 60, 100));
			Covering += Zone->GetExitBounds().ExpandBy(BodyRadius).IsInside(Center) ? 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("%s está dentro de uma única zona"), *Door->GetName()), Covering, 1);
	}

	// O Forward tem quatro canais de sombra dinâmica (D-006). Com até três vizinhas,
	// cada luz sempre encontra um canal livre. Acima disso a engine desliga a sombra de alguma.
	constexpr int32 MaxNeighbors = 3;
	for (const ULocalLightComponent* Light : ShadowLights)
	{
		int32 Neighbors = 0;
		for (const ULocalLightComponent* Other : ShadowLights)
		{
			const double Reach = Light->AttenuationRadius + Other->AttenuationRadius;
			Neighbors += Other != Light && FVector::Dist(Light->GetComponentLocation(), Other->GetComponentLocation()) < Reach ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("%s alcança no máximo %d outras luzes com sombra (alcança %d)"), *Light->GetOwner()->GetActorNameOrLabel(), MaxNeighbors, Neighbors), Neighbors <= MaxNeighbors);
	}
	return true;
}

/** Joga o percurso inteiro em cada opção. Verdadeiro quando todas terminaram ou uma falhou. */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGPlayRouteCommand, FAutomationTestBase*, Test, TArray<TDGPrototypeMapTest::FRun>, Runs);

bool FTDGPlayRouteCommand::Update()
{
	using namespace TDGPrototypeMapTest;

	if (Runs.IsEmpty())
	{
		return true;
	}
	FRun& Run = Runs[0];
	const FString Name = StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Run.Setup));

	UWorld* World = AutomationCommon::GetAnyGameWorld();
	ATDGPrototypeController* Player = World ? Cast<ATDGPrototypeController>(World->GetFirstPlayerController()) : nullptr;
	const ATDGCharacter* Body = Player ? Player->GetPawn<ATDGCharacter>() : nullptr;
	if (!Body)
	{
		Test->AddError(TEXT("O mapa abriu sem o controller ou o personagem do protótipo."));
		return true;
	}

	if (!Run.bStarted)
	{
		Run.bStarted = true;
		Player->GetRecorder()->SetOutputFile(FPaths::ProjectSavedDir() / TEXT("Automation") / TEXT("route_test.csv"));
		Player->RestartRun();
		Tap(*Player, Run, Run.SetupKey);
		return false;
	}

	Run.Elapsed += World->GetDeltaSeconds();
	const FVector Location = Body->GetActorLocation();
	if (Run.Elapsed > 60.f)
	{
		Test->AddError(FString::Printf(TEXT("%s: o percurso travou em X=%.0f Y=%.0f, antes do ponto %d."), *Name, Location.X, Location.Y, Run.Waypoint));
		return true;
	}

	if (Run.TappedKey.IsValid())
	{
		if (Run.Elapsed < Run.TapEnd)
		{
			return false;
		}
		SendKey(*Player, Run.TappedKey, IE_Released);
		Run.TappedKey = FKey();
	}

	// Uma captura por enquadramento, para conferir a composição. Só com -TDGShots.
	Run.SinceCut += World->GetDeltaSeconds();
	if (Run.LastView != Player->GetViewTarget())
	{
		Run.LastView = Player->GetViewTarget();
		Run.SinceCut = 0.f;
		HoldOnly(*Player, Run, {}); // Ao ver o corte, solta as teclas e aperta as certas.
		return false;
	}
	static const bool bTakeShots = FParse::Param(FCommandLine::Get(), TEXT("TDGShots"));
	if (bTakeShots && Run.SinceCut > 0.45f && Run.SinceCut < 100.f)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") /
			FString::Printf(TEXT("%s_%d_%s.png"), *Name, Run.Waypoint, *Run.LastView->GetName())), false, false);
		Run.SinceCut = 1000.f;
	}

	const FPoint& Point = Route[Run.Waypoint];
	const FVector2D ToPoint = Point.Location - FVector2D(Location);
	if (ToPoint.Size() > 25.0)
	{
		const float TargetYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(ToPoint.Y, ToPoint.X)));
		HoldOnly(*Player, Run, ChooseKeys(Run.Setup, TargetYaw, Body->GetActorRotation().Yaw, Player->GetCameraDirector()->GetViewYaw()));
		return false;
	}

	if (Point.bInteract && !Run.bInteracted)
	{
		if (!Body->GetInteraction()->GetFocus())
		{
			// Chegou de lado: vira para o objeto, como faria quem joga.
			const float FacingYaw = Run.Waypoint == 0 ? 0.f : (Run.Waypoint == 3 ? 90.f : 180.f);
			HoldOnly(*Player, Run, ChooseKeys(Run.Setup, FacingYaw, Body->GetActorRotation().Yaw, Player->GetCameraDirector()->GetViewYaw()));
			return false;
		}
		HoldOnly(*Player, Run, {});
		Tap(*Player, Run, EKeys::E);
		Run.bInteracted = true;
		return false;
	}

	Run.bInteracted = false;
	if (++Run.Waypoint < Route.Num())
	{
		return false;
	}

	if (Player->GetRecorder()->GetState() != ETDGRunState::Completed)
	{
		Test->AddError(Name + TEXT(": o interruptor foi usado, mas o percurso não foi concluído."));
		return true;
	}
	Test->TestTrue(Name + TEXT(": a opção certa foi jogada até o fim"), Player->GetSetup() == Run.Setup);
	Test->AddInfo(FString::Printf(TEXT("%s: percurso concluído em %.1f s"), *Name, Player->GetRecorder()->GetElapsedSeconds()));
	Runs.RemoveAt(0);
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGRouteTest, "TerraDaGaroa.Prototype.SameRouteInEverySetup", TDGTestFlags)

bool FTDGRouteTest::RunTest(const FString& Parameters)
{
	TArray<TDGPrototypeMapTest::FRun> Runs;
	Runs.AddDefaulted(3);
	Runs[0].Setup = ETDGPrototypeSetup::A;
	Runs[0].SetupKey = EKeys::One;
	Runs[1].Setup = ETDGPrototypeSetup::B;
	Runs[1].SetupKey = EKeys::Two;
	Runs[2].Setup = ETDGPrototypeSetup::C;
	Runs[2].SetupKey = EKeys::Three;

	AutomationOpenMap(TDGPrototypeMapTest::MapPackage);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlayRouteCommand(this, Runs));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
