// Terra da Garoa

#include "Misc/AutomationTest.h"
#include "Prototype/TDGPrototypePayphone.h"
#include "Tests/TDGCreatureStage.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TDGPhoneMapTest
{
	const TCHAR* const Package = TEXT("/Game/TDG/Prototypes/Phone/L_Prototype_Phone");

	template <typename TActor>
	TActor* FindActor(const UWorld* World)
	{
		TActorIterator<TActor> It(World);
		return It ? *It : nullptr;
	}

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

/** Precisa de GPU e de -TDGShots. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGPhoneShotsTest, "TDGLong.Phone.CloseUpShots", TDGTestFlags)

bool FTDGPhoneShotsTest::RunTest(const FString& Parameters)
{
	TDGSetNextWeather(FParse::Param(FCommandLine::Get(), TEXT("TDGRain")));
	AutomationOpenMap(TDGPhoneMapTest::Package, true);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlaySceneCommand(this, MakeShared<TDGPhoneMapTest::FCloseUpShots>()));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
