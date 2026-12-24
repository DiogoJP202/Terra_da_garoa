// Terra da Garoa

#include "Combat/TDGAttackState.h"
#include "Combat/TDGCombatComponent.h"
#include "Combat/TDGWeaponConfig.h"
#include "Components/StaticMeshComponent.h"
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
		Character.GetCombat()->SetWeapons(Gun, Knife);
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
		Character->GetCombat()->Attack();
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

#endif // WITH_DEV_AUTOMATION_TESTS
