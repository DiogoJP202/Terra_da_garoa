// Terra da Garoa

#include "Prototype/TDGPrototypeVisitor.h"

#include "Sound/TDGEarComponent.h"

ATDGPrototypeVisitor::ATDGPrototypeVisitor()
{
	Ear = CreateDefaultSubobject<UTDGEarComponent>(TEXT("Ear"));
}
