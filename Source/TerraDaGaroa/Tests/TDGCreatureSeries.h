// Terra da Garoa

#pragma once

#include "Tests/TDGCreatureStage.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Prototype/TDGPrototypeMatch.h"

/** Semente da próxima partida. Zero volta a sortear. */
inline void TDGSetNextSeed(int32 Seed)
{
	IConsoleManager::Get().FindConsoleVariable(TEXT("TDG.Seed"))->Set(Seed);
}

/** Partidas seguidas no mapa da criatura, uma por semente. */
struct FTDGMatchSeries
{
	virtual ~FTDGMatchSeries() = default;

	/** Chamado a cada quadro de uma partida em andamento, a partir de meio segundo. Verdadeiro passa à próxima semente. */
	virtual bool Tick(FAutomationTestBase& Test, ATDGPrototypeMatch& Match, ATDGPlayerController& Player) = 0;

	/** Chamado depois da última partida. */
	virtual void Finish(FAutomationTestBase& Test) {}

	/** Sementes da linha de comando, para repartir uma série longa entre processos: -TDGFrom=1 -TDGCount=10. */
	void ReadSeeds()
	{
		int32 From = 1;
		int32 Count = 10;
		FParse::Value(FCommandLine::Get(), TEXT("TDGFrom="), From);
		FParse::Value(FCommandLine::Get(), TEXT("TDGCount="), Count);
		Seeds.Reset();
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Seeds.Add(From + Index);
		}
	}

	TArray<int32> Seeds = { 1 };
	bool bRaining = false;
	const TCHAR* Package = TDGCreatureMapPackage;
	int32 Current = 0;
	TWeakObjectPtr<ATDGPrototypeMatch> Leaving;
	float Waiting = 0.f;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTDGPlaySeriesCommand, FAutomationTestBase*, Test, TSharedRef<FTDGMatchSeries>, Series);

inline bool FTDGPlaySeriesCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	ATDGPrototypeMatch* Match = nullptr;
	if (World)
	{
		for (TActorIterator<ATDGPrototypeMatch> It(World); It; ++It)
		{
			Match = *It;
		}
	}
	ATDGPlayerController* Player = Match ? Cast<ATDGPlayerController>(World->GetFirstPlayerController()) : nullptr;

	// Todas começam do mesmo ponto: meio segundo de partida.
	if (!Player || !Player->GetPawn() || Match == Series->Leaving || Match->GetGameTimeSinceCreation() < 0.5f)
	{
		Series->Waiting += FApp::GetDeltaTime();
		if (Series->Waiting < 30.f)
		{
			return false;
		}
		Test->AddError(TEXT("A partida não abriu."));
		return true;
	}
	Series->Waiting = 0.f;

	if (!Series->Tick(*Test, *Match, *Player))
	{
		return false;
	}
	if (++Series->Current < Series->Seeds.Num())
	{
		TDGSetNextSeed(Series->Seeds[Series->Current]);
		Series->Leaving = Match;
		Match->Restart();
		return false;
	}
	TDGSetNextSeed(0);
	Series->Finish(*Test);
	return true;
}

template <typename TSeries>
void TDGPlaySeries(FAutomationTestBase& Test)
{
	const TSharedRef<TSeries> Series = MakeShared<TSeries>();
	TDGSetNextSeed(Series->Seeds[0]);
	TDGOpenCreatureMap(Series->bRaining, Series->Package);
	ADD_LATENT_AUTOMATION_COMMAND(FTDGPlaySeriesCommand(&Test, Series));
}

/** Duas partidas iguais têm o mesmo registro, linha por linha. Se não, diz onde elas se separam. */
inline void TDGCompareRecords(FAutomationTestBase& Test, const TCHAR* What, const TArray<FString>& First, const TArray<FString>& Second)
{
	Test.TestEqual(FString::Printf(TEXT("%s: o mesmo número de acontecimentos"), What), Second.Num(), First.Num());
	for (int32 Index = 0; Index < FMath::Min(First.Num(), Second.Num()); ++Index)
	{
		if (First[Index] != Second[Index])
		{
			Test.AddError(FString::Printf(TEXT("%s: as partidas se separam na linha %d, '%s' e '%s'."), What, Index + 1, *First[Index], *Second[Index]));
			return;
		}
	}
}

#define TDG_MATCH_SERIES(Class, Path, Series) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Path, TDGTestFlags) \
	bool Class::RunTest(const FString& Parameters) \
	{ \
		TDGPlaySeries<Series>(*this); \
		return true; \
	}

#endif // WITH_DEV_AUTOMATION_TESTS
