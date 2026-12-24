// Terra da Garoa

#include "Camera/CameraActor.h"
#include "Camera/TDGCameraDirectorComponent.h"
#include "Camera/TDGCameraZone.h"
#include "Camera/TDGFrame.h"
#include "Combat/TDGCombatComponent.h"
#include "Components/LocalLightComponent.h"
#include "Engine/Level.h"
#include "EngineUtils.h"
#include "Interaction/TDGInteractionComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Prototype/TDGPlaytestRecorder.h"
#include "Prototype/TDGPrototypeController.h"
#include "Prototype/TDGPrototypeDoor.h"
#include "Prototype/TDGPrototypeTarget.h"
#include "Tests/TDGTestWorld.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPrototypeMapTest
{
	const TCHAR* const MapPackage = TEXT("/Game/TDG/Prototypes/Camera/L_Prototype_Camera");

	/** Um percurso do início ao interruptor, derrubando os cinco alvos, jogado por teclas e mouse simulados. */
	struct FRun
	{
		ETDGPrototypeSetup Setup = ETDGPrototypeSetup::A;
		FKey SetupKey;
		bool bLockOn = false;

		/** Maior desvio entre a mira e a frente do corpo, em graus. Prova que o mouse simulado teve efeito. */
		double MouseAdjust = 0.0;

		/** Disparos da mira pelo corpo na mesma opção, para comparar com os da trava. */
		int32 BodyAimShots = 0;
		bool bStarted = false;
		int32 Waypoint = 0;
		float Elapsed = 0.f;
		float SinceCut = 0.f;
		/** Já interagiu no ponto atual. */
		bool bInteracted = false;
		bool bAimHeld = false;
		/** Chegou ao ponto atual e está agindo nele. */
		bool bAtPoint = false;
		/** Alvo que já teve a mira fotografada. */
		FString ShotOf;
		FKey TappedKey;
		float TapEnd = 0.f;
		float SinceReady = 0.f;
		TWeakObjectPtr<AActor> LastView;
		TArray<FKey> HeldKeys;

		/** Metade das partidas usa cada facada, para as duas passarem pelos assets do jogo. */
		bool UsesStrongStab() const { return !bLockOn; }
	};

	struct FPoint
	{
		FVector2D Location;
		/** Neste ponto há uma porta ou o interruptor. */
		bool bInteract = false;
		/** Alvo a derrubar daqui, pelo nome no mapa. */
		const TCHAR* Target = nullptr;
		bool bKnife = false;
	};

	const TArray<FPoint> Route = {
		{ FVector2D(260, 300), false, TEXT("Alvo_1") },
		{ FVector2D(740, 300), true },	// porta P1
		{ FVector2D(1000, 310) },
		{ FVector2D(1600, 310), false, TEXT("Alvo_2") },	// daqui a câmera do corredor não mostra o alvo
		{ FVector2D(1880, 310) },
		{ FVector2D(1880, 850), false, TEXT("Alvo_3"), true },
		{ FVector2D(1880, 960), true },	// porta P2
		{ FVector2D(1880, 1130), false, TEXT("Alvo_5") },	// avança assim que a porta fica para trás
		{ FVector2D(1840, 1210), false, TEXT("Alvo_4") },
		{ FVector2D(1550, 1600), true },	// interruptor
	};

	void SendKey(APlayerController& Player, const FKey& Key, EInputEvent Event)
	{
		Player.InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Released ? 0.f : 1.f));
	}

	/**
	 * Toque de 0,1 s, como o de uma pessoa. A Unreal 5.7 ignora uma tecla apertada
	 * e solta no mesmo quadro. Com mais segundos, é o botão segurado.
	 */
	void Tap(APlayerController& Player, FRun& Run, const FKey& Key, float Seconds = 0.1f)
	{
		SendKey(Player, Key, IE_Pressed);
		Run.TappedKey = Key;
		Run.TapEnd = Run.Elapsed + Seconds;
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

	ATDGPrototypeTarget* FindTarget(UWorld& World, const FString& Label)
	{
		for (TActorIterator<ATDGPrototypeTarget> It(&World); It; ++It)
		{
			if (It->GetActorNameOrLabel() == Label)
			{
				return *It;
			}
		}
		return nullptr;
	}

	void HoldAim(APlayerController& Player, FRun& Run, bool bHold)
	{
		if (Run.bAimHeld != bHold)
		{
			Run.bAimHeld = bHold;
			SendKey(Player, EKeys::RightMouseButton, bHold ? IE_Pressed : IE_Released);
		}
	}

	FString Describe(const FRun& Run)
	{
		return StaticEnum<ETDGPrototypeSetup>()->GetNameStringByValue(static_cast<int64>(Run.Setup)) + (Run.bLockOn ? TEXT("_trava") : TEXT("_corpo"));
	}

	/** Move o mouse como uma pessoa que corrige aos poucos o que ainda falta para o ponto. */
	void NudgeMouse(APlayerController& Player, const FVector2D& Missing)
	{
		constexpr float CountsPerHalfFrame = 300.f;
		Player.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, static_cast<float>(Missing.X) * CountsPerHalfFrame, 1));
		Player.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, static_cast<float>(-Missing.Y) * CountsPerHalfFrame, 1));
	}

	/**
	 * Mira pelo corpo: teclas até o alvo ficar ao alcance do cursor, mouse até a cabeça,
	 * ou até o peito se a câmera não mostra a cabeça.
	 * Verdadeiro com a linha no alvo e o cursor parado.
	 */
	bool SteerAim(ATDGPrototypeController& Player, const ATDGCharacter& Body, FRun& Run, const AActor& Target)
	{
		const UTDGCombatComponent& Combat = *Body.GetCombat();
		const FTDGFrameView View = Player.GetFrameView();
		const FTDGFramePoint Cursor = View.Project(Combat.GetAimPoint());

		FVector GoalPoint = Target.GetActorLocation() + FVector(0, 0, 68);
		FHitResult Seen;
		Player.GetWorld()->LineTraceSingleByChannel(Seen, View.Location, GoalPoint, ECC_Visibility, FCollisionQueryParams(NAME_None, false, &Body));
		if (Seen.GetActor() != &Target)
		{
			GoalPoint.Z = Combat.GetWeaponLocation().Z;
		}
		const FTDGFramePoint Goal = View.Project(GoalPoint);
		const bool bCanUseMouse = Cursor.bInside && Goal.bInside;

		const float TargetYaw = (Target.GetActorLocation() - Body.GetActorLocation()).Rotation().Yaw;
		const float Error = FMath::FindDeltaAngleDegrees(static_cast<float>(Body.GetActorRotation().Yaw), TargetYaw);
		if (FMath::Abs(Error) > (bCanUseMouse ? 8.f : 2.f))
		{
			if (Run.Setup == ETDGPrototypeSetup::A)
			{
				HoldOnly(Player, Run, { Error > 0.f ? EKeys::D : EKeys::A });
			}
			else
			{
				// Aperta a direção logo depois do alvo e solta quando a mira passa por ele.
				const float Beyond = TargetYaw + (Error > 0.f ? 22.f : -22.f);
				HoldOnly(Player, Run, ChooseKeys(Run.Setup, Beyond, Body.GetActorRotation().Yaw, Player.GetCameraDirector()->GetViewYaw()));
			}
			return false;
		}
		HoldOnly(Player, Run, {});
		if (bCanUseMouse)
		{
			NudgeMouse(Player, Goal.Position - Cursor.Position);
			const double AimYaw = (Combat.GetAimPoint() - Combat.GetWeaponLocation()).Rotation().Yaw;
			Run.MouseAdjust = FMath::Max(Run.MouseAdjust, FMath::Abs(FMath::FindDeltaAngleDegrees(Body.GetActorRotation().Yaw, AimYaw)));
			if (FVector2D::Distance(Goal.Position, Cursor.Position) > 0.01)
			{
				return false;
			}
		}
		return Combat.PreviewShot().bHitTarget;
	}

	/** Um quadro de ataque ao alvo. Verdadeiro quando ele cai. */
	bool AttackTarget(ATDGPrototypeController& Player, const ATDGCharacter& Body, FRun& Run, const FPoint& Point, bool bTakeShots)
	{
		const ATDGPrototypeTarget* Target = FindTarget(*Player.GetWorld(), Point.Target);
		if (!Target || !Target->CanBeTargeted())
		{
			HoldAim(Player, Run, false);
			return true;
		}

		const float TargetYaw = (Target->GetActorLocation() - Body.GetActorLocation()).Rotation().Yaw;
		const float ViewYaw = Player.GetCameraDirector()->GetViewYaw();
		const float MaxError = Point.bKnife ? 15.f : 40.f;
		if (!Run.bAimHeld && TDGAngleBetween(TargetYaw, Body.GetActorRotation().Yaw) > MaxError)
		{
			TArray<FKey> Keys = ChooseKeys(Run.Setup, TargetYaw, Body.GetActorRotation().Yaw, ViewYaw);
			if (Run.Setup == ETDGPrototypeSetup::A)
			{
				Keys.Remove(EKeys::W); // No tanque dá para virar sem sair do lugar.
			}
			HoldOnly(Player, Run, Keys);
			return false;
		}

		if (Point.bKnife)
		{
			HoldOnly(Player, Run, {});
			if (Run.Elapsed > Run.TapEnd + 0.3f) // Espera o golpe sair antes de repetir.
			{
				Tap(Player, Run, EKeys::LeftMouseButton, Run.UsesStrongStab() ? 0.7f : 0.1f);
			}
			return false;
		}

		if (!Run.bAimHeld)
		{
			HoldOnly(Player, Run, {});
		}
		HoldAim(Player, Run, true);
		const bool bOnTarget = Run.bLockOn || SteerAim(Player, Body, Run, *Target);
		if (!Body.GetCombat()->IsWeaponReady() || !bOnTarget)
		{
			Run.SinceReady = 0.f;
			return false;
		}
		if (Run.bLockOn && !Body.GetCombat()->GetLockedTarget())
		{
			// O alvo travado caiu e outro continua de pé: baixa a arma e ergue de novo.
			HoldAim(Player, Run, false);
			return false;
		}
		Run.SinceReady += Player.GetWorld()->GetDeltaSeconds();
		if (Run.SinceReady < 0.25f)
		{
			return false; // O tempo de uma pessoa ver a mira pronta.
		}
		if (bTakeShots && Run.ShotOf != Point.Target)
		{
			Run.ShotOf = Point.Target;
			Run.SinceReady = 0.f;
			FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") /
				FString::Printf(TEXT("mira_%s_%s.png"), *Describe(Run), Point.Target)), true, false);
			return false;
		}
		Tap(Player, Run, EKeys::LeftMouseButton);
		return false;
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
	int32 Targets = 0;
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
		Targets += Actor->IsA<ATDGPrototypeTarget>() ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("Há pelo menos cinco zonas (há %d)"), Zones.Num()), Zones.Num() >= 5);
	TestEqual(TEXT("Há duas portas"), Doors.Num(), 2);
	TestEqual(TEXT("Há cinco alvos"), Targets, 5);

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
	const FString Name = Describe(Run);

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
	if (Run.Elapsed > 90.f)
	{
		Test->AddError(FString::Printf(TEXT("%s: o percurso travou em X=%.0f Y=%.0f, antes do ponto %d. Mirando: %d, travado em: %s."), *Name, Location.X, Location.Y, Run.Waypoint,
			Body->GetCombat()->IsAiming(), *GetNameSafe(Body->GetCombat()->GetLockedTarget())));
		return true;
	}

	if (Run.TappedKey.IsValid())
	{
		if (Run.Elapsed < Run.TapEnd)
		{
			return false;
		}
		// Um quadro com a tecla solta. Apertá-la de novo já neste quadro não contaria
		// como outro toque.
		SendKey(*Player, Run.TappedKey, IE_Released);
		Run.TappedKey = FKey();
		return false;
	}

	if (Player->IsLockOn() != Run.bLockOn)
	{
		Tap(*Player, Run, EKeys::T);
		return false;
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
	if (ToPoint.Size() > 25.0 && !Run.bAimHeld && !Run.bAtPoint)
	{
		const float TargetYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(ToPoint.Y, ToPoint.X)));
		HoldOnly(*Player, Run, ChooseKeys(Run.Setup, TargetYaw, Body->GetActorRotation().Yaw, Player->GetCameraDirector()->GetViewYaw()));
		return false;
	}

	Run.bAtPoint = true; // Virar para o alvo pode tirar o corpo alguns centímetros do ponto.
	if (Point.Target && !AttackTarget(*Player, *Body, Run, Point, bTakeShots))
	{
		return false;
	}

	if (Point.bInteract && !Run.bInteracted)
	{
		if (!Body->GetInteraction()->GetFocus())
		{
			// Chegou de lado: vira para o objeto, como faria quem joga.
			const float FacingYaw = Run.Waypoint == 1 ? 0.f : (Run.Waypoint == 6 ? 90.f : 180.f);
			HoldOnly(*Player, Run, ChooseKeys(Run.Setup, FacingYaw, Body->GetActorRotation().Yaw, Player->GetCameraDirector()->GetViewYaw()));
			return false;
		}
		HoldOnly(*Player, Run, {});
		Tap(*Player, Run, EKeys::E);
		Run.bInteracted = true;
		return false;
	}

	Run.bInteracted = false;
	Run.bAtPoint = false;
	if (++Run.Waypoint < Route.Num())
	{
		return false;
	}

	if (Player->GetRecorder()->GetState() != ETDGRunState::Completed)
	{
		Test->AddError(Name + TEXT(": o interruptor foi usado, mas o percurso não foi concluído."));
		return true;
	}
	for (TActorIterator<ATDGPrototypeTarget> It(World); It; ++It)
	{
		Test->TestFalse(FString::Printf(TEXT("%s: %s caiu"), *Name, *It->GetActorNameOrLabel()), It->CanBeTargeted());
	}
	const FTDGRunCounters& Counters = Player->GetRecorder()->GetCounters();
	Test->TestEqual(Name + TEXT(": o registro conta os cinco"), Counters.TargetsDown, 5);
	Test->TestTrue(Name + TEXT(": e o disparo no alvo que a câmera não mostrava"), Counters.ShotsOffFrame >= 1);
	Test->AddInfo(FString::Printf(TEXT("%s: %d disparos, %d acertos (%d na cabeça), %d facadas, %d fora do quadro, %d toques, %.0f ms até o acerto"), *Name, Counters.Shots, Counters.ShotHits, Counters.HeadHits,
		Counters.Stabs, Counters.ShotsOffFrame, Counters.Touches, Counters.AimsWithHit > 0 ? Counters.AimToHitSeconds * 1000.0 / Counters.AimsWithHit : 0.0));
	Test->TestTrue(Name + TEXT(": a opção certa foi jogada até o fim"), Player->GetSetup() == Run.Setup && Player->IsLockOn() == Run.bLockOn);
	Test->TestTrue(Name + TEXT(": o mouse ajustou a mira, e só na mira pelo corpo"), (Run.MouseAdjust > 2.0) == !Run.bLockOn);
	Test->TestEqual(Name + TEXT(": a facada forte derruba em um golpe, a rápida em dois"), Counters.Stabs, Run.UsesStrongStab() ? 1 : 2);
	Test->TestTrue(Name + TEXT(": só a mira pelo corpo acerta a cabeça"), (Counters.HeadHits > 0) == !Run.bLockOn);
	if (Run.bLockOn)
	{
		Test->TestTrue(FString::Printf(TEXT("%s: mirar na cabeça gasta menos tiros que a trava (%d contra %d)"), *Name, Run.BodyAimShots, Counters.Shots), Run.BodyAimShots < Counters.Shots);
	}
	for (FRun& Other : Runs)
	{
		if (Other.Setup == Run.Setup && Other.bLockOn && !Run.bLockOn)
		{
			Other.BodyAimShots = Counters.Shots;
		}
	}
	Test->AddInfo(FString::Printf(TEXT("%s: percurso concluído em %.1f s, ajuste do mouse de até %.1f°"), *Name, Player->GetRecorder()->GetElapsedSeconds(), Run.MouseAdjust));
	Runs.RemoveAt(0);
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGRouteTest, "TerraDaGaroa.Prototype.SameRouteInEverySetup", TDGTestFlags)

bool FTDGRouteTest::RunTest(const FString& Parameters)
{
	TArray<TDGPrototypeMapTest::FRun> Runs;
	for (const bool bLockOn : { false, true })
	{
		for (const ETDGPrototypeSetup Setup : { ETDGPrototypeSetup::A, ETDGPrototypeSetup::B })
		{
			TDGPrototypeMapTest::FRun& Run = Runs.AddDefaulted_GetRef();
			Run.Setup = Setup;
			Run.SetupKey = Setup == ETDGPrototypeSetup::A ? EKeys::One : EKeys::Two;
			Run.bLockOn = bLockOn;
		}
	}

	AutomationOpenMap(TDGPrototypeMapTest::MapPackage);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlayRouteCommand(this, Runs));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
