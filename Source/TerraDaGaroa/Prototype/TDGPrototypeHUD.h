// Terra da Garoa

#pragma once

#include "GameFramework/HUD.h"
#include "TDGPrototypeHUD.generated.h"

/**
 * Texto provisório na tela. Usa AHUD em vez de widgets porque será descartado: a
 * interface de verdade começa na Fase 2.
 */
UCLASS()
class ATDGPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Escreve uma linha. Y negativo conta a partir da borda de baixo. */
	void DrawLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color);
};
