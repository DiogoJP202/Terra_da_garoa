// Terra da Garoa

#pragma once

#include "Prototype/TDGPrototypeTextHUD.h"
#include "TDGPrototypeMatchHUD.generated.h"

class ATDGPrototypeMatch;
class ATDGPrototypeNote;
class ATDGPrototypePayphone;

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
	void DrawPlaying(const ATDGPrototypeMatch& Match);

	/** Só o número e as teclas. Se está tocando, ocupado ou se alguém atendeu, quem conta é o fone. */
	void DrawPhone(const ATDGPrototypePayphone& Phone);

	void DrawNote(const ATDGPrototypeNote& Note);
	void DrawResult(const ATDGPrototypeMatch& Match);
	void DrawPanel(const ATDGPrototypeMatch& Match);

	TWeakObjectPtr<const ATDGPrototypeMatch> CurrentMatch;
};
