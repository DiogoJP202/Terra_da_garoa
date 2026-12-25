// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Prototype/TDGPhoneCallComponent.h"
#include "Prototype/TDGPrototypeNote.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Prototype/TDGPrototypeRoomPhone.h"
#include "Tests/TDGCreatureSeries.h"
#include "Tests/TDGKeyboardPlayer.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPhoneMapTest
{
	template <typename TActor>
	TActor* FindActor(const UWorld* World)
	{
		TActorIterator<TActor> It(World);
		return It ? *It : nullptr;
	}

	ATDGPrototypeRoomPhone* FindPhone(const UWorld* World, const TCHAR* Extension)
	{
		for (TActorIterator<ATDGPrototypeRoomPhone> It(World); It; ++It)
		{
			if (It->GetExtension() == Extension)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** O que o bilhete promete é o que o orelhão alcança. */
	struct FPuzzleScene : public FTDGCreatureScene
	{
		virtual bool Tick(FAutomationTestBase& Test) override
		{
			ATDGPrototypePayphone* Payphone = FindActor<ATDGPrototypePayphone>(Stage.World);
			const ATDGPrototypeNote* Note = FindActor<ATDGPrototypeNote>(Stage.World);
			if (!Test.TestTrue(TEXT("O mapa tem orelhão e bilhete"), Payphone && Note))
			{
				return true;
			}
			const auto GetRoomOf = [this](const ATDGPrototypePhone& Phone) { return Stage.GetRoom(Phone.GetHandset().GetComponentLocation()); };
			Test.TestTrue(TEXT("O orelhão fica na rua"), GetRoomOf(*Payphone) && GetRoomOf(*Payphone)->IsOutdoors());

			TSet<const ATDGRoomVolume*> Rooms;
			TSet<FString> Extensions;
			for (TActorIterator<ATDGPrototypeRoomPhone> It(Stage.World); It; ++It)
			{
				const FString& Extension = It->GetExtension();
				Rooms.Add(GetRoomOf(**It));
				Extensions.Add(Extension);
				Test.TestTrue(FString::Printf(TEXT("O ramal %s cabe no orelhão e está no bilhete"), *Extension), Extension.Len() == ATDGPrototypePayphone::ExtensionDigits && Note->GetContents().ToString().Contains(Extension));
				Payphone->GetCall().StartNumber();
				Payphone->GetCall().Call(Extension);
				Test.TestTrue(FString::Printf(TEXT("Ligar para %s toca aquele telefone"), *Extension), It->GetState() == ETDGRoomPhoneState::Ringing);
			}
			Payphone->GetCall().StartNumber();
			Test.TestTrue(TEXT("São dois telefones, um em cada cômodo, com ramais diferentes"), Rooms.Num() == 2 && Extensions.Num() == 2 && !Rooms.Contains(GetRoomOf(*Payphone)));
			return true;
		}
	};

	/** Uma ligação por teclas de verdade: chegar correndo, discar, sair, voltar, discar outro ramal e sair andando. */
	struct FKeysScene : public FTDGCreatureScene
	{
		using FKeyEvent = TPair<FKey, EInputEvent>;

		ATDGPrototypePayphone* Phone = nullptr;
		ATDGCharacter* Body = nullptr;
		FTDGKeyboardPlayer Hands;
		TArray<TFunction<bool()>> Steps;
		int32 Step = 0;
		int32 Sent = 0;

		/** Tempo no passo atual. */
		float Since = 0.f;
		FVector Place = FVector::ZeroVector;

		double GetWalked() const { return FVector::Dist2D(Body->GetActorLocation(), Place); }
		ETDGCallState GetCall() const { return Phone->GetCall().GetState(); }

		void Send(const FKey& Key, EInputEvent Event)
		{
			TDGSendKey(*Stage.Player, Key, Event);
		}

		/** Um acontecimento por quadro, na ordem dada. */
		bool SendAll(const TArray<FKeyEvent>& Events)
		{
			if (Events.IsValidIndex(Sent))
			{
				Send(Events[Sent].Key, Events[Sent].Value);
				++Sent;
				return false;
			}
			return true;
		}

		virtual void Start(FAutomationTestBase& Test) override
		{
			Phone = FindActor<ATDGPrototypePayphone>(Stage.World);
			Body = Stage.Player->GetPawn<ATDGCharacter>();
			Stage.Creature->Destroy(); // Ela atenderia no meio do teste.
			Stage.MovePlayer(FVector2D(720, -330));
			Phone->GetCall().OnChanged.AddLambda([&Test](ETDGCallState State) { Test.AddInfo(FString::Printf(TEXT("Ligação: %d"), static_cast<int32>(State))); });

			// Chega correndo e aperta E sem soltar as teclas de andar.
			Steps.Add([this]()
			{
				Hands.WalkTowards(*Stage.Player, 90.f, ETDGGait::Run);
				return Body->GetVelocity().Size2D() > 200.0 && Body->GetInteraction()->GetFocus() == Phone;
			});
			Steps.Add([this]() { Send(EKeys::E, IE_Pressed); return true; });
			Steps.Add([this, &Test]()
			{
				if (Since < 0.5f)
				{
					return false;
				}
				Place = Body->GetActorLocation();
				Test.TestTrue(TEXT("Chegar correndo e apertar E pega o fone, e a tecla segurada não o larga"), Phone->IsInUse());
				Test.TestTrue(TEXT("O corpo para, com as teclas de andar ainda apertadas"), Body->GetVelocity().Size2D() < 1.0);
				Test.TestTrue(TEXT("e some, porque a câmera está na cabeça dele"), Body->IsHidden() && Stage.Player->GetViewTarget() == Phone);
				Send(EKeys::E, IE_Released);
				return true;
			});
			Steps.Add([this, &Test]()
			{
				if (Since < 0.5f)
				{
					return false;
				}
				Test.TestTrue(TEXT("Continua parado, com o fone na mão"), Phone->IsInUse() && GetWalked() < 1.0);
				Hands.HoldOnly(*Stage.Player, {});
				return true;
			});

			// Quem digita rápido aperta um número antes de soltar o anterior.
			Steps.Add([this]()
			{
				return SendAll({ { EKeys::Two, IE_Pressed }, { EKeys::One, IE_Pressed }, { EKeys::Two, IE_Released }, { EKeys::Three, IE_Pressed },
					{ EKeys::One, IE_Released }, { EKeys::One, IE_Pressed }, { EKeys::Three, IE_Released }, { EKeys::One, IE_Released } });
			});
			Steps.Add([this, &Test]()
			{
				Test.TestEqual(TEXT("Nenhum número se perde"), Phone->GetTyped(), FString(TEXT("2131")));
				return true;
			});
			Steps.Add([this]() { return GetCall() == ETDGCallState::Ringing; });
			Steps.Add([this, &Test]()
			{
				Test.TestTrue(FString::Printf(TEXT("A mão leva perto de 3 s para discar 2131 (%.1f s)"), DialSeconds), DialSeconds > 2.f && DialSeconds < 4.5f);
				Test.TestTrue(TEXT("e o telefone do serviço toca"), FindPhone(Stage.World, TEXT("2131"))->GetState() == ETDGRoomPhoneState::Ringing);
				Send(EKeys::E, IE_Pressed);
				return true;
			});
			Steps.Add([this, &Test]()
			{
				if (Since < 0.4f)
				{
					return false;
				}
				Test.TestTrue(TEXT("E larga o fone, e a tecla segurada não o pega de novo"), !Phone->IsInUse() && GetCall() == ETDGCallState::Ringing);
				Test.TestTrue(TEXT("O corpo volta a aparecer, parado, na câmera da rua"), !Body->IsHidden() && GetWalked() < 1.0 && Stage.Player->GetViewTarget() != Phone);
				Send(EKeys::E, IE_Released);
				return true;
			});

			// Volta e disca o outro ramal pelo teclado numérico.
			Steps.Add([this]() { return Since > 0.2f; });
			Steps.Add([this]() { Send(EKeys::E, IE_Pressed); return true; });
			Steps.Add([this, &Test]()
			{
				if (Since < 0.1f)
				{
					return false;
				}
				Test.TestTrue(TEXT("E de novo volta ao fone"), Phone->IsInUse());
				Sent = 0;
				Send(EKeys::E, IE_Released);
				return true;
			});
			Steps.Add([this]()
			{
				return SendAll({ { EKeys::NumPadTwo, IE_Pressed }, { EKeys::NumPadTwo, IE_Released }, { EKeys::NumPadOne, IE_Pressed }, { EKeys::NumPadOne, IE_Released },
					{ EKeys::NumPadOne, IE_Pressed }, { EKeys::NumPadOne, IE_Released }, { EKeys::NumPadFour, IE_Pressed }, { EKeys::NumPadFour, IE_Released } });
			});
			Steps.Add([this, &Test]()
			{
				if (GetCall() != ETDGCallState::Ringing)
				{
					return false;
				}
				Test.TestTrue(TEXT("O teclado numérico também disca, e a ligação anterior cai"),
					FindPhone(Stage.World, TEXT("2114"))->GetState() == ETDGRoomPhoneState::Ringing && FindPhone(Stage.World, TEXT("2131"))->GetState() == ETDGRoomPhoneState::OnHook);
				return true;
			});

			// Uma tecla de andar larga o fone e já anda.
			Steps.Add([this]() { Send(EKeys::S, IE_Pressed); return true; });
			Steps.Add([this, &Test]()
			{
				if (Since < 0.4f)
				{
					return false;
				}
				Test.TestTrue(FString::Printf(TEXT("Uma tecla de andar larga o fone e já anda (%.0f cm)"), GetWalked()), !Phone->IsInUse() && GetWalked() > 20.0);
				Send(EKeys::S, IE_Released);
				return true;
			});
			Steps.Add([this]() { return Since > 0.4f; });
			Steps.Add([this]() { Place = Body->GetActorLocation(); return true; });
			Steps.Add([this, &Test]()
			{
				if (Since < 0.5f)
				{
					return false;
				}
				Test.TestTrue(TEXT("Solta a tecla, ele para"), GetWalked() < 1.0);
				return true;
			});
		}

		float DialSeconds = 0.f;

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			const float Delta = Stage.World->GetDeltaSeconds();
			Hands.Tick(Delta);
			Since += Delta;
			if (Since > 12.f)
			{
				Test.AddError(FString::Printf(TEXT("O passo %d não terminou."), Step));
				return true;
			}
			if (Steps[Step]())
			{
				DialSeconds = Since;
				Since = 0.f;
				++Step;
			}
			return Step == Steps.Num();
		}
	};

	/** Recomeçar com o fone na mão e o telefone tocando não deixa nada para a partida seguinte. */
	struct FRestartSeries : public FTDGMatchSeries
	{
		TWeakObjectPtr<ATDGPrototypeMatch> Now;
		int32 Matches = 0;
		int32 Frame = 0;
		bool bSent = false;
		FVector Place = FVector::ZeroVector;

		FRestartSeries()
		{
			Package = TDGPhoneMapPackage;
		}

		virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) override
		{
			if (Now != &Match)
			{
				Now = &Match;
				Frame = 0;
				++Matches;
			}
			++Frame;
			ATDGPrototypePayphone* Phone = FindActor<ATDGPrototypePayphone>(Match.GetWorld());
			if (Matches == 1)
			{
				if (Frame == 1)
				{
					Phone->Interact(Player.GetPawn());
					for (const int32 Digit : { 2, 1, 3, 1 })
					{
						Phone->Press(Digit);
					}
				}
				if (!bSent && Phone->GetCall().GetState() == ETDGCallState::Ringing)
				{
					bSent = true;
					TDGSendKey(Player, EKeys::R, IE_Pressed);
				}
				if (Frame > 1200)
				{
					Test.AddError(TEXT("A partida não recomeçou."));
				}
				return Frame > 1200;
			}
			if (Frame == 1)
			{
				Test.TestTrue(TEXT("O orelhão volta ao gancho, e ninguém o usa"), !Phone->IsInUse() && Phone->GetCall().GetState() == ETDGCallState::HungUp);
				Place = Player.GetPawn()->GetActorLocation();
				TDGSendKey(Player, EKeys::W, IE_Pressed);
			}
			if (Frame < 40)
			{
				return false;
			}
			const double Walked = FVector::Dist2D(Player.GetPawn()->GetActorLocation(), Place);
			Test.TestTrue(FString::Printf(TEXT("e as teclas de andar são do corpo outra vez (%.0f cm)"), Walked), Walked > 30.0);
			TDGSendKey(Player, EKeys::W, IE_Released);
			return true;
		}
	};

	/** Em cada lugar do puzzle, o que quem joga pode usar dali. Com -TDGShots, salva uma imagem de cada um. */
	struct FWithinReach : public FTDGCreatureScene
	{
		struct FPose
		{
			const TCHAR* Name;
			FVector2D Place;
			float Yaw;
			const AActor* Focus;
			TFunction<void()> Act;
		};
		TArray<FPose> Poses;
		int32 Current = -1;
		float Since = 0.f;
		bool bTaken = false;

		virtual void Start(FAutomationTestBase& Test) override
		{
			APawn* Body = Stage.Player->GetPawn();
			ATDGPrototypePayphone* Payphone = FindActor<ATDGPrototypePayphone>(Stage.World);
			ATDGPrototypeNote* Note = FindActor<ATDGPrototypeNote>(Stage.World);
			ATDGPrototypeRoomPhone* Service = FindPhone(Stage.World, TEXT("2131"));
			ATDGPrototypeRoomPhone* Reception = FindPhone(Stage.World, TEXT("2114"));
			Stage.Mind->Destroy(); // Vira uma estátua. Solta, ela pegaria quem posa ao lado.

			const auto Dial = [Payphone]()
			{
				for (const int32 Digit : { 2, 1, 3, 1 })
				{
					Payphone->Press(Digit);
				}
			};
			const auto SendTo = [this](const FVector& Place) { Stage.Creature->SetActorLocation(FVector(Place.X, Place.Y, 90.0), false, nullptr, ETeleportType::TeleportPhysics); };
			const auto Answer = [SendTo](ATDGPrototypeRoomPhone* Phone) { SendTo(Phone->GetActorLocation() + Phone->GetActorForwardVector() * 80.0); };
			Poses = {
				{ TEXT("rua"), { 300, -300 }, 90.f, nullptr, []() {} },
				{ TEXT("orelhao"), { 720, -160 }, 90.f, Payphone, []() {} },
				{ TEXT("recepcao"), { 300, 120 }, 90.f, nullptr, []() {} },
				{ TEXT("bilhete"), { 430, 325 }, 90.f, Note, []() {} },
				{ TEXT("lendo"), { 430, 325 }, 90.f, Note, [Body]() { Body->FindComponentByClass<UTDGInteractionComponent>()->TryInteract(); } },
				{ TEXT("tom-de-linha"), { 720, -160 }, 90.f, nullptr, [Payphone, Body]() { Payphone->Interact(Body); } },
				{ TEXT("discando"), { 720, -160 }, 90.f, nullptr, Dial },
				{ TEXT("chamando"), { 720, -160 }, 90.f, nullptr, []() {} },
				{ TEXT("fone-pendurado"), { 720, -170 }, 90.f, Payphone, [Payphone]() { Payphone->Leave(); } },
				{ TEXT("servico-tocando"), { 120, 720 }, -90.f, nullptr, []() {} },
				{ TEXT("servico-atendido"), { 300, 860 }, -120.f, nullptr, [Answer, Service]() { Answer(Service); } },
				{ TEXT("servico-caido"), { 120, 720 }, -90.f, Service, [SendTo]() { SendTo(FVector(750, 850, 0)); } },
				{ TEXT("recepcao-atendida"), { 100, 150 }, 0.f, nullptr, [Answer, Reception]() { Reception->StartRinging(); Answer(Reception); } },
				{ TEXT("recepcao-caido"), { 460, 510 }, 90.f, Reception, [SendTo]() { SendTo(FVector(750, 850, 0)); } },
			};
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			Since += Stage.World->GetDeltaSeconds();
			if (Current >= 0)
			{
				const FPose& Pose = Poses[Current];
				if (Since < 1.8f)
				{
					return false;
				}
				if (!bTaken)
				{
					bTaken = true;
					const AActor* Focus = Stage.Player->GetPawn<ATDGCharacter>()->GetInteraction()->GetFocus();
					Test.TestTrue(FString::Printf(TEXT("%s: dá para usar %s (oferecido: %s)"), Pose.Name, Pose.Focus ? *Pose.Focus->GetActorNameOrLabel() : TEXT("nada"), Focus ? *Focus->GetActorNameOrLabel() : TEXT("nada")), Focus == Pose.Focus);
					if (FCString::Strcmp(Pose.Name, TEXT("lendo")) == 0)
					{
						Test.TestTrue(TEXT("Usar o bilhete mostra o texto dele"), FindActor<ATDGPrototypeNote>(Stage.World)->IsBeingRead());
					}
					TDGTakeShot(FString::Printf(TEXT("place-%02d-%s"), Current + 1, Pose.Name));
				}
				if (Since < 2.f)
				{
					return false; // A imagem é tirada depois do pedido, então a cena não pode mudar já.
				}
			}
			Since = 0.f;
			bTaken = false;
			if (!Poses.IsValidIndex(++Current))
			{
				return true;
			}
			Stage.MovePlayer(Poses[Current].Place);
			Stage.Player->GetPawn()->SetActorRotation(FRotator(0.f, Poses[Current].Yaw, 0.f));
			Poses[Current].Act();
			return false;
		}
	};

	/** Uma imagem por quadro do orelhão em uso, para conferir a mão e o disco a olho. */
	struct FCloseUpShots : public FTDGCreatureScene
	{
		ATDGPrototypePayphone* Phone = nullptr;
		int32 Frame = 0;

		virtual void Start(FAutomationTestBase& Test) override
		{
			Phone = FindActor<ATDGPrototypePayphone>(Stage.World);
			const FVector Front = Phone->GetActorLocation() + Phone->GetActorForwardVector() * 95.0;
			Stage.MovePlayer(FVector2D(Front));
			Stage.Player->GetPawn()->SetActorRotation(FRotator(0.0, Phone->GetActorRotation().Yaw + 180.0, 0.0));
		}

		virtual bool Tick(FAutomationTestBase& Test) override
		{
			if (Elapsed < 1.5f)
			{
				return false;
			}
			if (Frame == 0)
			{
				TDGTakeShot(TEXT("phone-street"));
			}
			else if (Frame == 3)
			{
				Phone->Interact(Stage.Player->GetPawn());
			}
			else if (Frame == 9)
			{
				for (const int32 Digit : { 2, 9 })
				{
					Phone->Press(Digit);
				}
			}
			if (Frame >= 6 && Frame < 100)
			{
				TDGTakeShot(FString::Printf(TEXT("phone-%03d"), Frame));
			}
			if (Frame == 101)
			{
				Phone->Leave();
			}
			return ++Frame > 104;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhonePuzzleTest, "TerraDaGaroa.Phone.NoteMatchesThePhones", TDGTestFlags)

bool FTDGPhonePuzzleTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGPhoneMapTest::FPuzzleScene>(*this, TDGPhoneMapPackage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneKeysTest, "TerraDaGaroa.Phone.KeysDialAndLeave", TDGTestFlags)

bool FTDGPhoneKeysTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGPhoneMapTest::FKeysScene>(*this, TDGPhoneMapPackage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneReachTest, "TerraDaGaroa.Phone.WithinReach", TDGTestFlags)

bool FTDGPhoneReachTest::RunTest(const FString& Parameters)
{
	TDGPlayScene<TDGPhoneMapTest::FWithinReach>(*this, TDGPhoneMapPackage);
	return true;
}

TDG_MATCH_SERIES(FTDGPhoneRestartTest, "TerraDaGaroa.Phone.RestartHangsUp", TDGPhoneMapTest::FRestartSeries)

/** Precisa de GPU e de -TDGShots. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneShotsTest, "TDGLong.Phone.CloseUpShots", TDGTestFlags)

bool FTDGPhoneShotsTest::RunTest(const FString& Parameters)
{
	TDGSetNextWeather(FParse::Param(FCommandLine::Get(), TEXT("TDGRain")));
	AutomationOpenMap(TDGPhoneMapPackage, true);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlaySceneCommand(this, MakeShared<TDGPhoneMapTest::FCloseUpShots>()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
