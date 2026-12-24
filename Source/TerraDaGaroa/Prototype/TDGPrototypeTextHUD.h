// Terra da Garoa

#pragma once

#include "GameFramework/HUD.h"
#include "TDGPrototypeTextHUD.generated.h"

class ATDGCharacter;

/**
 * Texto provisório na tela, comum aos mapas de protótipo. Usa AHUD em vez de widgets
 * porque será descartado: a interface de verdade começa na Fase 2.
 */
UCLASS(Abstract)
class ATDGPrototypeTextHUD : public AHUD
{
	GENERATED_BODY()

protected:
	/** Escreve uma linha, em uma tela imaginária de 1080 de altura. Y negativo conta a partir da borda de baixo. */
	void DrawTextLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color);

	/** O que a tecla E faz agora, se houver algo ao alcance. */
	void DrawInteraction(const ATDGCharacter* Body, float Y = -90.f);
};
