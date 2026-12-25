// Terra da Garoa

#include "Weather/TDGWeatherActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Misc/AutomationTest.h"
#include "Sound/TDGEarComponent.h"
#include "Sound/TDGSoundRules.h"
#include "Tests/TDGTestBuilding.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherRainTest, "TerraDaGaroa.Weather.RainComesThroughOpenings", TDGTestFlags)

bool FTDGWeatherRainTest::RunTest(const FString& Parameters)
{
	const auto At = &FTDGTestBuilding::At;
	FTDGTestBuilding Building;
	UTDGTestListener& Listener = *Building.Listener;
	const FVector Walker = At(11.5, 2);

	TestNearlyEqual(TEXT("T04: no seco, andar a 2,5 m dela chega com 5 m"), Building.Judge(ETDGNoiseKind::Step, Walker), 5.f, 0.1f);

	Listener.Heard.Reset();
	const int32 Rain = Building.Sound->StartOutdoors(ETDGNoiseKind::Rain);
	Building.Sound->ListenToSources(Listener);
	TestTrue(TEXT("Chover não é um ruído que ela vá conferir"), Listener.Heard.IsEmpty());
	TestNearlyEqual(TEXT("T04: com chuva forte e a janela fechada, a mesma margem"), Building.Judge(ETDGNoiseKind::Step, Walker), 5.f, 0.1f);

	// Nível da rua, menos as aberturas até ali, menos 2 m por cômodo. Tabela de Docs/AI/SOUND.md.
	struct FPlace
	{
		const TCHAR* What;
		FVector Location;
		float Closed;
		float WindowOpen;
		float DoorOpenToo;
	};
	const FPlace Places[] = {
		{ TEXT("Na rua"), At(3, -3), 9.f, 9.f, 9.f },
		{ TEXT("Na ponta da rua"), At(15, -5), 9.f, 9.f, 9.f },
		{ TEXT("Na recepção"), At(3, 3), 1.f, 5.f, 7.f },
		{ TEXT("No corredor, perto da janela"), At(13, 1), 0.f, 7.f, 7.f },
		{ TEXT("No corredor, longe dela"), At(7, 1), 0.f, 7.f, 7.f },
		{ TEXT("No escritório"), At(12, 6), 0.f, 0.f, 0.f },
		{ TEXT("Na área de serviço"), At(3, 8), 0.f, 0.f, 0.f },
	};
	for (const FPlace& Place : Places)
	{
		TestNearlyEqual(FString::Printf(TEXT("%s, com tudo fechado"), Place.What), Building.Sound->GetBackground(Place.Location), Place.Closed, 0.01f);
	}
	Building.Window->SetOpen(true);
	TestNearlyEqual(TEXT("Janela aberta: o passo que ela ouviria some, com 2 m de folga"), Building.Judge(ETDGNoiseKind::Step, Walker), -2.f, 0.1f);
	TestNearlyEqual(TEXT("mas uma corrida, não"), Building.Judge(ETDGNoiseKind::RunStep, Walker), 8.5f, 0.1f);
	for (const FPlace& Place : Places)
	{
		TestNearlyEqual(FString::Printf(TEXT("%s, com a janela aberta"), Place.What), Building.Sound->GetBackground(Place.Location), Place.WindowOpen, 0.01f);
	}
	Building.StreetDoor->SetOpen(true);
	for (const FPlace& Place : Places)
	{
		TestNearlyEqual(FString::Printf(TEXT("%s, com a porta da rua também aberta"), Place.What), Building.Sound->GetBackground(Place.Location), Place.DoorOpenToo, 0.01f);
	}

	Building.Sound->StopSource(Rain);
	TestEqual(TEXT("Parou de chover, e não sobra nada"), Building.Sound->GetBackground(At(3, -3)), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherThunderTest, "TerraDaGaroa.Weather.ThunderCoversASlam", TDGTestFlags)

bool FTDGWeatherThunderTest::RunTest(const FString& Parameters)
{
	const auto At = &FTDGTestBuilding::At;
	FTDGTestBuilding Building;

	Building.Sound->StartOutdoors(ETDGNoiseKind::Rain);
	TestNearlyEqual(TEXT("T05: sem trovão, a outra porta do escritório batendo chega com 13,4 m"), Building.Judge(ETDGNoiseKind::DoorSlam, At(9, 8)), 13.4f, 0.1f);

	const int32 Thunder = Building.Sound->StartOutdoors(ETDGNoiseKind::Thunder);
	Building.Listener->Heard.Reset();
	TestNearlyEqual(TEXT("T05: durante o trovão, faltam 6,6 m"), Building.Judge(ETDGNoiseKind::DoorSlam, At(9, 8)), -6.6f, 0.1f);
	TestTrue(TEXT("T05: e ela não fica sabendo de nada"), Building.Listener->Heard.IsEmpty());

	Building.Sound->StopSource(Thunder);
	TestNearlyEqual(TEXT("Depois dele, volta a chegar"), Building.Judge(ETDGNoiseKind::DoorSlam, At(9, 8)), 13.4f, 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherCallTest, "TerraDaGaroa.Weather.CallBeatsTheRain", TDGTestFlags)

bool FTDGWeatherCallTest::RunTest(const FString& Parameters)
{
	FTDGTestBuilding Building;
	Building.Listener->Hearing = 1.f; // O ouvido de quem joga.
	Building.Sound->StartOutdoors(ETDGNoiseKind::Rain);
	Building.Window->SetOpen(true);

	const auto GetCorners = [](const ATDGRoomVolume& Room)
	{
		const FBox Bounds = Room.GetBounds().ExpandBy(FVector(-30, -30, 0)); // Um corpo não encosta o centro na parede.
		const double Z = 100.0;
		return TArray<FVector>{ { Bounds.Min.X, Bounds.Min.Y, Z }, { Bounds.Min.X, Bounds.Max.Y, Z }, { Bounds.Max.X, Bounds.Min.Y, Z }, { Bounds.Max.X, Bounds.Max.Y, Z } };
	};

	// T28: portas fechadas é o pior caso para o chamado. A da rua, aberta, é o pior para o fundo.
	for (const bool bStreetDoorOpen : { false, true })
	{
		Building.StreetDoor->SetOpen(bStreetDoorOpen);
		float Worst = TNumericLimits<float>::Max();
		int32 Pairs = 0;
		for (const ATDGRoomVolume* Hers : Building.Sound->GetRooms())
		{
			for (const ATDGRoomVolume* Mine : Building.Sound->GetNeighbors(*Hers))
			{
				if (Hers->IsOutdoors() || Mine->IsOutdoors())
				{
					continue; // Ela não sai do prédio, e a rua é segura.
				}
				for (const FVector& Caller : GetCorners(*Hers))
				{
					for (const FVector& Ear : GetCorners(*Mine))
					{
						Building.Listener->Ear->SetActorLocation(Ear);
						const float Margin = Building.Judge(ETDGNoiseKind::EnemyCall, Caller);
						Worst = FMath::Min(Worst, Margin);
						++Pairs;
						TestTrue(FString::Printf(TEXT("T28: de (%.1f, %.1f), quem está em (%.1f, %.1f) ouve o chamado (margem %.1f)"),
							Caller.X / 100.0, Caller.Y / 100.0, Ear.X / 100.0, Ear.Y / 100.0, Margin), Margin > 0.f);
					}
				}
			}
		}
		TestEqual(TEXT("T28: quatro pares de cômodos vizinhos, nos dois sentidos, de canto a canto"), Pairs, 4 * 2 * 16);
		AddInfo(FString::Printf(TEXT("T28: com a porta da rua %s, a pior margem do chamado é %.2f m."), bStreetDoorOpen ? TEXT("aberta") : TEXT("fechada"), Worst));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherEarTest, "TerraDaGaroa.Weather.SoundsAsMuchAsItCovers", TDGTestFlags)

bool FTDGWeatherEarTest::RunTest(const FString& Parameters)
{
	const auto At = &FTDGTestBuilding::At;
	FTDGTestBuilding Building;
	AActor& Body = *Building.Listener->Ear;
	UTDGEarComponent* Ear = NewObject<UTDGEarComponent>(&Body);
	Ear->RegisterComponent();

	const auto CueOf = [&Building, Ear](int32 OriginId)
	{
		return Ear->MakeCue(*Building.Sound->GetSources().FindByPredicate([OriginId](const FTDGNoise& Source) { return Source.OriginId == OriginId; }));
	};
	const int32 Rain = Building.Sound->StartOutdoors(ETDGNoiseKind::Rain);

	Body.SetActorLocation(At(3, -3));
	TestNearlyEqual(TEXT("Na rua, a chuva soa inteira: 9 de 28"), CueOf(Rain).Volume, 9.f / 28.f, 0.001f);
	TestEqual(TEXT("e em volta de quem ouve, sem um lado"), CueOf(Rain).Place, At(3, -3));

	Body.SetActorLocation(At(9, 2));
	TestTrue(TEXT("No corredor fechado, sobra um fundo baixo e abafado, que não encobre nada"),
		CueOf(Rain).Volume == TDGSoundRules::OutdoorsMinVolume && CueOf(Rain).Cutoff < 1000.f && Building.Sound->GetBackground(At(9, 2)) == 0.f);

	Building.Window->SetOpen(true);
	TestNearlyEqual(TEXT("Janela aberta: soa os mesmos 7 m que encobre"), CueOf(Rain).Volume * TDGSoundRules::LoudestMargin, Building.Sound->GetBackground(At(9, 2)), 0.01f);
	TestTrue(TEXT("sem abafar, e vinda da janela"), CueOf(Rain).Cutoff > 10000.f && CueOf(Rain).Place == At(13, 0));

	const int32 TV = Building.Sound->StartSource(ETDGNoiseKind::TV, At(8, 2), nullptr);
	TestNearlyEqual(TEXT("Com chuva, a TV soa igual. As duas se misturam no ouvido"), CueOf(TV).Volume, 9.f / 28.f, 0.001f);
	TestNearlyEqual(TEXT("E a chuva, igual com a TV"), CueOf(Rain).Volume, 7.f / 28.f, 0.001f);

	const int32 Thunder = Building.Sound->StartOutdoors(ETDGNoiseKind::Thunder);
	TestNearlyEqual(TEXT("O trovão soa os 28 m que encobre"), CueOf(Thunder).Volume, 1.f, 0.001f);
	return true;
}

namespace TDGWeatherTest
{
	/** O que aconteceu em uma tempestade, em segundos desde o começo da chuva. */
	struct FStorm
	{
		TArray<float> Lightnings;
		TArray<float> Starts;
		TArray<float> Ends;
		TArray<float> Levels;
	};

	FStorm Watch(int32 Seed, float Seconds)
	{
		FTDGTestWorld World;
		const UTDGSoundSubsystem& Sound = *World.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>();
		ATDGWeatherActor* Weather = World.GetTestWorld()->SpawnActor<ATDGWeatherActor>();
		Weather->SetSeed(Seed);
		Weather->SetRaining(true);

		FStorm Storm;
		const float Start = World.GetTestWorld()->GetTimeSeconds();
		const auto Now = [&World, Start]() { return static_cast<float>(World.GetTestWorld()->GetTimeSeconds()) - Start; };
		Weather->OnLightning.AddLambda([&]() { Storm.Lightnings.Add(Now()); });
		Weather->OnThunder.AddLambda([&](bool bStarted)
		{
			(bStarted ? Storm.Starts : Storm.Ends).Add(Now());
			Storm.Levels.Add(Sound.GetBackground(FVector::ZeroVector));
		});
		World.Advance(Seconds);
		return Storm;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherStormTest, "TerraDaGaroa.Weather.LightningWarnsOfThunder", TDGTestFlags)

bool FTDGWeatherStormTest::RunTest(const FString& Parameters)
{
	using namespace TDGWeatherTest;
	const FStorm Storm = Watch(5, 90.f);
	if (!TestTrue(FString::Printf(TEXT("Em um minuto e meio, pelo menos três trovões (%d)"), Storm.Starts.Num()), Storm.Starts.Num() >= 3))
	{
		return false;
	}
	TestTrue(FString::Printf(TEXT("O primeiro relâmpago vem entre 6 e 12 s (%.1f)"), Storm.Lightnings[0]), Storm.Lightnings[0] > 5.9f && Storm.Lightnings[0] < 12.1f);
	for (int32 Index = 0; Index < Storm.Ends.Num(); ++Index)
	{
		TestNearlyEqual(TEXT("O trovão vem 2 s depois do relâmpago"), Storm.Starts[Index] - Storm.Lightnings[Index], 2.f, 0.05f);
		TestNearlyEqual(TEXT("e encobre por 2 s"), Storm.Ends[Index] - Storm.Starts[Index], 2.f, 0.05f);
		TestTrue(TEXT("Na rua, ele vale 30 m, e a chuva, 9"), Storm.Levels[Index * 2] == 30.f && Storm.Levels[Index * 2 + 1] == 9.f);
		if (Storm.Lightnings.IsValidIndex(Index + 1))
		{
			const float Gap = Storm.Lightnings[Index + 1] - Storm.Ends[Index];
			TestTrue(FString::Printf(TEXT("Até o relâmpago seguinte passam de 12 a 25 s (%.1f)"), Gap), Gap > 11.9f && Gap < 25.1f);
		}
	}
	TestTrue(TEXT("A mesma semente repete a tempestade"), Watch(5, 90.f).Lightnings == Storm.Lightnings);
	TestTrue(TEXT("Outra semente, não"), Watch(6, 90.f).Lightnings != Storm.Lightnings);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTDGWeatherStopTest, "TerraDaGaroa.Weather.StopsAtOnce", TDGTestFlags)

bool FTDGWeatherStopTest::RunTest(const FString& Parameters)
{
	FTDGTestWorld World;
	const UTDGSoundSubsystem& Sound = *World.GetTestWorld()->GetSubsystem<UTDGSoundSubsystem>();
	ATDGWeatherActor* Weather = World.GetTestWorld()->SpawnActor<ATDGWeatherActor>();
	const UDirectionalLightComponent* Flash = Weather->FindComponentByClass<UDirectionalLightComponent>();
	int32 Lightnings = 0;
	Weather->OnLightning.AddLambda([&Lightnings]() { ++Lightnings; });

	Weather->SetRaining(false);
	World.Advance(30.f);
	TestTrue(TEXT("No seco, nada soa nem relampeja"), Lightnings == 0 && Sound.GetSources().IsEmpty());

	Weather->SetRaining(true);
	Weather->SetRaining(true);
	TestEqual(TEXT("Pedir chuva duas vezes não faz chover em dobro"), Sound.GetSources().Num(), 1);
	while (Lightnings == 0 && Weather->GetGameTimeSinceCreation() < 60.f)
	{
		TestFalse(TEXT("Antes do relâmpago, não há clarão"), Flash->IsVisible());
		World.Advance(FTDGTestWorld::FrameTime);
	}
	TestTrue(TEXT("O relâmpago é um clarão, sem sombra, para ser visto em qualquer cômodo"), Flash->IsVisible() && Flash->Intensity > 0.f && !Flash->CastShadows);
	World.Advance(1.f);
	TestFalse(TEXT("que se apaga antes do trovão"), Flash->IsVisible());
	World.Advance(1.5f);
	TestTrue(TEXT("O trovão está encobrindo"), Weather->IsThundering() && Sound.GetSources().Num() == 2);

	Weather->SetRaining(false);
	TestTrue(TEXT("Parar a chuva no meio do trovão cala os dois"), !Weather->IsThundering() && !Weather->IsRaining() && Sound.GetSources().IsEmpty());
	Lightnings = 0;
	World.Advance(40.f);
	TestEqual(TEXT("e cancela o relâmpago seguinte"), Lightnings, 0);

	Weather->SetRaining(true);
	Weather->Destroy();
	TestTrue(TEXT("Tirar o clima do mapa também para a chuva"), Sound.GetSources().IsEmpty());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
