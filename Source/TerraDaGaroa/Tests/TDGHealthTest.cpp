// Terra da Garoa

#include "Character/TDGLocomotionComponent.h"
#include "Data/TDGCatalog.h"
#include "Encounter/TDGCapturePolicy.h"
#include "Encounter/TDGEncounter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Health/TDGHealthComponent.h"
#include "Inventory/TDGInventoryComponent.h"
#include "Inventory/TDGItemDefinition.h"
#include "Inventory/TDGItemUse.h"
#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypeMatch.h"
#include "Tests/TDGInteractionWitness.h"
#include "Tests/TDGScreenSteps.h"
#include "UI/TDGConditionWidget.h"
#include "UI/TDGInventoryScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGHealthRulesTest, "TerraDaGaroa.Health.Conditions", TDGTestFlags)

bool FTDGHealthRulesTest::RunTest(const FString& Parameters)
{
	const FTDGConditionLimits Limits;
	const TPair<float, ETDGCondition> Cases[] = {
		{ 1.f, ETDGCondition::Stable }, { 0.76f, ETDGCondition::Stable }, { 0.75f, ETDGCondition::Hurt }, { 0.51f, ETDGCondition::Hurt },
		{ 0.5f, ETDGCondition::Serious }, { 0.25f, ETDGCondition::Critical }, { 0.01f, ETDGCondition::Critical }, { 0.f, ETDGCondition::Dead }, { -1.f, ETDGCondition::Dead },
	};
	for (const TPair<float, ETDGCondition>& Case : Cases)
	{
		TestTrue(FString::Printf(TEXT("Com %.0f%% da vida"), Case.Key * 100.f), TDGHealthRules::GetCondition(Case.Key, Limits) == Case.Value);
	}

	FTDGConditionLimits Swapped;
	Swapped.Hurt = 0.2f;
	Swapped.Critical = 0.8f;
	TestTrue(TEXT("Limites fora de ordem: vale a pior condição que servir"), TDGHealthRules::GetCondition(0.6f, Swapped) == ETDGCondition::Critical);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGHealthComponentTest, "TerraDaGaroa.Health.NobodyDiesTwice", TDGTestFlags)

bool FTDGHealthComponentTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	UTDGHealthComponent& Health = *Body.GetHealth();
	const UCharacterMovementComponent& Movement = *Body.GetCharacterMovement();
	UTDGInteractionWitness& Witness = *NewObject<UTDGInteractionWitness>();
	Witness.Watch(Health);
	TestEqual(TEXT("Começa inteiro"), Health.GetHealth(), 100.f);
	TestFalse(TEXT("Inteiro, não se cura"), Health.Heal(10.f));
	TestFalse(TEXT("Dano zero não é dano"), Health.Damage(0.f));

	TestTrue(TEXT("Perde 40"), Health.Damage(40.f) && Health.GetHealth() == 60.f && Health.GetCondition() == ETDGCondition::Hurt);
	TestTrue(TEXT("A cura não passa do máximo"), Health.Heal(500.f) && Health.GetHealth() == 100.f);

	Health.SetHeld(true);
	TestTrue(TEXT("Preso, não age nem anda"), Health.IsIncapacitated() && Movement.MovementMode == MOVE_None);
	Health.SetHeld(false);
	TestTrue(TEXT("Solto, volta a andar"), !Health.IsIncapacitated() && Movement.MovementMode == MOVE_Walking);

	Health.SetHeld(true);
	TestTrue(TEXT("Um golpe maior que a vida mata"), Health.Damage(150.f) && Health.IsDead() && Health.GetHealth() == 0.f);
	TestFalse(TEXT("Morto, não perde mais nada"), Health.Damage(10.f));
	TestFalse(TEXT("nem se cura"), Health.Heal(10.f));
	Health.SetHeld(false);
	TestTrue(TEXT("Largar quem morreu não o põe de pé"), Health.IsIncapacitated() && Movement.MovementMode == MOVE_None);

	Health.Restore(70.f);
	TestTrue(TEXT("Só o save traz de volta"), Health.GetHealth() == 70.f && !Health.IsIncapacitated() && Movement.MovementMode == MOVE_Walking);
	Health.Restore(-5.f);
	TestFalse(TEXT("Um save estragado não devolve um morto"), Health.IsDead());
	// Quem morre preso já tinha caído: um segundo aviso repetiria a tela de morte.
	TestEqual(TEXT("Cada queda é avisada uma vez"), FString::Join(Witness.Told, TEXT(", ")), FString(TEXT("caiu, levantou, caiu, levantou")));
	World.ForwardErrorMessages(this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGBandageTest, "TerraDaGaroa.Health.BandageIsNotWasted", TDGTestFlags)

