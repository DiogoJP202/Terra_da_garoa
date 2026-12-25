// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

enum class ETDGCallState : uint8;
enum class ETDGEnemyState : uint8;
enum class ETDGNoiseKind : uint8;
struct FTDGHeardNoise;
struct FTDGSoundSum;

/**
 * Nomes e contas em português, para o painel e o registro do mapa da criatura.
 *
 * O nome que um UENUM mostra no editor se perde no pacote, e o painel é usado lá.
 */
namespace TDGCreatureText
{
	FString Describe(ETDGEnemyState State);
	FString Describe(ETDGNoiseKind Kind);
	FString Describe(ETDGCallState State);

	/** Com vírgula, como em "6,6". */
	FString Number(float Value);

	/** A conta de um ruído, como em "12,0 x 1,5 - 5,4 - 6,0 - 0,0 = 6,6". */
	FString Describe(const FTDGSoundSum& Sum);

	/** De onde um indício parece vir: a abertura por onde chegou ou o cômodo. */
	FString DescribePlace(const FTDGHeardNoise& Heard);
}
