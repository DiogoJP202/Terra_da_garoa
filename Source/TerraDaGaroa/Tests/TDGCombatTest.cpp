// Terra da Garoa

#include "Camera/TDGFrame.h"
#include "Combat/TDGAttackState.h"
#include "Combat/TDGCombatComponent.h"
#include "Combat/TDGWeaponConfig.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeDoor.h"
#include "Prototype/TDGPrototypeTarget.h"
#include "Tests/TDGTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCombatTest
{
	/** Armas do teste. As do jogo ficam em Data Assets e podem mudar sem quebrar isto. */
	void GiveWeapons(const ATDGCharacter& Character)
	{
		UTDGWeaponConfig* Gun = NewObject<UTDGWeaponConfig>();
		UTDGWeaponConfig* Knife = NewObject<UTDGWeaponConfig>();
		Knife->Range = 120.f;
		Knife->Radius = 25.f;
		Knife->WindUp = 0.1f;
		Knife->Recovery = 0.4f;

		UTDGWeaponConfig* Heavy = NewObject<UTDGWeaponConfig>();
		Heavy->Damage = 2.f;
		Heavy->Range = 120.f;
		Heavy->Radius = 25.f;
		Heavy->WindUp = 0.1f;
		Heavy->Recovery = 0.8f;
		Heavy->ChargeTime = 0.5f;
		Heavy->PushDistance = 150.f;
		Character.GetCombat()->SetWeapons(Gun, Knife, Heavy);
	}

	/** Segura o botão da facada por este tempo e solta. */
	void Stab(FTDGTestWorld& World, const ATDGCharacter& Character, float HeldSeconds)
	{
		Character.GetCombat()->Attack();
		World.Advance(HeldSeconds);
		Character.GetCombat()->ReleaseAttack();
	}

	ATDGPrototypeTarget* SpawnTarget(FTDGTestWorld& World, double X, double Y = 0.0)
	{
		return World.GetTestWorld()->SpawnActor<ATDGPrototypeTarget>(FVector(X, Y, 87), FRotator::ZeroRotator);
	}

	/** Ergue a arma, dispara uma vez e a baixa. */
	void ShootOnce(FTDGTestWorld& World, const ATDGCharacter& Character)
	{
		Character.GetCombat()->SetAiming(true);
		World.Advance(0.5f);
		Character.GetCombat()->Attack();
		World.Advance(0.1f);
		Character.GetCombat()->SetAiming(false);
		World.Advance(1.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGAttackTimingTest, "TerraDaGaroa.Combat.AttackTiming", TDGTestFlags)

bool FTDGAttackTimingTest::RunTest(const FString& Parameters)
{
	FTDGAttackState Gun;
	Gun.Raise(0.3f);
	TestTrue(TEXT("Clicar enquanto a arma sobe é aceito"), Gun.Request(0.f, 0.6f));
	TestFalse(TEXT("Mas o tiro espera a arma subir"), Gun.Advance(0.2f));
	TestTrue(TEXT("E sai quando ela termina"), Gun.Advance(0.2f));
	TestFalse(TEXT("Um clique, um tiro"), Gun.Advance(0.1f));
	TestFalse(TEXT("Durante a recuperação não há outro"), Gun.Request(0.f, 0.6f));
	Gun.Advance(0.6f);
	TestTrue(TEXT("Depois dela há"), Gun.Request(0.f, 0.6f));

	Gun.Lower();
	TestFalse(TEXT("Baixar a arma cancela o tiro que não saiu"), Gun.Advance(1.f));
	TestTrue(TEXT("Sem nada em andamento, o estado fica ocioso"), Gun.IsIdle());

	FTDGAttackState Knife;
	Knife.Request(0.1f, 0.5f);
	TestFalse(TEXT("A facada tem preparação"), Knife.Advance(0.05f));
	Knife.Raise(0.3f);
	TestTrue(TEXT("Erguer a arma no meio não atrasa a facada"), Knife.Advance(0.06f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGShotObstacleTest, "TerraDaGaroa.Combat.ShotStopsAtObstacles", TDGTestFlags)

bool FTDGShotObstacleTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGPrototypeTarget* Target = TDGCombatTest::SpawnTarget(World, 600.0);
	const ATDGCharacter* Character = World.SpawnPlayer();
	TDGCombatTest::GiveWeapons(*Character);
	World.Advance(0.2f);

	AActor* Wall = World.SpawnBlock(FVector(300, 0, 150), FVector(10, 200, 150));
	TDGCombatTest::ShootOnce(World, *Character);
	TestTrue(TEXT("A parede para o tiro"), Target->CanBeTargeted());
	Wall->Destroy();

	// Dobradiça ao lado da linha de tiro: fechada, a folha a atravessa.
	ATDGPrototypeDoor* Door = World.GetTestWorld()->SpawnActor<ATDGPrototypeDoor>(FVector(300, -60, 0), FRotator::ZeroRotator);
	Door->GetMesh()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Door->GetMesh()->SetRelativeScale3D(FVector(0.06, 1.18, 2.08));
	Door->GetMesh()->SetRelativeLocation(FVector(0, 60, 105));
	TDGCombatTest::ShootOnce(World, *Character);
	TestTrue(TEXT("A porta fechada também"), Target->CanBeTargeted());

	Door->Interact(nullptr);
	World.Advance(1.5f);
	TDGCombatTest::ShootOnce(World, *Character);
	TestFalse(TEXT("Com a porta aberta o tiro passa e derruba o alvo"), Target->CanBeTargeted());

	Target->Reset();
	TestTrue(TEXT("Reiniciar põe o alvo de pé"), Target->CanBeTargeted());

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGKnifeReachTest, "TerraDaGaroa.Combat.KnifeReach", TDGTestFlags)

bool FTDGKnifeReachTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const ATDGCharacter* Character = World.SpawnPlayer();
	TDGCombatTest::GiveWeapons(*Character);
	World.Advance(0.2f);

	TArray<bool> Hits;
	Character->GetCombat()->OnAttack.AddLambda([&Hits](const FTDGAttackResult& Result)
	{
		if (!Result.bAimed)
		{
			Hits.Add(Result.bHitTarget);
		}
	});
	const auto Stab = [&World, &Hits, Character](const FVector& TargetLocation)
	{
		ATDGPrototypeTarget* Target = TDGCombatTest::SpawnTarget(World, TargetLocation.X, TargetLocation.Y);
		Hits.Reset();
		TDGCombatTest::Stab(World, *Character, 0.05f);
		World.Advance(1.f);
		Target->Destroy();
		return Hits.Num() == 1 && Hits[0];
	};

	TestTrue(TEXT("Acerta quem está perto e à frente"), Stab(FVector(100, 0, 0)));
	TestTrue(TEXT("A lâmina tem folga lateral"), Stab(FVector(90, 35, 0)));
	TestFalse(TEXT("Não acerta quem está longe"), Stab(FVector(200, 0, 0)));
	TestFalse(TEXT("Nem quem está atrás"), Stab(FVector(-90, 0, 0)));

	World.SpawnBlock(FVector(50, 0, 150), FVector(5, 200, 150));
	TestFalse(TEXT("Nem através da parede"), Stab(FVector(95, 0, 0)));

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGStabChargeTest, "TerraDaGaroa.Combat.TapOrHoldStab", TDGTestFlags)

bool FTDGStabChargeTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const FTransform Place(FVector(100, 0, 87));
	ATDGPrototypeTarget* Target = World.GetTestWorld()->SpawnActorDeferred<ATDGPrototypeTarget>(ATDGPrototypeTarget::StaticClass(), Place);
	Target->SetMaxHealth(2.f);
	Target->FinishSpawning(Place);
	const ATDGCharacter* Character = World.SpawnPlayer();
	TDGCombatTest::GiveWeapons(*Character);
	UTDGCombatComponent* Combat = Character->GetCombat();
	World.Advance(0.2f);

	TArray<bool> Heavy;
	Combat->OnAttack.AddLambda([&Heavy](const FTDGAttackResult& Result) { Heavy.Add(Result.bHeavy); });

	Combat->Attack();
	World.Advance(0.3f);
	TestEqual(TEXT("Segurando, nada sai"), Heavy.Num(), 0);
	TestTrue(TEXT("A carga aparece pela metade"), Combat->GetCharge() > 0.4f && Combat->GetCharge() < 0.8f);
	Combat->ReleaseAttack();
	World.Advance(0.15f);
	TestTrue(TEXT("Soltar antes da hora dá uma facada rápida"), Heavy.Num() == 1 && !Heavy[0]);
	TestTrue(TEXT("Que não derruba um alvo de vida 2"), Target->CanBeTargeted());

	// Aperta de novo ainda na recuperação da primeira.
	TDGCombatTest::Stab(World, *Character, 0.6f);
	World.Advance(0.15f);
	TestTrue(TEXT("A recuperação não conta como carga"), Heavy.Num() == 2 && !Heavy[1]);
	World.Advance(1.f);

	Target->Reset();
	TDGCombatTest::Stab(World, *Character, 0.6f);
	World.Advance(0.15f);
	TestTrue(TEXT("Segurar até o fim dá a facada forte"), Heavy.Num() == 3 && Heavy[2]);
	TestFalse(TEXT("Que derruba o mesmo alvo com um golpe"), Target->CanBeTargeted());
	World.Advance(1.f);

	Combat->Attack();
	World.Advance(0.6f);
	Combat->SetAiming(true);
	World.Advance(0.5f);
	Combat->ReleaseAttack();
	World.Advance(0.5f);
	TestEqual(TEXT("Erguer a arma desiste da carga"), Heavy.Num(), 3);
	TestEqual(TEXT("E ela some"), Combat->GetCharge(), 0.f);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGStabPushTest, "TerraDaGaroa.Combat.StrongStabPushes", TDGTestFlags)

bool FTDGStabPushTest::RunTest(const FString& Parameters)
{
	/** A que distância fica, logo depois da facada, um alvo que vinha avançando. */
	const auto GapAfterStab = [this](float HeldSeconds)
	{
		FTDGTestWorld World;
		const ATDGCharacter* Character = World.SpawnPlayer();
		TDGCombatTest::GiveWeapons(*Character);
		World.Advance(0.2f);

		// Lento e já perto: não chega a encostar antes do golpe.
		const FTransform Place(FVector(115, 0, 87));
		ATDGPrototypeTarget* Target = World.GetTestWorld()->SpawnActorDeferred<ATDGPrototypeTarget>(ATDGPrototypeTarget::StaticClass(), Place);
		Target->SetMaxHealth(10.f);
		Target->SetupApproach(20.f, FVector(0, 0, 150), FVector(300, 300, 150));
		Target->FinishSpawning(Place);

		TDGCombatTest::Stab(World, *Character, HeldSeconds);
		World.Advance(0.9f);
		World.ForwardErrorMessages(this);
		return Target->GetActorLocation().X;
	};
	const double Quick = GapAfterStab(0.05f);
	const double Strong = GapAfterStab(0.6f);
	TestTrue(FString::Printf(TEXT("A facada rápida não o afasta (está a %.0f cm)"), Quick), Quick < 115.0);
	TestTrue(FString::Printf(TEXT("A forte o empurra (está a %.0f cm)"), Strong), Strong > 220.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGApproachTest, "TerraDaGaroa.Combat.TargetApproaches", TDGTestFlags)

bool FTDGApproachTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const FTransform Start(FRotator::ZeroRotator, FVector(600, 0, 87));
	ATDGPrototypeTarget* Target = World.GetTestWorld()->SpawnActorDeferred<ATDGPrototypeTarget>(ATDGPrototypeTarget::StaticClass(), Start);
	Target->SetupApproach(150.f, FVector(500, 0, 150), FVector(300, 300, 150));
	Target->FinishSpawning(Start);
	int32 Touches = 0;
	Target->OnTouch.AddLambda([&Touches]() { ++Touches; });

	ATDGCharacter* Character = World.SpawnPlayer();
	World.Advance(1.f);
	TestTrue(TEXT("Fora da área, o alvo espera"), Target->GetActorLocation().Equals(Start.GetLocation(), 0.1));

	Character->SetActorLocation(FVector(260, 0, 90));
	AActor* Wall = World.SpawnBlock(FVector(450, 0, 150), FVector(10, 200, 150));
	World.Advance(3.f);
	TestTrue(TEXT("Uma parede no caminho o segura"), Target->GetActorLocation().X > 460.0);
	TestEqual(TEXT("Sem encostar no jogador"), Touches, 0);

	Wall->Destroy();
	World.Advance(2.f);
	TestEqual(TEXT("Sem ela, encosta uma vez"), Touches, 1);
	const double Gap = Target->GetDistanceTo(Character);
	TestTrue(FString::Printf(TEXT("E recua (está a %.0f cm)"), Gap), Gap > 150.0);

	Target->TakeDamage(1.f, FDamageEvent(), nullptr, nullptr);
	const FVector Fallen = Target->GetActorLocation();
	World.Advance(1.f);
	TestTrue(TEXT("Caído, para de andar"), Target->GetActorLocation().Equals(Fallen, 0.1));

	Character->SetActorLocation(FVector(-300, 0, 90));
	Target->Reset();
	World.Advance(1.f);
	TestTrue(TEXT("Reiniciar o devolve ao lugar, à espera"), Target->GetActorLocation().Equals(Start.GetLocation(), 0.1) && Target->CanBeTargeted());

	Character->SetActorLocation(FVector(260, 0, 90));
	World.Advance(1.f);
	TestTrue(TEXT("E ele avança de novo quando o jogador volta"), Target->GetActorLocation().X < 500.0);

	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGFrameTest, "TerraDaGaroa.Combat.TargetInFrame", TDGTestFlags)

bool FTDGFrameTest::RunTest(const FString& Parameters)
{
	const FTDGFrameView View; // Na origem, olhando para +X, com 90° de campo.
	const auto Project = [&View](const FVector& Point) { return View.Project(Point); };

	TestTrue(TEXT("À frente está no centro do quadro"), Project(FVector(500, 0, 0)).bInside && Project(FVector(500, 0, 0)).Position.IsNearlyZero());
	TestTrue(TEXT("Mais alto aparece mais acima"), Project(FVector(500, 0, 100)).Position.Y < 0.0);
	TestFalse(TEXT("A 50° para o lado está fora de um campo de 90°"), Project(FVector(500, 596, 0)).bInside);
	TestTrue(TEXT("E a seta vai para a direita"), FMath::IsNearlyEqual(Project(FVector(500, 596, 0)).Position.X, 1.0, 0.001));

	const FTDGFramePoint Behind = Project(FVector(-500, 100, 0));
	TestFalse(TEXT("Atrás da câmera está fora"), Behind.bInside);
	TestTrue(TEXT("E a seta não aponta para o lado trocado"), Behind.Position.X > 0.0);

	FTDGFrameView Tilted;
	Tilted.Location = FVector(100, -50, 300);
	Tilted.Rotation = FRotator(-35, 120, 0);
	Tilted.FieldOfView = 70.f;
	const FVector2D Position(0.4, -0.7);
	const FTDGFramePoint Back = Tilted.Project(Tilted.Location + Tilted.Deproject(Position) * 800.0);
	TestTrue(TEXT("Da tela para o mundo e de volta dá a mesma posição"), Back.bInside && Back.Position.Equals(Position, 0.001));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
