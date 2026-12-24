// Terra da Garoa

#pragma once

#include "GameFramework/HUD.h"
#include "TDGPrototypeHUD.generated.h"

class ATDGCharacter;
class ATDGPrototypeController;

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
	/** Situação da medição de playtest, em uma frase. */
	static FString DescribeRun(const class UTDGPlaytestRecorder& Recorder);

	/** Em terceira pessoa, uma cruz no centro. Com câmera fixa, um marcador no alvo travado. */
	void DrawAim(const ATDGPrototypeController& Player, const ATDGCharacter& Body);

	/** Cantos em volta do alvo, ou uma seta na borda se ele estiver fora do quadro. */
	void DrawTargetMarker(const ATDGPrototypeController& Player, const AActor& Target, const FLinearColor& Color);

	/** Escreve uma linha de texto. Y negativo conta a partir da borda de baixo. */
	void DrawTextLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color);
};
