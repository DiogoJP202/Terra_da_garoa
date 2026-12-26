// Terra da Garoa

#pragma once

#include "GameFramework/Actor.h"
#include "TDGWeatherActor.generated.h"

class UDirectionalLightComponent;
class UTDGSoundSubsystem;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnThunder, bool /*bStarted*/);

/**
 * O tempo lá fora. Com chuva, relampeja de vez em quando, e o trovão vem logo depois.
 *
 * A chuva só esconde alguém pelo sistema de som: aqui se liga e desliga o barulho da rua, e a
 * conta faz o resto. Esta classe não conhece a criatura nem quem joga.
 */
UCLASS()
class ATDGWeatherActor : public AActor
{
	GENERATED_BODY()

public:
	ATDGWeatherActor();

	/** Pode ser chamado durante a partida. */
	void SetRaining(bool bRaining);
	bool IsRaining() const { return RainId != 0; }

	/** O intervalo entre os trovões sai deste sorteio. A mesma semente repete a mesma tempestade. */
	void SetSeed(int32 Seed) { Random.Initialize(Seed); }

	/** Verdadeiro enquanto o trovão encobre os ruídos. */
	bool IsThundering() const { return ThunderId != 0; }

	/** O aviso de que um trovão vem aí. */
	FSimpleMulticastDelegate OnLightning;

	FTDGOnThunder OnThunder;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void WaitForLightning(const FFloatInterval& Seconds);
	void StrikeLightning();
	void StartThunder();
	void StopThunder();

	/** O próximo passo da tempestade: relâmpago, trovão ou silêncio. */
	void Schedule(void (ATDGWeatherActor::*Step)(), float Seconds);

	UTDGSoundSubsystem& GetSound() const;

	/** O clarão. Não faz sombra e por isso atravessa as paredes: o aviso precisa ser visto em qualquer cômodo. */
	UPROPERTY(VisibleAnywhere, Category = "TDG")
	TObjectPtr<UDirectionalLightComponent> Flash;

	/** O mapa já abre com chuva. Desligado, alguém precisa chamar SetRaining. */
	UPROPERTY(EditAnywhere, Category = "TDG")
	bool bStartsRaining = false;

	/** O que só aparece com chuva. Os riscos de garoa na frente das câmeras, por exemplo. */
	UPROPERTY(EditInstanceOnly, Category = "TDG")
	TArray<TObjectPtr<AActor>> OnlyWhenRaining;

	/** Espera até o primeiro relâmpago. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "s"))
	FFloatInterval FirstLightning = FFloatInterval(6.f, 12.f);

	/** Silêncio entre um trovão e o relâmpago seguinte. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (Units = "s"))
	FFloatInterval TimeBetween = FFloatInterval(12.f, 25.f);

	/** Do relâmpago ao trovão. É o tempo que o jogador tem para se preparar. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float LightningLead = 2.f;

	/** Quanto tempo o trovão encobre os ruídos. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float ThunderSeconds = 2.f;

	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0", Units = "lux"))
	float FlashIntensity = 3.f;

	/** O clarão nasce forte e se apaga neste tempo. É um só, sem piscar, por causa de quem tem fotossensibilidade. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.1", Units = "s"))
	float FlashSeconds = 0.7f;

	float FlashLeft = 0.f;

	/** Números das fontes de som enquanto estão ligadas. */
	int32 RainId = 0;
	int32 ThunderId = 0;

	FRandomStream Random;
	FTimerHandle StormTimer;
};