bool FTDGBandageTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	ATDGCharacter& Body = *World.SpawnPlayer<ATDGPlayerController>();
	UTDGInventoryComponent& Bag = *Body.GetInventory();
	UTDGItemDefinition& Bandage = *NewObject<UTDGItemDefinition>();
	Bandage.Id = TEXT("Bandage");
	Bandage.bUsable = true;
	Bandage.MaxStack = 3;
	Bandage.Healing = 30.f;
	TestTrue(TEXT("Pega três"), Bag.Add(Bandage, 3));

	const FTDGInteractionResult Refused = TDGItemUse::Use(Body, 0);
	TestTrue(TEXT("Sem ferimento, recusa e diz por quê"), !Refused.bDone && !Refused.Message.IsEmpty());
	TestEqual(TEXT("e não gasta"), Bag.GetState().Count(Bandage), 3);

	Body.GetHealth()->Damage(50.f);
	TestTrue(TEXT("Ferido, usa"), TDGItemUse::Use(Body, 0).bDone);
	TestEqual(TEXT("recupera uma parte"), Body.GetHealth()->GetHealth(), 80.f);
	TestEqual(TEXT("e gasta um só"), Bag.GetState().Count(Bandage), 2);

	Body.GetHealth()->Damage(500.f);
	TestFalse(TEXT("Morto, não usa"), TDGItemUse::Use(Body, 0).bDone);
	TestEqual(TEXT("e também não gasta"), Bag.GetState().Count(Bandage), 2);
	World.ForwardErrorMessages(this);
	return true;
}

namespace TDGHealthTest
{
	/** Usar a gaze pelo teclado, e ver no monitor. */
	struct FMonitorScene : FTDGScreenSteps
	{
		FString Word() const
		{
			const UTDGConditionWidget* Monitor = Screen<UTDGInventoryScreen>() ? Cast<UTDGConditionWidget>(Screen<UTDGInventoryScreen>()->GetWidgetFromName(TEXT("Condition"))) : nullptr;
			return Monitor ? Monitor->GetText().ToString() : FString();
		}

