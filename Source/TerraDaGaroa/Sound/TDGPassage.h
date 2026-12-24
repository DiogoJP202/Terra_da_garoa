// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGPassage.generated.h"

class UTDGPortalComponent;

/** Vão sem porta: só diz ao som que dois cômodos se ligam ali. Fica no centro da abertura. */
UCLASS()
class ATDGPassage : public AActor
{
	GENERATED_BODY()

public:
	ATDGPassage();

private:
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UTDGPortalComponent> Portal;
};
