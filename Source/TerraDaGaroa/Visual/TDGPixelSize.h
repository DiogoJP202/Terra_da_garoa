// Terra da Garoa

#pragma once

#include "CoreMinimal.h"

/** Conta da resolução interna, separada para ser testada sem abrir uma janela. */
namespace TDGPixelSize
{
	/**
	 * Quantos pixels da tela, em cada lado, um pixel do jogo ocupa para a imagem ficar
	 * perto de TargetLines de altura. É sempre inteiro: 1080 linhas em 240 dariam 4,5, e
	 * os pixels do jogo sairiam uns maiores que os outros.
	 */
	inline int32 Choose(int32 ScreenHeight, int32 TargetLines)
	{
		return FMath::Max(1, FMath::RoundToInt(static_cast<double>(ScreenHeight) / FMath::Max(1, TargetLines)));
	}
}
