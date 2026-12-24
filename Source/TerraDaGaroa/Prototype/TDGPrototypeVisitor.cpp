// Terra da Garoa

#include "Prototype/TDGPrototypeVisitor.h"

#include "Sound/TDGFootstepComponent.h"

ATDGPrototypeVisitor::ATDGPrototypeVisitor()
{
	Footsteps = CreateDefaultSubobject<UTDGFootstepComponent>(TEXT("Footsteps"));
}
