// Terra da Garoa

#include "Components/StaticMeshComponent.h"
#include "Enemy/TDGEnemyProfile.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Prototype/TDGCreatureText.h"
#include "Prototype/TDGPrototypeTV.h"
#include "Sound/TDGNoiseConfig.h"
#include "Tests/TDGCreatureStage.h"
#include "Tests/TDGKeyboardPlayer.h"
#include "UnrealClient.h"
#include "Weather/TDGWeatherActor.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGCreatureTest
{
	// Pontos livres da planta, em cm.
	const FVector2D Reception(300, 300);
	const FVector2D Corridor(1000, 150);
	const FVector2D Office(1050, 650);
	const FVector2D Service(350, 800);
	const FVector2D Street(100, -500);

	/** Atrás da porta do escritório. Do corredor, uma batida aqui chega com uns 7 m de margem: ela investiga, mas não corre. */
	const FVector2D Behind(1300, 480);

	FString Describe(ETDGEnemyState State)
	{
		return UEnum::GetDisplayValueAsText(State).ToString();
	}

	/** Anota cada lugar aonde ela resolve ir. */
	struct FTrail
	{
		TArray<FVector> Places;

		void Watch(const ATDGEnemyController& Mind)
		{
			const TOptional<FVector>& Place = Mind.GetDestination();
			const bool bSearching = Mind.GetState() == ETDGEnemyState::Investigate || Mind.GetState() == ETDGEnemyState::Hunt;
			if (bSearching && Place && (Places.IsEmpty() || !Places.Last().Equals(*Place, 1.0)))
			{
				Places.Add(*Place);
			}
		}
	};

	/** T06: procura em poucos pontos, todos no cômodo de onde veio o ruído, e desiste. */
	struct FSearchScene : public FTDGCreatureScene
	{
		struct FCase
		{
			const TCHAR* What;
			FVector2D Noise;
			ETDGNoiseKind Kind;
		};
		const TArray<FCase> Cases = {
			{ TEXT("Do escritório, atrás da porta"), Behind, ETDGNoiseKind::DoorSlam },
			{ TEXT("Do próprio corredor"), FVector2D(1450, 180), ETDGNoiseKind::RunStep },
			{ TEXT("Da rua, pela janela"), FVector2D(1300, -200), ETDGNoiseKind::DoorSlam },
		};
		int32 Case = -1;
		bool bLeftPatrol = false;
		FTrail Trail;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Case < 0 || (bLeftPatrol && Stage.Mind->GetState() == ETDGEnemyState::Patrol))
			{
				if (Case >= 0)
				{
					Check(Test, Cases[Case]);
				}
				if (++Case == Cases.Num())
				{
					return true;
				}
				Elapsed = 0.01f;
				bLeftPatrol = false;
				Trail.Places.Reset();
				Stage.CloseDoors();
				Stage.Respawn(Corridor, Case + 1);
				Stage.MakeNoise(Cases[Case].Kind, Cases[Case].Noise);
			}
			bLeftPatrol |= Stage.Mind->GetState() == ETDGEnemyState::Investigate;
			Trail.Watch(*Stage.Mind);
			if (Elapsed > 40.f)
			{
				Test.AddError(FString::Printf(TEXT("T06: %s: 40 s depois, ela ainda está em %s."), Cases[Case].What, *Describe(Stage.Mind->GetState())));
				return true;
			}
			return false;
		}

		void Check(FAutomationTestBase& Test, const FCase& Played)
		{
			const ATDGRoomVolume* NoiseRoom = Stage.GetRoom(FVector(Played.Noise, 90.0));
			int32 Inside = 0;
			int32 Doorsteps = 0;
			for (const FVector& Place : Trail.Places)
			{
				(Stage.GetRoom(Place) == NoiseRoom ? Inside : Doorsteps)++;
			}
			const bool bCanEnter = !NoiseRoom->IsOutdoors();
			Test.TestEqual(FString::Printf(TEXT("T06: %s: pontos procurados no cômodo"), Played.What), Inside, bCanEnter ? GetDefault<UTDGEnemyProfile>()->SearchPoints : 0);
			Test.TestEqual(FString::Printf(TEXT("T06: %s: paradas antes da abertura"), Played.What), Doorsteps, NoiseRoom == Stage.GetRoom(FVector(Corridor, 90.0)) ? 0 : 1);
		}
	};

	/** T07: a mesma semente e o mesmo ruído, com o jogador em lugares diferentes. Ela não pode notar. */
	struct FNoCheatingScene : public FTDGCreatureScene
	{
		int32 Run = -1;
		int32 Moves = 0;
		TArray<FVector> First;
		TArray<ETDGEnemyState> FirstStates;
		TArray<ETDGEnemyState> States;
		FTrail Trail;

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			constexpr float Seconds = 25.f;
			if (Run < 0 || Elapsed > Seconds)
			{
				if (Run == 0)
				{
					First = Trail.Places;
					FirstStates = States;
					Test.TestTrue(FString::Printf(TEXT("T07: ela saiu para procurar (%d lugares)"), First.Num()), First.Num() >= 4);
				}
				else if (Run == 1)
				{
					Test.TestEqual(TEXT("T07: o jogador mudou de lugar quatro vezes, em silêncio"), Moves, 4);
					Test.TestEqual(TEXT("T07: ela foi ao mesmo número de lugares"), Trail.Places.Num(), First.Num());
					for (int32 Index = 0; Index < FMath::Min(First.Num(), Trail.Places.Num()); ++Index)
					{
						Test.TestTrue(FString::Printf(TEXT("T07: o %dº lugar é o mesmo"), Index + 1), First[Index].Equals(Trail.Places[Index], 1.0));
					}
					Test.TestTrue(TEXT("T07: e passou pelos mesmos estados"), States == FirstStates);
					return true;
				}
				++Run;
				Elapsed = 0.01f;
				Trail.Places.Reset();
				States.Reset();
				Stage.CloseDoors();
				Stage.MovePlayer(Street);
				Stage.Respawn(Corridor, 7);
				Stage.MakeNoise(ETDGNoiseKind::DoorSlam, Behind);
			}
			if (States.IsEmpty() || States.Last() != Stage.Mind->GetState())
			{
				States.Add(Stage.Mind->GetState());
			}
			Trail.Watch(*Stage.Mind);

			// Longe dos braços dela, mas dentro do prédio e até no cômodo em que ela procura.
			const TArray<TPair<float, FVector2D>> Hideouts = { { 1.f, Reception }, { 4.f, FVector2D(150, 800) }, { 9.f, FVector2D(1520, 720) }, { 16.f, FVector2D(700, 150) } };
			if (Run == 1 && Hideouts.IsValidIndex(Moves) && Elapsed > Hideouts[Moves].Key)
			{
				Stage.MovePlayer(Hideouts[Moves].Value);
				++Moves;
			}
			return false;
		}
	};

	/** T09: uma TV ligada a chama uma vez. Ela não procura quem ligou, porque não sabe quem foi. */
	struct FDistractionScene : public FTDGCreatureScene
	{
		int32 Turn = 0;
		bool bArrived = false;
		bool bTargetedTV = false;
		bool bLocatedTV = false;
		int32 LaterVisits = 0;
		ATDGPrototypeTV* TV = nullptr;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
			Stage.Respawn(FVector2D(800, 150), 3);
			TV = *TActorIterator<ATDGPrototypeTV>(Stage.World);
			TV->Interact(nullptr);
			Stage.Mind->OnStateChanged.AddLambda([&Test](ETDGEnemyState, ETDGEnemyState Next)
			{
				Test.TestFalse(TEXT("T09: ela nunca ataca"), Next == ETDGEnemyState::Attack);
			});
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const TOptional<FTDGEvidence>& Target = Stage.Mind->GetTarget();
			const bool bNear = FVector::Dist2D(Stage.Creature->GetActorLocation(), TV->GetActorLocation()) < 200.0;
			if (Turn < 2)
			{
				bTargetedTV |= Target && Target->Heard.Kind == ETDGNoiseKind::TV;
				bLocatedTV |= Target && FVector::Dist2D(Target->Heard.Place, TV->GetActorLocation()) < 150.0;
				bArrived |= bNear && bTargetedTV;
				if (bArrived && Stage.Mind->GetState() == ETDGEnemyState::Patrol)
				{
					Test.TestTrue(TEXT("T09: ela reconheceu a TV e foi até lá"), bTargetedTV);
					Test.TestTrue(TEXT("T09: já dentro do cômodo, ouviu de onde vinha, em vez de procurar ao acaso"), bLocatedTV);
					if (++Turn == 2)
					{
						// Agora fica ligada, e ela não pode voltar por causa dela.
						Elapsed = 0.01f;
						return false;
					}
					TV->Interact(nullptr);
					TV->Interact(nullptr); // Desligada e ligada de novo, chama outra vez.
					bArrived = false;
					bTargetedTV = false;
					bLocatedTV = false;
					Elapsed = 0.01f;
				}
				else if (Elapsed > 60.f)
				{
					Test.AddError(FString::Printf(TEXT("T09: na %dª vez, um minuto não bastou para ela ir à TV e voltar à ronda. Estado: %s."), Turn + 1, *Describe(Stage.Mind->GetState())));
					return true;
				}
				return false;
			}

			LaterVisits += Target && Target->Heard.bContinuous ? 1 : 0;
			if (Elapsed < 45.f)
			{
				return false;
			}
			Test.TestEqual(TEXT("T09: a TV que ela já viu não a chama de novo"), LaterVisits, 0);
			return true;
		}
	};

	/** Caçando ou procurando, ela segue o último ruído que reconheceu. E o primeiro encontrão sempre soa. */
	struct FChaseScene : public FTDGCreatureScene
	{
		const FVector2D Behind = FVector2D(650, 150);
		TSharedRef<int32> Alerts = MakeShared<int32>(0);
		int32 Step = 0;
		float StepEnd = 0.3f;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
			Stage.Respawn(FVector2D(800, 150), 5);
			Stage.Sound->OnNoise.AddLambda([Alerts = Alerts](const FTDGNoise& Noise) { *Alerts += Noise.Kind == ETDGNoiseKind::EnemyAlert ? 1 : 0; });
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const TOptional<FTDGEvidence>& Target = Stage.Mind->GetTarget();
			if (Step == 2 && FVector2D::Distance(FVector2D(Stage.Creature->GetActorLocation()), Behind) < 100.0)
			{
				StepEnd = Elapsed;
			}
			if (Elapsed < StepEnd)
			{
				return false;
			}
			switch (Step++)
			{
			case 0:
				Stage.MakeNoise(ETDGNoiseKind::DoorSlam, FVector2D(1100, 250));
				Test.TestTrue(TEXT("Uma porta batida perto a faz caçar"), Stage.Mind->GetState() == ETDGEnemyState::Hunt);
				Test.TestEqual(TEXT("e ela grita"), *Alerts, 1);
				StepEnd = Elapsed + 0.3f;
				return false;

			case 1:
				Stage.MakeNoise(ETDGNoiseKind::Step, Behind);
				Test.TestTrue(TEXT("Ela ouve um passo atrás dela"), Stage.Mind->GetMemory().GetAll().Num() == 2);
				Test.TestTrue(TEXT("mas, fraco assim, ele não a desvia"), Target && Target->Heard.Kind == ETDGNoiseKind::DoorSlam);
				Stage.MakeNoise(ETDGNoiseKind::RunStep, Behind);
				Test.TestTrue(TEXT("Alguém correndo desvia, mesmo mais baixo que a porta"), Target && Target->Heard.Kind == ETDGNoiseKind::RunStep);
				StepEnd = Elapsed + 5.f;
				return false;

			case 2:
				Test.TestTrue(TEXT("Ela chegou ao último ruído"), FVector2D::Distance(FVector2D(Stage.Creature->GetActorLocation()), Behind) < 100.0);
				Stage.MovePlayer(FVector2D(Stage.Creature->GetActorLocation() + Stage.Creature->GetActorForwardVector() * 70.0));
				StepEnd = Elapsed + 0.3f;
				return false;

			case 3:
				Test.TestEqual(TEXT("T33: o primeiro encontrão soa, mesmo logo depois de outro grito"), *Alerts, 2);
				Stage.MovePlayer(Street);
				StepEnd = Elapsed + GetDefault<UTDGEnemyProfile>()->GraceSeconds + 1.f;
				return false;

			default:
				Test.TestTrue(TEXT("Sem ouvir mais nada, ela procura onde encostou"), Stage.Mind->GetState() == ETDGEnemyState::Investigate && Target && Target->bTouch);
				Stage.MakeNoise(ETDGNoiseKind::RunStep, FVector2D(Stage.Creature->GetActorLocation()) + FVector2D(250, 0));
				Test.TestTrue(TEXT("mas quem corre ao lado a faz voltar a caçar"), Stage.Mind->GetState() == ETDGEnemyState::Hunt && Target && !Target->bTouch);
				Test.TestEqual(TEXT("e, tão perto do último grito, ela não grita de novo"), *Alerts, 2);
				return true;
			}
		}
	};

	/** Quem sai do alcance durante o aviso escapa do golpe, mas não do ouvido dela. */
	struct FMissedStrikeScene : public FTDGCreatureScene
	{
		TSharedRef<int32> Caught = MakeShared<int32>(0);
		int32 Step = 0;
		float StepEnd = 0.3f;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.Respawn(FVector2D(800, 150), 1);
			Stage.Mind->OnCaught.AddLambda([Caught = Caught](APawn&) { ++*Caught; });
			Stage.MovePlayer(FVector2D(866, 150));
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Elapsed < StepEnd)
			{
				return false;
			}
			const TOptional<FTDGEvidence>& Target = Stage.Mind->GetTarget();
			switch (Step++)
			{
			case 0:
				Test.TestTrue(TEXT("O primeiro encontrão a faz caçar"), Stage.Mind->GetState() == ETDGEnemyState::Hunt && Target && Target->bTouch);
				Stage.MovePlayer(Street);
				StepEnd = Elapsed + GetDefault<UTDGEnemyProfile>()->GraceSeconds + 0.1f;
				return false;

			case 1:
				Stage.MovePlayer(FVector2D(Stage.Creature->GetActorLocation() + Stage.Creature->GetActorForwardVector() * 70.0));
				StepEnd = Elapsed + 0.2f;
				return false;

			case 2:
				Test.TestTrue(TEXT("O segundo a faz atacar"), Stage.Mind->GetState() == ETDGEnemyState::Attack);
				Stage.MovePlayer(Street);
				StepEnd = Elapsed + 0.2f;
				return false;

			case 3:
				Stage.MakeNoise(ETDGNoiseKind::RunStep, FVector2D(Stage.Creature->GetActorLocation()) + FVector2D(500, 0));
				Test.TestTrue(TEXT("Ainda no aviso, ela já segue quem saiu correndo"), Stage.Mind->GetState() == ETDGEnemyState::Attack && Target && Target->Heard.Kind == ETDGNoiseKind::RunStep);
				StepEnd = Elapsed + GetDefault<UTDGEnemyProfile>()->WarningSeconds - 0.1f;
				return false;

			default:
				Test.TestTrue(TEXT("O golpe erra, e ela corre atrás do ruído"), Stage.Mind->GetState() == ETDGEnemyState::Hunt && Target && !Target->bTouch);
				Test.TestEqual(TEXT("Ninguém foi pego"), *Caught, 0);
				return true;
			}
		}
	};

	/** A caminho de um lugar, um ruído parecido não a faz mudar de ideia. Um bem melhor, sim. */
	struct FSteadyScene : public FTDGCreatureScene
	{
		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
			Stage.Respawn(FVector2D(1000, 150), 1);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Elapsed < 0.3f)
			{
				return false;
			}
			const auto Expect = [&](const TCHAR* What, double X)
			{
				const TOptional<FTDGEvidence>& Target = Stage.Mind->GetTarget();
				Test.TestTrue(What, Target && FMath::Abs(Target->Heard.Place.X - X) < 150.0);
			};
			Stage.MakeNoise(ETDGNoiseKind::RunStep, FVector2D(1550, 150));
			Test.TestTrue(TEXT("Alguém corre longe, e ela vai conferir"), Stage.Mind->GetState() == ETDGEnemyState::Investigate);
			Expect(TEXT("no lugar de onde veio"), 1550);

			Stage.MakeNoise(ETDGNoiseKind::TV, FVector2D(650, 150));
			Expect(TEXT("Um ruído que vale até 30% mais não a tira do caminho"), 1550);

			Stage.MakeNoise(ETDGNoiseKind::RunStep, FVector2D(700, 150));
			Expect(TEXT("Um que vale bem mais, tira"), 700);
			return true;
		}
	};

	/** A ronda passa pelos cômodos vizinhos e nunca sai para a rua. */
	struct FPatrolScene : public FTDGCreatureScene
	{
		int32 Seed = 0;
		TSet<const ATDGRoomVolume*> Chosen;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Seed > 0 && Elapsed < 0.3f)
			{
				return false;
			}
			if (Seed > 0)
			{
				const TOptional<FVector>& Place = Stage.Mind->GetDestination();
				Test.TestTrue(TEXT("Na ronda, ela sempre tem aonde ir"), Place.IsSet());
				Chosen.Add(Place ? Stage.GetRoom(*Place) : nullptr);
			}
			if (Seed == 20)
			{
				Test.TestFalse(TEXT("A rua não faz parte da ronda"), Chosen.Contains(Stage.GetRoom(FVector(Street, 90.0))));
				Test.TestEqual(TEXT("Da recepção, ela pode ficar ali ou ir a dois cômodos vizinhos"), Chosen.Num(), 3);
				return true;
			}
			Elapsed = 0.01f;
			Stage.Respawn(Reception, ++Seed);
			return false;
		}
	};

	/** Ela está escutando, e alguém abre a porta da rua e fica andando lá fora. Vai até a porta e escuta, sem ficar mudando de ideia. */
	struct FStreetScene : public FTDGCreatureScene
	{
		FTDGKeyboardPlayer Hands;
		TSharedRef<int32> Changes = MakeShared<int32>(0);
		bool bOpened = false;
		float ListeningAt = -1.f;
		float StoppedAt = -1.f;
		int32 Turns = 0;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(FVector2D(300, -200));
			Stage.Respawn(FVector2D(364, 311), 1);
			Stage.Mind->OnStateChanged.AddLambda([Changes = Changes](ETDGEnemyState, ETDGEnemyState) { ++*Changes; });
			Stage.MakeNoise(ETDGNoiseKind::SoftStep, FVector2D(364, 400)); // Fraco: ela só para e escuta.
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			Hands.Tick(Stage.World->GetDeltaSeconds());
			const ETDGEnemyState State = Stage.Mind->GetState();
			if (!bOpened)
			{
				if (Elapsed > 0.5f)
				{
					Test.TestTrue(TEXT("Ela estava parada, escutando"), State == ETDGEnemyState::Listen);
					ATDGPrototypeOpening* Door = TDGFindOpening(*Stage.World, TEXT("Porta_Rua"));
					Door->SetSpring(0.f); // Fechada, ela deixaria de ouvir os passos. Aqui a porta fica aberta a cena inteira.
					Door->Interact(nullptr);
					bOpened = true;
				}
				return false;
			}
			if (ListeningAt < 0.f)
			{
				const double ToDoor = FVector2D::Distance(FVector2D(Stage.Creature->GetActorLocation()), FVector2D(300, 0));
				if (State == ETDGEnemyState::Listen && ToDoor < 130.0)
				{
					ListeningAt = Elapsed;
					*Changes = 0;
				}
				else if (Elapsed > 6.f)
				{
					Test.AddError(FString::Printf(TEXT("Abriram a porta da rua a 3 m dela, e 6 s depois ela está a %.1f m da porta, em %s."), ToDoor / 100.0, *Describe(State)));
					return true;
				}
				return false;
			}
			if (Elapsed < ListeningAt + 8.f)
			{
				Turns += Hands.WalkTo(*Stage.Player, FVector2D(Turns % 2 == 0 ? 480 : 120, -200), ETDGGait::Walk) ? 1 : 0;
				return false;
			}
			if (StoppedAt < 0.f)
			{
				Hands.HoldOnly(*Stage.Player, {});
				StoppedAt = Elapsed;
				Test.TestTrue(TEXT("O jogador foi e voltou lá fora"), Turns >= 2);
				Test.TestEqual(TEXT("Enquanto há passos na rua, ela só escuta: trocas de estado"), *Changes, 0);
			}
			if (Elapsed > StoppedAt + 4.f)
			{
				Test.AddError(FString::Printf(TEXT("4 s de silêncio depois, ela ainda está em %s."), *Describe(State)));
				return true;
			}
			return State == ETDGEnemyState::Patrol;
		}
	};

	/** A rua é segura: encostada na porta aberta, ela não pega quem já saiu. */
	struct FSafeStreetScene : public FTDGCreatureScene
	{
		const FVector2D BesideDoor = FVector2D(300, 40);
		TSharedRef<int32> Touches = MakeShared<int32>(0);
		bool bInside = false;

		virtual void Start(FAutomationTestBase& Test) override
		{
			ATDGPrototypeOpening* Door = TDGFindOpening(*Stage.World, TEXT("Porta_Rua"));
			Door->Interact(nullptr);
			Door->Tick(10.f);
			Begin(-65.0);
		}

		void Begin(double PlayerOffset)
		{
			Elapsed = 0.01f;
			*Touches = 0;
			Stage.Respawn(BesideDoor, 1);
			Stage.Mind->OnTouched.AddLambda([Touches = Touches](bool) { ++*Touches; });
			Stage.MovePlayer(BesideDoor + FVector2D(0, PlayerOffset));
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			Stage.Creature->SetActorLocation(FVector(BesideDoor, Stage.Creature->GetActorLocation().Z)); // Sem isto, a ronda a levaria embora.
			if (Elapsed < 1.f)
			{
				return false;
			}
			if (bInside)
			{
				Test.TestEqual(TEXT("Do lado de dentro, à mesma distância, ela encosta"), *Touches, 1);
				return true;
			}
			Test.TestEqual(TEXT("Quem já está na rua não é tocado, nem ao alcance do braço"), *Touches, 0);
			bInside = true;
			Begin(65.0);
			return false;
		}
	};

	/** T33: no segundo encontrão ela pega, mesmo quem corre em frente, e avisa uma vez só. */
	struct FSecondTouchScene : public FTDGCreatureScene
	{
		struct FCount
		{
			int32 Touches = 0;
			int32 Warnings = 0;
			int32 Caught = 0;
		};
		TSharedRef<FCount> Count = MakeShared<FCount>();

		/** Primeiro, os dois já vêm correndo quando ela encosta. Depois, ele está parado e só corre ao ouvir o aviso. */
		int32 Case = 0;
		bool bRunning = false;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.Sound->OnNoise.AddLambda([Count = Count](const FTDGNoise& Noise) { Count->Warnings += Noise.Kind == ETDGNoiseKind::EnemyWarning ? 1 : 0; });
			TDGSendKey(*Stage.Player, EKeys::LeftShift, IE_Pressed);
			Begin();
		}

		void Begin()
		{
			Stage.Respawn(FVector2D(650, 150), 1);
			Stage.MovePlayer(FVector2D(716, 150));
			*Count = FCount();
			bRunning = false;
			Elapsed = 0.01f;
			Stage.Mind->OnTouched.AddLambda([Count = Count](bool) { ++Count->Touches; });
			Stage.Mind->OnCaught.AddLambda([Count = Count](APawn&) { ++Count->Caught; });
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			APawn* Runner = Stage.Player->GetPawn();
			if (!bRunning && Case == 0 && Count->Touches == 1)
			{
				const FVector Hers = Stage.Creature->GetActorLocation();
				if (Stage.Creature->GetVelocity().Size2D() > 400.0 && Hers.X > 850.0)
				{
					Stage.MovePlayer(FVector2D(Hers.X + 95.0, 150));
					Runner->GetMovementComponent()->Velocity = FVector(360, 0, 0);
					bRunning = true;
				}
				else if (Runner->GetActorLocation().Y > 0.0)
				{
					Stage.MovePlayer(Street);
					Stage.MakeNoise(ETDGNoiseKind::DoorSlam, FVector2D(1540, 150)); // Para ela atravessar o corredor correndo.
				}
			}
			bRunning |= Case == 1 && Count->Touches == 2;
			if (bRunning && Count->Caught == 0)
			{
				Runner->AddMovementInput(FVector::ForwardVector);
			}
			if (Count->Caught == 0 && Runner->GetActorLocation().X < 1500.0 && Elapsed < 8.f)
			{
				return false;
			}

			const TCHAR* What = Case == 0 ? TEXT("com os dois correndo") : TEXT("correndo só depois do aviso");
			Test.TestTrue(FString::Printf(TEXT("T33: %s, ele correu"), What), bRunning);
			Test.TestEqual(FString::Printf(TEXT("T33: %s, é pego no segundo encontrão"), What), Count->Caught, 1);
			Test.TestEqual(FString::Printf(TEXT("T33: %s, houve um aviso só"), What), Count->Warnings, 1);
			Test.TestEqual(FString::Printf(TEXT("T33: %s, encostou duas vezes"), What), Count->Touches, 2);
			if (++Case == 2)
			{
				TDGSendKey(*Stage.Player, EKeys::LeftShift, IE_Released);
				return true;
			}
			Begin();
			return false;
		}
	};

	/** T17: chega a cada cômodo vizinho com as portas fechadas. Com o vão bloqueado, desiste. */
	struct FDoorsScene : public FTDGCreatureScene
	{
		const TArray<TPair<FVector2D, FVector2D>> Trips = {
			{ Reception, Corridor }, { Corridor, Reception }, { Corridor, Office }, { Office, Corridor },
			{ Office, Service }, { Service, Office }, { Service, Reception }, { Reception, Service },
		};
		int32 Trip = -1;
		float Slowest = 0.f;
		const UTDGPortalComponent* GaveUpAt = nullptr;
		bool bGaveUp = false;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Trip == Trips.Num())
			{
				return TickBlocked(Test);
			}
			const bool bArrived = Trip >= 0 && Stage.GetRoom(Stage.Creature->GetActorLocation()) == Stage.GetRoom(FVector(Trips[Trip].Value, 90.0));
			if (Trip >= 0 && !bArrived && Elapsed < 15.f)
			{
				return false;
			}
			if (Trip >= 0)
			{
				Slowest = FMath::Max(Slowest, Elapsed);
				Test.TestTrue(FString::Printf(TEXT("T17: da %s à %s em até 15 s"), *Stage.GetRoom(FVector(Trips[Trip].Key, 90.0))->GetDisplayName().ToString(), *Stage.GetRoom(FVector(Trips[Trip].Value, 90.0))->GetDisplayName().ToString()), bArrived);
			}
			Elapsed = 0.01f;
			Stage.CloseDoors();
			if (++Trip == Trips.Num())
			{
				Test.AddInfo(FString::Printf(TEXT("T17: a travessia mais lenta levou %.1f s."), Slowest));
				StartBlocked(Test);
				return false;
			}
			Stage.Respawn(Trips[Trip].Key, Trip + 1);
			Stage.MakeNoise(ETDGNoiseKind::DoorSlam, Trips[Trip].Value);
			return false;
		}

		void StartBlocked(FAutomationTestBase& Test)
		{
			Test.AddExpectedMessage(TEXT("não conseguiu passar"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
			AActor* Block = Stage.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Block);
			Box->SetBoxExtent(FVector(45, 10, 105));
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Box->SetCanEverAffectNavigation(false);
			Block->SetRootComponent(Box);
			Box->RegisterComponent();
			Block->SetActorLocation(FVector(1100, 315, 105));

			Stage.Respawn(Corridor, 1);
			Stage.Mind->OnGaveUp.AddLambda([this](const UTDGPortalComponent* Door) { bGaveUp = true; GaveUpAt = Door; });
			Stage.MakeNoise(ETDGNoiseKind::DoorSlam, Office);
		}

		bool TickBlocked(FAutomationTestBase& Test)
		{
			if (bGaveUp && Stage.Mind->GetState() == ETDGEnemyState::Patrol)
			{
				Test.TestTrue(TEXT("T17: o registro diz em qual porta"), GaveUpAt == TDGFindOpening(*Stage.World, TEXT("Porta_Escritorio"))->GetPortal());
				Test.AddInfo(FString::Printf(TEXT("T17: desistiu e voltou à ronda em %.1f s."), Elapsed));
				return true;
			}
			if (Elapsed > 30.f)
			{
				Test.AddError(FString::Printf(TEXT("T17: com o vão bloqueado, ela não voltou à ronda em 30 s. Estado: %s."), *Describe(Stage.Mind->GetState())));
				return true;
			}
			return false;
		}
	};

	/**
	 * Ela imagina o lugar do ruído com um erro, que pode cair junto da parede. Do outro lado do vão
	 * sem saída, no meio do prédio, também há chão: ela não pode mirar nele e desistir na hora.
	 */
	struct FGuessScene : public FTDGCreatureScene
	{
		struct FPlace
		{
			FVector2D Noise;
			FVector2D Start;
		};
		TArray<FPlace> Places;
		int32 Current = -1;
		int32 Frame = 0;
		int32 Followed = 0;
		TArray<FString> Failed;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
			for (const FVector2D& Center : { Reception, Corridor, Office, Service })
			{
				// Todos os lugares em que cabe alguém, de meio em meio metro.
				const FBox Bounds = Stage.GetRoom(FVector(Center, 90.0))->GetBounds().ExpandBy(FVector(-45, -45, 0));
				for (double X = Bounds.Min.X; X <= Bounds.Max.X; X += 50.0)
				{
					for (double Y = Bounds.Min.Y; Y <= Bounds.Max.Y; Y += 50.0)
					{
						Places.Add({ FVector2D(X, Y), Center });
					}
				}
			}
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Frame-- > 0)
			{
				return false;
			}
			const bool bNewRoom = Current < 0 || (Places.IsValidIndex(Current + 1) && Places[Current + 1].Start != Places[Current].Start);
			if (bNewRoom && !Entering)
			{
				// Uma criatura nova em cada cômodo, com um instante para começar.
				Stage.Respawn(Places[Current + 1].Start, 5);
				Stage.Mind->OnFollowed.AddLambda([this](const FTDGEvidence&) { ++Followed; });
				Stage.Mind->OnGaveUp.AddLambda([this](const UTDGPortalComponent*) { Failed.Add(Places[Current].Noise.ToString()); });
				Entering = true;
				Frame = 10;
				return false;
			}
			Entering = false;
			if (++Current == Places.Num())
			{
				Test.TestTrue(FString::Printf(TEXT("Ela foi atrás de quase todos os ruídos (%d de %d)"), Followed, Places.Num()), Followed > Places.Num() / 2);
				Test.TestTrue(FString::Printf(TEXT("e sempre havia caminho até onde imaginou (falhou em %d: %s)"), Failed.Num(), *FString::Join(Failed, TEXT(", "))), Failed.IsEmpty());
				return true;
			}
			Stage.MakeNoise(ETDGNoiseKind::RunStep, Places[Current].Noise);
			Frame = 3; // Sem caminho, ela desiste em dois quadros.
			return false;
		}

	private:
		bool Entering = false;
	};

	/** T22: em silêncio, o tempo virar de seco para chuva e de volta não muda nada na ronda dela. */
	struct FWeatherScene : public FTDGCreatureScene
	{
		int32 Run = -1;
		int32 Turns = 0;
		TSharedRef<TArray<FString>> States = MakeShared<TArray<FString>>();
		TArray<FString> First;
		ATDGWeatherActor* Weather = nullptr;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(Street);
			Weather = *TActorIterator<ATDGWeatherActor>(Stage.World);
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			constexpr float Seconds = 60.f;
			constexpr float TurnSeconds = 2.f;
			if (Run == 1 && Elapsed > TurnSeconds * (Turns + 1))
			{
				Weather->SetRaining(++Turns % 2 == 1);
			}
			if (Run >= 0 && Elapsed < Seconds)
			{
				return false;
			}
			if (Run == 0)
			{
				First = *States;
				Test.TestTrue(FString::Printf(TEXT("T22: em um minuto de ronda, ela para e anda várias vezes (%d trocas)"), First.Num()), First.Num() >= 6);
			}
			else if (Run == 1)
			{
				Test.TestTrue(TEXT("T22: o tempo virou quase trinta vezes"), Turns >= 28);
				Test.TestTrue(FString::Printf(TEXT("T22: e as trocas de estado foram as mesmas, nos mesmos instantes (%d e %d)"), First.Num(), States->Num()), *States == First);
				return true;
			}
			++Run;
			Elapsed = 0.01f;
			Stage.CloseDoors();
			Stage.Respawn(Service, 4);
			States->Reset(); // Só depois: a anterior ainda ouviu as portas se fechando.
			Stage.Mind->OnStateChanged.AddLambda([this](ETDGEnemyState, ETDGEnemyState Next)
			{
				States->Add(FString::Printf(TEXT("%.2f %s"), Elapsed, *Describe(Next)));
			});
			return false;
		}
	};

	/**
	 * Nenhuma morte sem aviso: com trovão e tudo aberto, o grito e o rosnado ainda chegam a quem está
	 * ao alcance dela. Usa a tabela do mapa, que também precisa ter um áudio para cada ruído.
	 */
	struct FWarningsScene : public FTDGCreatureScene
	{
		virtual bool Tick(FAutomationTestBase& Test) override
		{
			UTDGSoundSubsystem& Sound = *Stage.Sound;
			for (TActorIterator<ATDGPrototypeOpening> It(Stage.World); It; ++It)
			{
				It->GetPortal()->SetOpen(true);
			}
			Sound.StartOutdoors(ETDGNoiseKind::Thunder);
			Sound.RemoveListener(Stage.Mind); // Só as contas. Se ela ouvisse, responderia com um grito dela.

			// Onde ela pode estar. O último é a porta da rua, com o jogador já do lado de fora.
			TArray<FVector> Places;
			for (const ATDGRoomVolume* Room : Sound.GetRooms())
			{
				const FBox Bounds = Room->GetBounds().ExpandBy(FVector(-100, -100, 0));
				for (const double X : { Bounds.Min.X, Bounds.GetCenter().X, Bounds.Max.X })
				{
					for (const double Y : { Bounds.Min.Y, Bounds.GetCenter().Y, Bounds.Max.Y })
					{
						if (!Room->IsOutdoors())
						{
							Places.Add(FVector(X, Y, 90));
						}
					}
				}
			}
			Places.Add(FVector(300, 50, 90));

			FTDGNoise Noise;
			const FDelegateHandle Handle = Sound.OnNoise.AddLambda([&Noise](const FTDGNoise& Now) { Noise = Now; });
			const double Reach = CastChecked<ATDGEnemy>(Stage.Creature)->GetProfile().StrikeReach;
			float Worst = TNumericLimits<float>::Max();
			FString WorstCase;
			for (const FVector& Her : Places)
			{
				for (const ETDGNoiseKind Kind : { ETDGNoiseKind::EnemyAlert, ETDGNoiseKind::EnemyWarning })
				{
					Sound.MakeNoise(Kind, Her, nullptr);
					for (const FVector& Side : { FVector(Reach, 0, 0), FVector(-Reach, 0, 0), FVector(0, Reach, 0), FVector(0, -Reach, 0) })
					{
						const FTDGSoundSum Sum = Sound.Measure(Noise, Her + Side, 1.f);
						if (Sum.GetMargin() < Worst)
						{
							Worst = Sum.GetMargin();
							WorstCase = FString::Printf(TEXT("ela em %s, ele em %s: %s"), *Her.ToCompactString(), *(Her + Side).ToCompactString(), *TDGCreatureText::Describe(Sum));
						}
					}
				}
			}
			Sound.OnNoise.Remove(Handle);
			Test.TestEqual(TEXT("Nove pontos em cada um dos quatro cômodos, e a porta da rua"), Places.Num(), 37);
			Test.TestTrue(FString::Printf(TEXT("No trovão, os avisos chegam com folga a quem está ao alcance dela. O pior caso: %s"), *WorstCase), Worst > 5.f);

			const UEnum* Kinds = StaticEnum<ETDGNoiseKind>();
			for (int32 Index = 0; Index < Kinds->NumEnums() - 1; ++Index)
			{
				// Respiração não soa para quem joga: é a dele.
				const ETDGNoiseKind Kind = static_cast<ETDGNoiseKind>(Kinds->GetValueByIndex(Index));
				const bool bSilent = Kind == ETDGNoiseKind::Unknown || Kind == ETDGNoiseKind::Breath;
				const FTDGNoiseEntry* Entry = Sound.GetConfig().Find(Kind);
				Test.TestEqual(FString::Printf(TEXT("%s tem áudio na tabela do mapa"), *Kinds->GetNameStringByIndex(Index)), Entry && Entry->Sound, !bSilent);

				// Uma fonte contínua sem laço se calaria no meio, e um ruído solto com laço nunca acabaria.
				const bool bContinuous = Kind == ETDGNoiseKind::TV || Kind == ETDGNoiseKind::Rain || Kind == ETDGNoiseKind::DialTone || Kind == ETDGNoiseKind::RingbackTone || Kind == ETDGNoiseKind::BusyTone;
				Test.TestEqual(FString::Printf(TEXT("%s só repete se é contínuo"), *Kinds->GetNameStringByIndex(Index)), Entry && Entry->Sound && Entry->Sound->IsLooping(), bContinuous);
			}
			return true;
		}
	};

	/** Cada estado precisa de uma silhueta própria. Com -TDGShots, salva uma imagem de cada uma. */
	struct FPosesScene : public FTDGCreatureScene
	{
		int32 Pose = -1;
		TArray<FString> Seen;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Stage.MovePlayer(FVector2D(480, 120));
			Stage.Respawn(FVector2D(330, 260), 1);
			Stage.Mind->UnPossess();
			Stage.Creature->SetActorRotation(FRotator(0, -95, 0)); // De três quartos para a câmera.
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Elapsed < 0.5f)
			{
				return false;
			}
			Elapsed = 0.01f;
			const UEnum* States = StaticEnum<ETDGEnemyState>();
			if (++Pose == States->NumEnums() - 1)
			{
				return true;
			}
			Stage.Creature->ShowState(static_cast<ETDGEnemyState>(Pose));

			FString Silhouette;
			for (const UActorComponent* Component : Stage.Creature->GetComponents())
			{
				if (const UStaticMeshComponent* Part = Cast<UStaticMeshComponent>(Component))
				{
					Silhouette += Part->GetComponentTransform().ToString();
				}
			}
			Test.TestFalse(FString::Printf(TEXT("%s tem uma pose só sua"), *Describe(static_cast<ETDGEnemyState>(Pose))), Seen.Contains(Silhouette));
			Seen.Add(Silhouette);
			TDGTakeShot(FString::Printf(TEXT("pose_%d"), Pose));
			return false;
		}
	};
}

