// Terra da Garoa

#pragma once

#include "GameFramework/HUD.h"
#include "TDGPrototypeHUD.generated.h"

class ATDGCharacter;
class ATDGPrototypeController;
class UTDGCombatComponent;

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

	/** Na mira pelo corpo, a linha do tiro. Na trava, um marcador no alvo. */
	void DrawAim(const ATDGPrototypeController& Player, const ATDGCharacter& Body);

	/** Barra sob o personagem enquanto a facada forte carrega. */
	void DrawCharge(const ATDGPrototypeController& Player, const ATDGCharacter& Body, float Charge);

	/** Da arma até onde o tiro bateria, com o cursor e uma marca no fim. */
	void DrawAimLine(const ATDGPrototypeController& Player, const UTDGCombatComponent& Combat, bool bReady);

	/** Cantos em volta do alvo, ou uma seta na borda se ele estiver fora do quadro. */
	void DrawTargetMarker(const ATDGPrototypeController& Player, const AActor& Target, const FLinearColor& Color);

	/** Escreve uma linha de texto. Y negativo conta a partir da borda de baixo. */
	void DrawTextLine(const FString& Text, float X, float Y, float Scale, const FLinearColor& Color);
};
