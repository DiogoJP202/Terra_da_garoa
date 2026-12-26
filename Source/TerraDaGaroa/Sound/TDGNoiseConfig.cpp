// Terra da Garoa

#include "Sound/TDGNoiseConfig.h"

UTDGNoiseConfig::UTDGNoiseConfig()
{
	// Pontos de partida de Docs/AI/SOUND.md, para ajustar jogando.
	const TPair<ETDGNoiseKind, float> Reaches[] = {
		{ ETDGNoiseKind::Breath, 1.f },
		{ ETDGNoiseKind::SoftStep, 2.f },
		{ ETDGNoiseKind::Step, 5.f },
		{ ETDGNoiseKind::RunStep, 12.f },
		{ ETDGNoiseKind::DoorSoft, 4.f },
		{ ETDGNoiseKind::Door, 6.f },
		{ ETDGNoiseKind::DoorSlam, 18.f },
		{ ETDGNoiseKind::DoorSpring, 4.f },
		{ ETDGNoiseKind::TV, 10.f },
		{ ETDGNoiseKind::EnemyStep, 9.f },
		{ ETDGNoiseKind::EnemyCall, 28.f },
		{ ETDGNoiseKind::EnemyAlert, 40.f }, // Os dois avisos passam até por cima do trovão.
		{ ETDGNoiseKind::EnemyWarning, 40.f },
		{ ETDGNoiseKind::Rain, 9.f },
		{ ETDGNoiseKind::Thunder, 30.f },
		{ ETDGNoiseKind::PhoneRing, 30.f }, // O prédio inteiro, de portas fechadas. Se ela mal ouvisse, pararia para escutar e não sairia do lugar.
		{ ETDGNoiseKind::PhoneHook, 3.f },
		{ ETDGNoiseKind::HandsetDrop, 10.f },
		{ ETDGNoiseKind::DialTurn, 4.f },
		{ ETDGNoiseKind::DialClick, 6.f },
		{ ETDGNoiseKind::DialTone, 5.f },
		{ ETDGNoiseKind::RingbackTone, 5.f },
		{ ETDGNoiseKind::BusyTone, 5.f },
		{ ETDGNoiseKind::Drawer, 5.f },
		{ ETDGNoiseKind::LockTurn, 3.f },
		{ ETDGNoiseKind::LockRattle, 4.f },
	};
	for (const TPair<ETDGNoiseKind, float>& Entry : Reaches)
	{
		Noises.Add(Entry.Key).Reach = Entry.Value;
	}
}
