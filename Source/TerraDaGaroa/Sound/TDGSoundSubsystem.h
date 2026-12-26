// Terra da Garoa

#pragma once

#include "Sound/TDGNoise.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/WeakInterfacePtr.h"
#include "TDGSoundSubsystem.generated.h"

class UTDGNoiseConfig;
struct FTDGOpening;
struct FTDGSoundPath;

DECLARE_MULTICAST_DELEGATE_OneParam(FTDGOnNoise, const FTDGNoise& /*Noise*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FTDGOnNoiseJudged, const FTDGNoise& /*Noise*/, const FTDGSoundSum& /*Sum*/);

/**
 * Leva cada ruído até quem escuta. Existe um por mapa.
 *
 * Conhece os cômodos, as aberturas e as fontes que ficam ligadas. Faz a conta do som e
 * entrega o resultado, sem dizer quem fez o barulho. Não decide o que ninguém faz com ele.
 */
UCLASS()
class UTDGSoundSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// O cenário e os ouvintes se registram ao nascer e saem ao morrer.
	void AddRoom(ATDGRoomVolume& Room);
	void RemoveRoom(ATDGRoomVolume& Room);
	void AddPortal(UTDGPortalComponent& Portal);
	void RemovePortal(UTDGPortalComponent& Portal);
	void AddListener(ITDGNoiseListener* Listener) { Listeners.AddUnique(Listener); } // Registrado duas vezes, ouviria tudo em dobro.
	void RemoveListener(ITDGNoiseListener* Listener) { Listeners.Remove(Listener); }

	/** Tabela de alcances e áudios. Sem ela valem os alcances padrão, sem áudio. */
	void SetConfig(const UTDGNoiseConfig* InConfig) { Config = InConfig; }
	const UTDGNoiseConfig& GetConfig() const;

	/** Todo erro de direção sai deste sorteio. A mesma semente repete a mesma partida. */
	void SetSeed(int32 Seed) { Random.Initialize(Seed); }

	/** Um ruído que acontece uma vez. Devolve o número dele; passe um número já usado para continuar o mesmo ruído. */
	int32 MakeNoise(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter, int32 OriginId = 0);

	/**
	 * Liga uma fonte contínua, como uma TV. Ao ligar, ela é um ruído como os outros. Daí em
	 * diante é barulho de fundo e encobre o que acontece por perto.
	 */
	int32 StartSource(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter);

	/**
	 * Liga um barulho que vem da rua inteira, como chuva ou trovão. Entra nos cômodos pelas
	 * aberturas e só encobre: ninguém é avisado dele, nem vai conferir de onde veio.
	 */
	int32 StartOutdoors(ETDGNoiseKind Kind);

	void StopSource(int32 OriginId);
	const TArray<FTDGNoise>& GetSources() const { return Sources; }

	/** Faz o ouvinte reparar nas fontes que continuam ligadas. O barulho da rua não conta. */
	void ListenToSources(ITDGNoiseListener& Listener);

	/** A conta completa de um ruído até um ponto. A mesma para a criatura e para o fone de quem joga. */
	FTDGSoundSum Measure(const FTDGNoise& Noise, const FVector& Ear, float Hearing) const;

	/** Barulho de fundo em um ponto, em metros. Vale a fonte mais alta que chega até ali. */
	float GetBackground(const FVector& Location, int32 IgnoredOriginId = 0) const;

	/** Cômodo de um ponto, ou o mais próximo. Nulo se o mapa não tem cômodos. */
	const ATDGRoomVolume* GetRoomAt(const FVector& Location) const;

	/** Os dois cômodos que uma abertura na parede liga. O primeiro fica atrás dela; o segundo, à frente. */
	TPair<const ATDGRoomVolume*, const ATDGRoomVolume*> GetRoomsOf(const UTDGPortalComponent& Portal) const;

	/** Cômodos aonde se chega andando, atravessando uma única abertura. */
	TArray<const ATDGRoomVolume*> GetNeighbors(const ATDGRoomVolume& Room) const;

	TArray<const ATDGRoomVolume*> GetRooms() const;
	TArray<const UTDGPortalComponent*> GetPortals() const;

	/** Todo ruído, com o lugar exato. Para o áudio e o registro. Uma criatura nunca assina este evento. */
	FTDGOnNoise OnNoise;

	/** Toda conta feita para uma criatura, ouvida ou não. Para o painel e o registro. */
	FTDGOnNoiseJudged OnJudged;

private:
	/** Monta um ruído com o alcance da tabela. Zero em OriginId pede um número novo. */
	FTDGNoise Create(ETDGNoiseKind Kind, const FVector& Location, const AActor* Emitter, int32 OriginId = 0);

	/** Leva o ruído ao áudio, ao registro e a quem escuta. */
	void Announce(const FTDGNoise& Noise);

	/** Faz a conta para um ouvinte e, se ele ouviu, entrega o que dá para saber. */
	void Judge(ITDGNoiseListener& Listener, const FTDGNoise& Noise);

	TOptional<FTDGSoundPath> FindPath(const FTDGNoise& Noise, const FVector& To) const;

	/** A abertura em cujo vão este ponto está. Nulo se não está em nenhum. */
	const UTDGPortalComponent* FindDoorway(const FVector& Location) const;

	/** Cômodos em que um ponto está. São dois no vão de uma porta. */
	TArray<int32> FindRooms(const FVector& Location) const;
	int32 FindNearestRoom(const FVector& Location) const;

	/** As aberturas com o estado de agora. */
	TArray<FTDGOpening> GetOpenings() const;

	TArray<TWeakObjectPtr<const ATDGRoomVolume>> Rooms;
	TArray<TWeakObjectPtr<const UTDGPortalComponent>> Portals;
	TArray<TWeakInterfacePtr<ITDGNoiseListener>> Listeners;
	TArray<FTDGNoise> Sources;

	UPROPERTY(Transient)
	TObjectPtr<const UTDGNoiseConfig> Config;

	FRandomStream Random;
	int32 LastOriginId = 0;
};
