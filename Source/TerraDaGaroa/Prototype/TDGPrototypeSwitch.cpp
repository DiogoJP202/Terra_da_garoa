// Terra da Garoa

#include "Prototype/TDGPrototypeSwitch.h"

#include "Components/LightComponent.h"
#include "Engine/Light.h"

#define LOCTEXT_NAMESPACE "TDGPrototype"

ATDGPrototypeSwitch::ATDGPrototypeSwitch()
{
	InteractionText = LOCTEXT("UseSwitch", "Usar interruptor");
}

FTDGInteractionResult ATDGPrototypeSwitch::Interact(AActor*)
{
	bOn = !bOn;
	for (ALight* Light : Lights)
	{
		if (Light)
		{
			Light->GetLightComponent()->SetVisibility(bOn);
		}
	}
	OnToggled.Broadcast(bOn);
	return FTDGInteractionResult::Done();
}

#undef LOCTEXT_NAMESPACE
