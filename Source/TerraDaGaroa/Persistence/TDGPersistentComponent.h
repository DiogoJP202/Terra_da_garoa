// Terra da Garoa

#pragma once

#include "Components/ActorComponent.h"
#include "Persistence/TDGPersistent.h"
#include "TDGPersistentComponent.generated.h"

/**
 * Dá a um objeto do mapa um ID que não muda, para o save saber de quem está falando.
 *
 * O ID nasce quando alguém põe o objeto no mapa pelo editor e é refeito quando o objeto é copiado.
 * Sem ID, como em mapas feitos antes do save, o objeto funciona, mas não é lembrado.
 */
UCLASS(ClassGroup = (TDG), meta = (BlueprintSpawnableComponent))
class UTDGPersistentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	const FGuid& GetId() const { return Id; }

	/** Usado por quem monta o objeto em código. Precisa vir antes do BeginPlay. */
	void SetId(const FGuid& InId) { Id = InId; }

	/** Junta o que o dono e os componentes dele têm a guardar. */
	FTDGObjectState Save() const;
	void Load(const FTDGObjectState& State);

	virtual void OnComponentCreated() override;
	virtual void PostDuplicate(bool bDuplicateForPIE) override;
#if WITH_EDITOR
	virtual void PostEditImport() override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TArray<ITDGPersistent*> FindParts() const;

	UPROPERTY(VisibleInstanceOnly, Category = "TDG")
	FGuid Id;
};
