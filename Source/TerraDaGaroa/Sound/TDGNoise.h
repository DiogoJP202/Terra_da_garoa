// Terra da Garoa

#pragma once

#include "Sound/TDGSoundRules.h"
#include "UObject/Interface.h"
#include "TDGNoise.generated.h"

class ATDGRoomVolume;
class UTDGPortalComponent;

/** O que fez o barulho. O alcance e o áudio de cada tipo ficam em UTDGNoiseConfig. */
UENUM(BlueprintType)
enum class ETDGNoiseKind : uint8
{
	/** Ouviu algo, baixo demais para reconhecer. */
	Unknown,
	Breath,
	SoftStep,
	Step,
	RunStep,
	DoorSoft,
	Door,
	DoorSlam,

	/** Uma porta com mola se fechando sozinha. Tem nome próprio para o registro não a confundir com alguém fechando a porta. */
	DoorSpring,
	TV,
	EnemyStep,
	EnemyCall,
	EnemyAlert,
	EnemyWarning,
	Rain,
	Thunder,
	PhoneRing,

	/** O fone voltando ao gancho, ou saindo dele com cuidado. */
	PhoneHook,

	/** O fone caindo do gancho. */
	HandsetDrop,

	/** O disco do telefone, furo por furo: na ida e na volta. */
	DialTurn,
	DialClick,

	/** O que se ouve no fone de quem liga: linha livre, chamando e ocupado. */
	DialTone,
	RingbackTone,
	BusyTone,

	/** Uma gaveta correndo no trilho. */
	Drawer,

	/** A chave girando, ou o trinco. */
	LockTurn,

	/** Alguém forçando o que está trancado. */
	LockRattle
};

/**
 * Um ruído como ele aconteceu, com o lugar exato. É para o áudio e para o registro.
 * Uma criatura recebe só o FTDGHeardNoise, que não diz nem uma coisa nem outra.
 */
struct FTDGNoise
{
	ETDGNoiseKind Kind = ETDGNoiseKind::Unknown;
	FVector Location = FVector::ZeroVector;

	/** Em metros. */
	float Reach = 0.f;

	/** Só para ninguém ouvir a si mesmo. */
	uint32 EmitterId = 0;

	/** Número do ruído. Os passos de uma mesma caminhada repetem o seu, e uma TV ligada também. */
	int32 OriginId = 0;

	/** Continua soando, como uma TV ligada. */
	bool bContinuous = false;

	/** Vem da rua inteira, como a chuva. Não tem um lugar, e Location não quer dizer nada. */
	bool bOutdoors = false;
};

/** A conta de um ruído até um ouvido, parcela por parcela, em metros. */
struct FTDGSoundSum
{
	float Reach = 0.f;
	float Hearing = 1.f;
	float Path = 0.f;
	float Barriers = 0.f;
	float Background = 0.f;

	/** Abertura por onde o som chegou, ou em que ele aconteceu, e o cômodo do outro lado dela. Vazios se foi dentro do cômodo de quem ouve. */
	TWeakObjectPtr<const UTDGPortalComponent> Via;
	TWeakObjectPtr<const ATDGRoomVolume> ViaRoom;

	float GetMargin() const { return TDGSoundRules::Margin(Reach, Hearing, Path, Barriers, Background); }
};

/** O que alguém fica sabendo ao ouvir um ruído: o suficiente para ir conferir, nunca quem foi. */
struct FTDGHeardNoise
{
	/** Unknown quando a margem é pequena. */
	ETDGNoiseKind Kind = ETDGNoiseKind::Unknown;

	/** Onde parece ter sido. No mesmo cômodo, um ponto com erro. Em outro, a abertura por onde o som chegou. */
	FVector Place = FVector::ZeroVector;

	/** Raio do erro, em metros. */
	float Uncertainty = 0.f;

	/** Cômodo de onde o som veio. */
	TWeakObjectPtr<const ATDGRoomVolume> Room;

	int32 OriginId = 0;

	/** Continua soando, como uma TV ligada. Dá para perceber sem saber onde ela está. */
	bool bContinuous = false;

	/** Explica a decisão no painel. */
	FTDGSoundSum Sum;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UTDGNoiseListener : public UInterface
{
	GENERATED_BODY()
};

/** Quem tira conclusões do que ouve. Registre-se em UTDGSoundSubsystem. */
class ITDGNoiseListener
{
	GENERATED_BODY()

public:
	/** Corpo que escuta. Os ruídos dele mesmo não chegam aqui. */
	virtual const AActor* GetEar() const = 0;

	/** 1 é a audição comum. */
	virtual float GetHearing() const = 0;

	/** Chamado só para ruídos com margem acima de zero. */
	virtual void HearNoise(const FTDGHeardNoise& Heard) = 0;
};
