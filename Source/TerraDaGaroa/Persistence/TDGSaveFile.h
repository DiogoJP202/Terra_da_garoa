// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

class UTDGSaveGame;

enum class ETDGSaveStatus : uint8
{
	/** Não há nenhum save. */
	Missing,
	Ready,
	/** Há arquivo, mas nenhum está inteiro. */
	Damaged,
	/** Foi feito por uma versão mais nova do jogo. */
	TooNew,
	/** O mapa dele não existe mais. */
	MapMissing
};

/**
 * Os arquivos do save. São dois, usados um de cada vez: o novo nunca é escrito em cima do último que
 * está inteiro. Se a luz cair no meio da gravação, perde-se o que estava sendo gravado, não o de antes.
 *
 * Cada arquivo tem na frente um número de ordem e uma soma de conferência. É por eles que se sabe qual
 * é o mais novo e se está inteiro. A Unreal sozinha não confere nada disso.
 */
namespace TDGSaveFile
{
	struct FFound
	{
		ETDGSaveStatus Status = ETDGSaveStatus::Missing;

		/** Nulo se o estado não for Ready. */
		UTDGSaveGame* Save = nullptr;

		/** O outro arquivo está estragado, e pode ser que ele fosse o mais novo. */
		bool bOtherIsDamaged = false;
	};

	/** Falso se não conseguiu gravar ou se o que leu de volta não é o que gravou. O save anterior continua lá. */
	bool Write(const FString& Name, UTDGSaveGame& Save);

	/** O mais novo que estiver inteiro. */
	FFound Read(const FString& Name);

	void Delete(const FString& Name);

	/** Os nomes dos dois arquivos, sem pasta nem extensão. */
	TArray<FString> GetSlots(const FString& Name);
}
