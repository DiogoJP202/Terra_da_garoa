// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeTextHUD.h"
#include "TDGPrototypeHUD.generated.h"

class ATDGCharacter;
class ATDGPrototypeController;
class UTDGCombatComponent;

/** Tela dos mapas de câmera e de visual: opção em uso, teclas, mira e medição. */
UCLASS()
class ATDGPrototypeHUD : public ATDGPrototypeTextHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Situação da medição de playtest, em uma frase. */
	static FString DescribeRun(const class UTDGPlaytestRecorder& Recorder);

	/** Na mira pelo corpo, o laser. Na trava, um marcador no alvo. */
	void DrawAim(const ATDGPrototypeController& Player, const ATDGCharacter& Body);

	/** Barra sob o personagem enquanto a facada forte carrega. */
	void DrawCharge(const ATDGPrototypeController& Player, const ATDGCharacter& Body, float Charge);

	/** Da arma até onde o tiro bateria, com um ponto no fim. */
	void DrawLaser(const ATDGPrototypeController& Player, const UTDGCombatComponent& Combat, bool bReady);

	/** Cantos em volta do alvo, ou uma seta na borda se ele estiver fora do quadro. */
	void DrawTargetMarker(const ATDGPrototypeController& Player, const AActor& Target, const FLinearColor& Color);
};