#define TDG_CREATURE_SCENE(Class, Path, Scene) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Path, TDGTestFlags) \
	bool Class::RunTest(const FString& Parameters) \
	{ \
		TDGPlayScene<TDGCreatureTest::Scene>(*this); \
		return true; \
	}

TDG_CREATURE_SCENE(FTDGCreatureSearchTest, "TerraDaGaroa.Creature.SearchesFewPlaces", FSearchScene)
TDG_CREATURE_SCENE(FTDGCreatureNoCheatingTest, "TerraDaGaroa.Creature.DoesNotCheat", FNoCheatingScene)
TDG_CREATURE_SCENE(FTDGCreatureDistractionTest, "TerraDaGaroa.Creature.FollowsDistraction", FDistractionScene)
TDG_CREATURE_SCENE(FTDGCreatureChaseTest, "TerraDaGaroa.Creature.ChasesTheLatest", FChaseScene)
TDG_CREATURE_SCENE(FTDGCreatureMissedStrikeTest, "TerraDaGaroa.Creature.MissedStrikeFollows", FMissedStrikeScene)
TDG_CREATURE_SCENE(FTDGCreatureSteadyTest, "TerraDaGaroa.Creature.KeepsHerMind", FSteadyScene)
TDG_CREATURE_SCENE(FTDGCreaturePatrolTest, "TerraDaGaroa.Creature.PatrolsInside", FPatrolScene)
TDG_CREATURE_SCENE(FTDGCreatureStreetTest, "TerraDaGaroa.Creature.ListensToTheStreet", FStreetScene)
TDG_CREATURE_SCENE(FTDGCreatureSafeStreetTest, "TerraDaGaroa.Creature.StreetIsSafe", FSafeStreetScene)
TDG_CREATURE_SCENE(FTDGCreatureSecondTouchTest, "TerraDaGaroa.Creature.SecondTouchCatches", FSecondTouchScene)
TDG_CREATURE_SCENE(FTDGCreatureDoorsTest, "TerraDaGaroa.Creature.OpensDoors", FDoorsScene)
TDG_CREATURE_SCENE(FTDGCreatureGuessTest, "TerraDaGaroa.Creature.ReachesEveryGuess", FGuessScene)
TDG_CREATURE_SCENE(FTDGCreatureWeatherTest, "TerraDaGaroa.Creature.IgnoresTheWeather", FWeatherScene)
TDG_CREATURE_SCENE(FTDGCreaturePosesTest, "TerraDaGaroa.Creature.PosesAreDistinct", FPosesScene)
TDG_CREATURE_SCENE(FTDGCreatureWarningsTest, "TerraDaGaroa.Creature.WarningsBeatTheThunder", FWarningsScene)

#undef TDG_CREATURE_SCENE

#endif // WITH_DEV_AUTOMATION_TESTS
