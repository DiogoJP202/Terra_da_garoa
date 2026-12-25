// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** O que os registros de playtest dos protótipos têm em comum. */
namespace TDGPlaytestFile
{
	/** Nome do pacote, gravado por Scripts/New-Package.ps1. Fora de um pacote, "editor". */
	FString GetBuildLabel();

	/** O horário em que o jogo foi aberto. É tudo o que se sabe de quem está jogando. */
	const FString& GetSession();

	/** Acrescenta linhas a um CSV. Na primeira vez, cria o arquivo com o cabeçalho. */
	void Append(const FString& File, const TCHAR* Header, const FString& Lines);
}