		virtual void Start(FAutomationTestBase&) override
		{
			Then([this](FAutomationTestBase& Test)
			{
				Body().GetInventory()->Add(*TDGCatalog::Find<UTDGItemDefinition>(TEXT("Gauze")), 2);
				Interface().OpenItems();
				Test.TestEqual(TEXT("Inteiro"), Word(), FString(TEXT("ESTÁVEL")));
			}, 0.3f);
			Keys({ EKeys::Enter, EKeys::Enter });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestEqual(TEXT("Sem ferimento, a gaze não é gasta"), Body().GetInventory()->GetSlots()[0].Quantity, 2);
				Interface().Close();
				Body().GetHealth()->Damage(70.f);
				Interface().OpenItems();
				Test.TestEqual(TEXT("Depois de dois sustos"), Word(), FString(TEXT("GRAVE")));
			});
			Keys({ EKeys::Enter, EKeys::Enter });
			Then([this](FAutomationTestBase& Test)
			{
				Test.TestTrue(TEXT("Curar não fecha o inventário"), Interface().IsOpen());
				Test.TestEqual(TEXT("e o monitor já mudou"), Word(), FString(TEXT("FERIDO")));
				Test.TestEqual(TEXT("com uma gaze a menos"), Body().GetInventory()->GetSlots()[0].Quantity, 1);
				Interface().Close();
			});
		}
	};

	/**
	 * Ser pego três vezes no mapa da criatura, com um ATDGEncounter no lugar da partida: ferir, soltar,
	 * fugir. Na quarta, a vida acaba.
	 */
	struct FCaptureScene : FTDGCreatureScene
	{
		static constexpr int32 Cycles = 3;

		ATDGEncounter* Encounter = nullptr;
		FTDGKeyboardPlayer Hands;
		TArray<float> HealthSeen;
		int32 Cycle = 0;
		int32 Judged = 0;
		int32 Deaths = 0;
		float Since = 0.f;
		bool bWasHeld = false;
		bool bWasFree = true;
		bool bAsked = false;

		ATDGCharacter& Body() const { return *Stage.Player->GetPawn<ATDGCharacter>(); }

		virtual void Start(FAutomationTestBase&) override
		{
			TActorIterator<ATDGPrototypeMatch>(Stage.World)->Destroy();
			Encounter = Stage.World->SpawnActor<ATDGEncounter>();
			Stage.Sound->OnJudged.AddLambda([this](const FTDGNoise& Noise, const FTDGSoundSum&) { Judged += Noise.Kind == ETDGNoiseKind::Thunder ? 1 : 0; });
			Stage.Creature->SetActorLocation(FVector(1050, 650, 90), false, nullptr, ETeleportType::TeleportPhysics);
		}

		/** Colado nela, sem dar chance de errar. */
		void Stick() const
		{
			Body().SetActorLocation(Stage.Creature->GetActorLocation() + Stage.Creature->GetActorForwardVector() * 64.0, false, nullptr, ETeleportType::TeleportPhysics);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			UTDGHealthComponent& Health = *Body().GetHealth();
			Since += Stage.World->GetDeltaSeconds();
			if (Since > 15.f)
			{
				Test.AddError(FString::Printf(TEXT("O ciclo %d parou no meio."), Cycle + 1));
				return true;
			}

			if (!Encounter->IsHolding())
			{
				if (bWasHeld)
				{
					bWasHeld = false;
					Since = 0.f;
					++Cycle;
					CheckRelease(Test);
				}
				if (Cycle > 0 && Since < GetDefault<UTDGCapturePolicy>()->GraceSeconds - 0.1f)
				{
					Test.TestTrue(TEXT("Na folga ela não ataca, nem com alguém colado"), Stage.Mind->GetState() != ETDGEnemyState::Attack);
					Hands.HoldOnly(*Stage.Player, { EKeys::S, EKeys::LeftShift });
					bRan |= Body().GetVelocity().Size2D() > 100.0;
					return false;
				}
				if (Cycle > 0 && !bAsked)
				{
					bAsked = true;
					Test.TestTrue(TEXT("As teclas de andar voltaram a valer"), bRan);
					Hands.HoldOnly(*Stage.Player, {});
					Health.Restore(Cycle < Cycles ? 100.f : 40.f);
				}
				if (Stage.Mind->GetState() != ETDGEnemyState::Attack)
				{
					Stick();
				}
				return false;
			}

			// Presa. Cada quadro aqui é uma chance de ferir de novo, e não pode.
			if (!bWasHeld)
			{
				bWasHeld = true;
				bAsked = false;
				bRan = false;
				Since = 0.f;
				Test.TestTrue(TEXT("Quem é pego não anda nem abre menu"), Health.IsIncapacitated() && Body().GetCharacterMovement()->MovementMode == MOVE_None && !Stage.Player->GetInterface()->OpenItems());
				HeldAt = Body().GetActorLocation();
				Hands.HoldOnly(*Stage.Player, { EKeys::S, EKeys::LeftShift });
			}
			if (Cycle < Cycles)
			{
				Test.TestEqual(TEXT("Ser pego custa 40, uma vez só"), Health.GetHealth(), 60.f);
			}
			else
			{
				Test.TestTrue(TEXT("A quarta vez mata"), Health.IsDead());
				Hands.HoldOnly(*Stage.Player, {});
				return Since > 1.f; // Antes de o mapa reabrir.
			}
			Test.TestTrue(TEXT("Preso, as teclas não o tiram do lugar"), Body().GetActorLocation().Equals(HeldAt, 2.0));
			return false;
		}

		void CheckRelease(FAutomationTestBase& Test)
		{
			Test.TestFalse(TEXT("Solto, pode agir de novo"), Body().GetHealth()->IsIncapacitated());
			Test.TestFalse(TEXT("Ela também soltou"), Stage.Mind->IsHoldingSomeone());
			Test.TestTrue(TEXT("e sua memória começou do zero"), !Stage.Mind->GetTarget().IsSet());
			Test.TestFalse(TEXT("O menu volta a abrir"), Stage.Player->GetInterface()->IsBlocked());

			// Um ouvinte esquecido julgaria o mesmo ruído duas vezes.
			Judged = 0;
			Stage.MakeNoise(ETDGNoiseKind::Thunder, FVector2D(300, 800));
			Test.TestEqual(TEXT("Ela está registrada uma vez só para ouvir"), Judged, 1);
		}

		FVector HeldAt = FVector::ZeroVector;
		bool bRan = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGMonitorTest, "TerraDaGaroa.Health.MonitorAndGauze", TDGTestFlags)

bool FTDGMonitorTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGHealthTest::FMonitorScene>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGCaptureTest, "TerraDaGaroa.Health.CaughtAndReleased", TDGTestFlags)

bool FTDGCaptureTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGHealthTest::FCaptureScene>(*this);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
