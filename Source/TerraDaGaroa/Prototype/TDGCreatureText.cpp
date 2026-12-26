// Terra da Garoa

#include "Prototype/TDGCreatureText.h"

#include "Enemy/TDGEnemyRules.h"
#include "Prototype/TDGPhoneCallComponent.h"
#include "Sound/TDGNoise.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"

FString TDGCreatureText::Describe(ETDGEnemyState State)
{
	switch (State)
	{
	case ETDGEnemyState::Patrol:
		return TEXT("ronda");
	case ETDGEnemyState::Listen:
		return TEXT("escuta");
	case ETDGEnemyState::Investigate:
		return TEXT("investiga");
	case ETDGEnemyState::Hunt:
		return TEXT("caça");
	case ETDGEnemyState::Attack:
		return TEXT("ataca");
	}
	return TEXT("?");
}

FString TDGCreatureText::Describe(ETDGNoiseKind Kind)
{
	switch (Kind)
	{
	case ETDGNoiseKind::Unknown:
		return TEXT("algo baixo");
	case ETDGNoiseKind::Breath:
		return TEXT("respiração");
	case ETDGNoiseKind::SoftStep:
		return TEXT("passo leve");
	case ETDGNoiseKind::Step:
		return TEXT("passo");
	case ETDGNoiseKind::RunStep:
		return TEXT("corrida");
	case ETDGNoiseKind::DoorSoft:
		return TEXT("porta com cuidado");
	case ETDGNoiseKind::Door:
		return TEXT("porta");
	case ETDGNoiseKind::DoorSlam:
		return TEXT("batida de porta");
	case ETDGNoiseKind::DoorSpring:
		return TEXT("porta se fechando sozinha");
	case ETDGNoiseKind::TV:
		return TEXT("TV");
	case ETDGNoiseKind::EnemyStep:
		return TEXT("passo dela");
	case ETDGNoiseKind::EnemyCall:
		return TEXT("chamado dela");
	case ETDGNoiseKind::EnemyAlert:
		return TEXT("grito dela");
	case ETDGNoiseKind::EnemyWarning:
		return TEXT("aviso de golpe");
	case ETDGNoiseKind::Rain:
		return TEXT("chuva");
	case ETDGNoiseKind::Thunder:
		return TEXT("trovão");
	case ETDGNoiseKind::PhoneRing:
		return TEXT("telefone tocando");
	case ETDGNoiseKind::PhoneHook:
		return TEXT("gancho do telefone");
	case ETDGNoiseKind::HandsetDrop:
		return TEXT("fone caindo");
	case ETDGNoiseKind::DialTurn:
		return TEXT("disco do telefone");
	case ETDGNoiseKind::DialClick:
		return TEXT("estalo do disco");
	case ETDGNoiseKind::DialTone:
		return TEXT("tom de linha");
	case ETDGNoiseKind::RingbackTone:
		return TEXT("tom de chamada");
	case ETDGNoiseKind::BusyTone:
		return TEXT("tom de ocupado");
	case ETDGNoiseKind::Drawer:
		return TEXT("gaveta");
	case ETDGNoiseKind::LockTurn:
		return TEXT("fechadura girando");
	case ETDGNoiseKind::LockRattle:
		return TEXT("maçaneta forçada");
	}
	return TEXT("?");
}

FString TDGCreatureText::Describe(ETDGCallState State)
{
	switch (State)
	{
	case ETDGCallState::Ready:
		return TEXT("linha livre");
	case ETDGCallState::Dialing:
		return TEXT("discando");
	case ETDGCallState::Ringing:
		return TEXT("chamando");
	case ETDGCallState::Open:
		return TEXT("linha aberta");
	case ETDGCallState::Busy:
		return TEXT("ocupado");
	default:
		return TEXT("no gancho");
	}
}

FString TDGCreatureText::Number(float Value)
{
	return FString::Printf(TEXT("%.1f"), Value).Replace(TEXT("."), TEXT(","));
}

FString TDGCreatureText::Describe(const FTDGSoundSum& Sum)
{
	return FString::Printf(TEXT("%s x %s - %s - %s - %s = %s"), *Number(Sum.Reach), *Number(Sum.Hearing), *Number(Sum.Path), *Number(Sum.Barriers), *Number(Sum.Background), *Number(Sum.GetMargin()));
}

FString TDGCreatureText::DescribePlace(const FTDGHeardNoise& Heard)
{
	if (const UTDGPortalComponent* Via = Heard.Sum.Via.Get())
	{
		return Via->GetDisplayName().ToString();
	}
	return Heard.Room.IsValid() ? Heard.Room->GetDisplayName().ToString() : TEXT("?");
}
