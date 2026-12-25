// Terra da Garoa

#include "Sound/TDGPassage.h"

#include "Sound/TDGPortalComponent.h"

ATDGPassage::ATDGPassage()
{
	Portal = CreateDefaultSubobject<UTDGPortalComponent>(TEXT("Portal"));
	SetRootComponent(Portal);
}
