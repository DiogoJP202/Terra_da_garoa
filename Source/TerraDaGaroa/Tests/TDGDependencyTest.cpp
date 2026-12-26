// Terra da Garoa

#include "Tests/TDGTestWorld.h"

// O código-fonte só existe no computador de quem desenvolve, não no pacote.
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace TDGDependencyTest
{
	/** Pastas com regra própria e o que cada uma pode incluir, além dela mesma. */
	const TMap<FString, TArray<FString>> MayInclude = {
		{ TEXT("Sound"), {} },
		// Sem jogador nem câmera ao alcance, ela não tem como trapacear nem por engano.
		{ TEXT("Enemy"), { TEXT("Sound") } },
		// A chuva só chega à criatura pelo som, como tudo o mais.
		{ TEXT("Weather"), { TEXT("Sound") } },
		// As regras do que o jogador carrega e sabe funcionam sem tela e sem jogador.
		{ TEXT("Data"), {} },
		{ TEXT("Documents"), { TEXT("Data") } },
		{ TEXT("Inspection"), { TEXT("Data"), TEXT("Documents") } },
		{ TEXT("Inventory"), { TEXT("Data"), TEXT("Inspection"), TEXT("Interaction"), TEXT("Health") } },
		// Quem se fere não sabe por quê, e quem fere não sabe de vida. Só o encontro conhece os dois.
		{ TEXT("Health"), {} },
		{ TEXT("Encounter"), { TEXT("Enemy"), TEXT("Health"), TEXT("Persistence"), TEXT("Sound") } },
		// Um puzzle sabe o que é preciso e o que soltar, mas não sabe se é uma gaveta, um telefone ou uma tela.
		{ TEXT("Puzzles"), { TEXT("Data"), TEXT("Documents"), TEXT("Interaction"), TEXT("Inventory"), TEXT("Persistence") } },
		// O save lê o que o jogador tem e pede o resto a cada objeto. Não conhece portas, puzzles nem telas.
		{ TEXT("Persistence"), { TEXT("Data"), TEXT("Documents"), TEXT("Health"), TEXT("Inventory") } }
	};

	/** O que a pasta pode incluir ainda oferece nomes que ela não pode usar: o lugar exato de um ruído é um deles. */
	const TMap<FString, TArray<FString>> MayNotUse = {
		{ TEXT("Enemy"), { TEXT("OnNoise"), TEXT("OnJudged"), TEXT("GetSources"), TEXT("GetFirstPlayer"), TEXT("GetPlayerPawn"), TEXT("GetPlayerController") } }
	};

	/** Protótipo e testes podem usar tudo. */
	bool IsFree(const FString& Folder)
	{
		return Folder == TEXT("Prototype") || Folder == TEXT("Tests");
	}

	/** Pastas do jogo que o código inclui e não deveria. */
	TArray<FString> FindForbidden(const FString& Folder, const FString& Code, const TArray<FString>& Folders)
	{
		TArray<FString> Lines;
		Code.ParseIntoArrayLines(Lines);

		TArray<FString> Forbidden;
		for (const FString& Line : Lines)
		{
			FString Path = Line.TrimStartAndEnd();
			FString Other;
			if (!Path.RemoveFromStart(TEXT("#include \"")) || !Path.Split(TEXT("/"), &Other, nullptr) || Other == Folder || !Folders.Contains(Other))
			{
				continue; // Não inclui outra pasta do jogo.
			}

			const TArray<FString>* Allowed = MayInclude.Find(Folder);
			if (Allowed ? !Allowed->Contains(Other) : IsFree(Other))
			{
				Forbidden.AddUnique(Other);
			}
		}
		return Forbidden;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGDependencyTest, "TerraDaGaroa.Architecture.FoldersStayApart", TDGTestFlags)

bool FTDGDependencyTest::RunTest(const FString& Parameters)
{
	using namespace TDGDependencyTest;

	const FString Root = FPaths::GameSourceDir() / TEXT("TerraDaGaroa");
	TArray<FString> Folders;
	IFileManager::Get().FindFiles(Folders, *(Root / TEXT("*")), false, true);
	for (const TPair<FString, TArray<FString>>& Rule : MayInclude)
	{
		TestTrue(FString::Printf(TEXT("A pasta %s existe"), *Rule.Key), Folders.Contains(Rule.Key));
	}

	for (const FString& Folder : Folders)
	{
		if (IsFree(Folder))
		{
			continue;
		}
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *(Root / Folder), TEXT("*.*"), true, false);
		for (const FString& File : Files)
		{
			FString Code;
			if (!TestTrue(FString::Printf(TEXT("Leu %s"), *File), FFileHelper::LoadFileToString(Code, *File)))
			{
				continue;
			}
			for (const FString& Other : FindForbidden(Folder, Code, Folders))
			{
				AddError(FString::Printf(TEXT("T32: %s inclui a pasta %s, e não pode."), *FPaths::GetCleanFilename(File), *Other));
			}
			for (const FString& Name : MayNotUse.FindRef(Folder))
			{
				TestFalse(FString::Printf(TEXT("T32: %s usa %s, que entrega mais do que ela pode saber"), *FPaths::GetCleanFilename(File), *Name), Code.Contains(Name, ESearchCase::CaseSensitive));
			}
		}
	}

	// O próprio teste precisa saber reprovar.
	TestEqual(TEXT("Pega a criatura espiando o jogador"), FindForbidden(TEXT("Enemy"), TEXT("#include \"Character/TDGCharacter.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Pega o som conhecendo a criatura"), FindForbidden(TEXT("Sound"), TEXT("#include \"Enemy/TDGEvidence.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Pega código definitivo usando o protótipo"), FindForbidden(TEXT("Camera"), TEXT("#include \"Prototype/TDGPrototypeDoor.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Pega o clima mexendo na criatura"), FindForbidden(TEXT("Weather"), TEXT("#include \"Enemy/TDGEnemyController.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Pega a criatura perguntando se chove"), FindForbidden(TEXT("Enemy"), TEXT("#include \"Weather/TDGWeatherActor.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Pega a criatura mexendo na vida"), FindForbidden(TEXT("Enemy"), TEXT("#include \"Health/TDGHealthComponent.h\""), Folders).Num(), 1);
	TestEqual(TEXT("Aceita a criatura usando o som"), FindForbidden(TEXT("Enemy"), TEXT("#include \"Sound/TDGSoundRules.h\""), Folders).Num(), 0);
	TestEqual(TEXT("Aceita arquivos da engine"), FindForbidden(TEXT("Sound"), TEXT("#include \"Engine/World.h\""), Folders).Num(), 0);
	return true;
}

#endif
