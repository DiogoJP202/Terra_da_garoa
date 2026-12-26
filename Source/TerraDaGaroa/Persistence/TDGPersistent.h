// Terra da Garoa

#pragma once

#include "UObject/Interface.h"
#include "TDGPersistent.generated.h"

/** O estado de um objeto do mapa, como pares de nome e número. Só o próprio objeto sabe o que eles querem dizer. */
USTRUCT()
struct FTDGObjectState
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, int32> Values;

	void Set(FName Name, int32 Value) { Values.Add(Name, Value); }

	int32 Get(FName Name, int32 Default = 0) const
	{
		const int32* Value = Values.Find(Name);
		return Value ? *Value : Default;
	}
};

/** O estado de um mapa inteiro. */
USTRUCT()
struct FTDGMapState
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FGuid, FTDGObjectState> Objects;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTDGPersistent : public UInterface
{
	GENERATED_BODY()
};

/**
 * Um ator ou componente que o save precisa lembrar. O ator precisa ter um UTDGPersistentComponent,
 * que é quem tem o ID e quem fala com o save.
 */
class ITDGPersistent
{
	GENERATED_BODY()

public:
	virtual void SaveState(FTDGObjectState& State) const = 0;

	/** Volta ao estado guardado na hora: sem ruído, sem animação e sem repetir consequências. */
	virtual void LoadState(const FTDGObjectState& State) = 0;
};
