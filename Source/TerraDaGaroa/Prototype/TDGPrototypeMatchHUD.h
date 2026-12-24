// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeTextHUD.h"
#include "TDGPrototypeMatchHUD.generated.h"

class ATDGPrototypeMatch;

/**
 * Tela do mapa da criatura. Fica embaixo, para não cobrir as placas nem a cena. A tecla P abre
 * o painel, que responde "por que ela fez isso?" com a conta e não com um palpite.
 */
UCLASS()
class ATDGPrototypeMatchHUD : public ATDGPrototypeTextHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawResult(const ATDGPrototypeMatch& Match);
	void DrawPanel(const ATDGPrototypeMatch& Match);

	TWeakObjectPtr<const ATDGPrototypeMatch> CurrentMatch;
};
