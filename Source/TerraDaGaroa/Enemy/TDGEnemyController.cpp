// Terra da Garoa

#include "Enemy/TDGEnemyController.h"

#include "Enemy/TDGEnemy.h"
#include "Enemy/TDGEnemyProfile.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Sound/TDGPortalComponent.h"
#include "Sound/TDGRoomVolume.h"
#include "Sound/TDGSoundSubsystem.h"
#include "TerraDaGaroa.h"
#include "TimerManager.h"

namespace
{
	/** Dez vezes por segundo ela percebe o que está ao alcance. */
	constexpr float FeelInterval = 0.1f;

	/** Os cômodos se registram no BeginPlay, que pode vir depois de ela ganhar o corpo. */
	constexpr float StartDelay = 0.1f;

	/** Distância da porta ao parar para escutar, e ao entrar. */
	constexpr double DoorDistance = 100.0;

	/** A esta distância de onde pararia, ela já está diante da porta. */
	constexpr double AtDoorstep = 50.0;

	/** Folga entre um ponto sorteado e as paredes. */
	constexpr double WallMargin = 60.0;

	/** Um ponto mais perto que isto não seria um passeio. */
	constexpr double MinStep = 100.0;

	/** Altura máxima entre o chão e a malha de navegação. Deixa de fora o tampo das mesas. */
	constexpr double FloorTolerance = 30.0;

	/** Até onde procurar chão livre quando o ruído veio de cima de um móvel. */
	constexpr double FloorSearch = 200.0;

	constexpr float ArrivalRadius = 25.f;

	/** Força de um encontrão. Nenhum ruído do prédio chega a tanto. */
	constexpr float TouchStrength = 30.f;
}

ATDGEnemyController::ATDGEnemyController()
{
	Random.GenerateNewSeed();
}

void ATDGEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Body = CastChecked<ATDGEnemy>(InPawn);
	Body->OnDoorFound.AddUObject(this, &ATDGEnemyController::HandleDoor);
	NextCall = GetTime() + Body->GetProfile().CallSeconds.Min;
	WakeUp();

	// Dez amostras no tempo de "presa": se todas couberem em 10 cm, ela não saiu do lugar.
	GetPathFollowingComponent()->SetBlockDetection(10.f, Body->GetProfile().StuckSeconds / 10.f, 10);

	GetWorldTimerManager().SetTimer(StateTimer, FTimerDelegate::CreateUObject(this, &ATDGEnemyController::Enter, ETDGEnemyState::Patrol), StartDelay, false);
}

void ATDGEnemyController::WakeUp()
{
	Memory.Reset(Body->GetProfile());
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->AddListener(this);
	GetWorldTimerManager().SetTimer(FeelTimer, this, &ATDGEnemyController::Feel, FeelInterval, true);
}

void ATDGEnemyController::OnUnPossess()
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->RemoveListener(this);
	if (Body)
	{
		Body->OnDoorFound.RemoveAll(this);
	}
	Target.Reset();
	Destination.Reset();
	Super::OnUnPossess();
	Body = nullptr;
}

const AActor* ATDGEnemyController::GetEar() const
{
	return Body;
}

float ATDGEnemyController::GetHearing() const
{
	const UTDGEnemyProfile& Profile = Body->GetProfile();
	switch (State)
	{
	case ETDGEnemyState::Listen:
		return Profile.HearingListening;
	case ETDGEnemyState::Hunt:
	case ETDGEnemyState::Attack:
		return Profile.HearingHunting;
	default:
		return Profile.HearingWalking;
	}
}

float ATDGEnemyController::GetStateSeconds() const
{
	return static_cast<float>(GetTime() - StateTime);
}

double ATDGEnemyController::GetTime() const
{
	return GetWorld()->GetTimeSeconds();
}

// ---------------------------------------------------------------- Decidir

void ATDGEnemyController::HearNoise(const FTDGHeardNoise& Heard)
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGCreature);

	const TOptional<FTDGEvidence> Evidence = Memory.Remember(Heard, GetTime());
	if (!Evidence)
	{
		return;
	}

	// O mesmo ruído de novo atualiza o alvo. Quem caça, ou já chegou aonde ia, segue o último que
	// mereça conferir. A caminho de um lugar, outro ruído precisa valer bem mais: trocar por
	// qualquer diferença a deixaria indecisa entre dois sons parecidos.
	const FVector Here = Body->GetActorLocation();
	const bool bSame = Target && !Target->bTouch && Target->Heard.OriginId == Heard.OriginId;
	const bool bFree = State == ETDGEnemyState::Hunt || Searched > 0 || (State == ETDGEnemyState::Attack && !IsTouching());
	const bool bWorthIt = Memory.GetStrength(*Evidence, GetTime()) > Body->GetProfile().InvestigateAbove;
	if (!Target || bSame || (bFree && bWorthIt) || Memory.GetNote(*Evidence, Here, GetTime()) > Memory.GetNote(*Target, Here, GetTime()) * Body->GetProfile().SwitchFactor)
	{
		Follow(*Evidence);
	}
}

void ATDGEnemyController::Follow(const FTDGEvidence& Evidence)
{
	Target = Evidence;
	Searched = 0;
	OnFollowed.Broadcast(Evidence);

	FTDGEnemySituation Now;
	Now.News = Memory.GetStrength(Evidence, GetTime());
	Now.bNowhereToGo = IsAtDeadEnd();
	if (Now.bNowhereToGo)
	{
		CloseSearch();
	}
	Decide(Now);
}

void ATDGEnemyController::Decide(FTDGEnemySituation Now)
{
	const UTDGEnemyProfile& Profile = Body->GetProfile();
	Now.bSearching = bSearching && Target;
	const ETDGEnemyState Next = TDGEnemyRules::NextState(State, Now, Profile.InvestigateAbove, Profile.HuntAbove);
	if (Next != State)
	{
		Enter(Next);
	}
	else if (State == ETDGEnemyState::Listen && Target)
	{
		SetFocalPoint(Target->Heard.Place);
		if (Now.bNowhereToGo)
		{
			// Enquanto houver o que ouvir lá fora, ela continua diante da porta.
			GetWorldTimerManager().SetTimer(StateTimer, this, &ATDGEnemyController::HandleTimeUp, Profile.ListenSeconds, false);
		}
	}
	else if (State == ETDGEnemyState::Investigate || State == ETDGEnemyState::Hunt)
	{
		GoToTarget();
	}
	else if (State == ETDGEnemyState::Attack)
	{
		Go(Target->Heard.Place); // Perdeu o toque durante o aviso. Vai pelo que ouve.
	}
}

void ATDGEnemyController::Enter(ETDGEnemyState Next)
{
	const UTDGEnemyProfile& Profile = Body->GetProfile();
	const ETDGEnemyState Previous = State;
	State = Next;
	StateTime = GetTime();

	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(StateTimer);
	Timers.ClearTimer(CallTimer);
	Body->ShowState(State);
	OnStateChanged.Broadcast(Previous, State);

	// O que pode mudar o estado de novo fica por último em cada caso.
	switch (State)
	{
	case ETDGEnemyState::Patrol:
		Target.Reset();
		Body->SetSpeed(Profile.PatrolSpeed);
		Timers.SetTimer(StateTimer, this, &ATDGEnemyController::HandleTimeUp, Random.FRandRange(Profile.PatrolSeconds.Min, Profile.PatrolSeconds.Max), false);
		Timers.SetTimer(CallTimer, this, &ATDGEnemyController::Call, FMath::Max(0.05f, static_cast<float>(NextCall - GetTime())), false);
		GoOnPatrol();
		break;

	case ETDGEnemyState::Listen:
		Stop();
		if (Target)
		{
			SetFocalPoint(Target->Heard.Place);
		}
		Timers.SetTimer(StateTimer, this, &ATDGEnemyController::HandleTimeUp, Profile.ListenSeconds, false);
		GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->ListenToSources(*this);
		break;

	case ETDGEnemyState::Investigate:
		bSearching = true;
		PatrolPlace.Reset();
		Body->SetSpeed(Profile.InvestigateSpeed);
		GoToTarget();
		break;

	case ETDGEnemyState::Hunt:
		bSearching = true;
		PatrolPlace.Reset();
		Body->SetSpeed(Profile.HuntSpeed);
		if (GetTime() >= NextAlert)
		{
			CryAlert();
		}
		GoToTarget();
		break;

	case ETDGEnemyState::Attack:
		// Avisa correndo. Se ela parasse, bastaria seguir em frente para escapar.
		Timers.SetTimer(StateTimer, this, &ATDGEnemyController::HandleTimeUp, Profile.WarningSeconds, false);
		Body->SetSpeed(Profile.HuntSpeed);
		Body->Cry(ETDGNoiseKind::EnemyWarning);
		Go(Target->Heard.Place);
		break;
	}
}

void ATDGEnemyController::HandleTimeUp()
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGCreature);

	if (State == ETDGEnemyState::Attack)
	{
		Strike();
		return;
	}
	if (State == ETDGEnemyState::Listen && !bSearching)
	{
		// Nada confirmou o que ela tinha ouvido. Antes de voltar à ronda, vê se lembra de algo melhor.
		Target.Reset();
		if (const TOptional<FTDGEvidence> Other = Memory.FindBest(Body->GetActorLocation(), GetTime()))
		{
			Follow(*Other);
			return;
		}
	}
	FTDGEnemySituation Now;
	Now.bDone = true;
	Decide(Now);
}

void ATDGEnemyController::CloseSearch()
{
	Memory.Settle(*Target, GetTime());
	ListenedAt.Reset();
	bSearching = false;
}

void ATDGEnemyController::FinishSearch()
{
	CloseSearch();
	SetFocalPoint(Target->Heard.Place);
	Target.Reset();

	FTDGEnemySituation Now;
	Now.bDone = true;
	Decide(Now);
}

// ---------------------------------------------------------------- Sentir e atacar

float ATDGEnemyController::GetTouchReach() const
{
	const UTDGEnemyProfile& Profile = Body->GetProfile();
	switch (State)
	{
	case ETDGEnemyState::Investigate:
	case ETDGEnemyState::Hunt:
		return Profile.ArmsReach;
	case ETDGEnemyState::Attack:
		return Profile.StrikeReach;
	default:
		return Profile.BodyReach;
	}
}

bool ATDGEnemyController::IsTouching() const
{
	return Target && Target->bTouch && GetTime() - Target->Time < FeelInterval * 1.5f;
}

void ATDGEnemyController::Feel()
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGCreature);

	if (GetTime() < GraceEnd)
	{
		return;
	}
	if (const APawn* Someone = Body->FindSomeoneWithin(GetTouchReach()))
	{
		Touch(Someone->GetActorLocation());
	}
}

void ATDGEnemyController::Touch(const FVector& Place)
{
	FTDGEvidence Evidence;
	Evidence.bTouch = true;
	Evidence.Strength = TouchStrength;
	Evidence.Time = GetTime();
	Evidence.Heard.Place = Place;
	Evidence.Heard.Room = GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->GetRoomAt(Place);
	Target = Evidence;
	Searched = 0;
	if (State == ETDGEnemyState::Attack)
	{
		Go(Place); // O golpe já começou. Só acompanha quem está ao alcance dele.
		return;
	}
	SetFocalPoint(Place);

	FTDGEnemySituation Now;
	Now.bTouched = true;
	Now.bFirstTouch = !bHasTouched;
	if (!bHasTouched)
	{
		bHasTouched = true;
		GraceEnd = GetTime() + Body->GetProfile().GraceSeconds;
		Hold(Body->GetProfile().GraceSeconds);
		CryAlert(); // Sempre, mesmo que tenha acabado de gritar: é o aviso de que o próximo pega.
	}
	OnTouched.Broadcast(Now.bFirstTouch);
	Decide(Now);
}

void ATDGEnemyController::Strike()
{
	if (APawn* Someone = Body->FindSomeoneWithin(Body->GetProfile().StrikeReach))
	{
		// Daqui em diante ela só segura quem pegou. O resto é com quem criou a partida.
		bHoldingSomeone = true;
		Stop();
		GetWorldTimerManager().ClearAllTimersForObject(this);
		GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->RemoveListener(this);
		OnCaught.Broadcast(*Someone);
		return;
	}

	// Errou. Corre até o que ouviu enquanto avisava ou, sem nada novo, até onde encostou.
	FTDGEnemySituation Now;
	Now.bDone = true;
	Decide(Now);
}

void ATDGEnemyController::LetGo(float GraceSeconds)
{
	if (!bHoldingSomeone)
	{
		return;
	}
	bHoldingSomeone = false;
	Target.Reset();
	ListenedAt.Reset();
	PatrolPlace.Reset();
	bSearching = false;
	bGoingToDoor = false;
	bRetried = false;
	Searched = 0;

	WakeUp();
	GraceEnd = GetTime() + GraceSeconds;
	Hold(GraceSeconds);
	Body->SetPassable(true); // Em um corredor estreito, quem ela soltou ficaria preso entre ela e a parede.
	Enter(ETDGEnemyState::Listen);
}

// ---------------------------------------------------------------- Andar

void ATDGEnemyController::GoOnPatrol()
{
	const UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	const ATDGRoomVolume* Here = Sound->GetRoomAt(Body->GetActorLocation());
	if (!PatrolPlace && Here)
	{
		TArray<const ATDGRoomVolume*> Rooms = Sound->GetNeighbors(*Here);
		Rooms.RemoveAll([](const ATDGRoomVolume* Room) { return Room->IsOutdoors(); });
		Rooms.Add(Here);
		PatrolPlace = PickPoint(*Rooms[Random.RandRange(0, Rooms.Num() - 1)]);
	}
	if (PatrolPlace)
	{
		Go(*PatrolPlace);
	}
}

void ATDGEnemyController::GoToTarget()
{
	const UTDGPortalComponent* Door = Target->Heard.Sum.Via.Get();
	const bool bCanEnter = CanEnterTargetRoom();
	bGoingToDoor = false;
	if (Door && Searched == 0)
	{
		// Correndo, ela entra direto. Investigando, para e escuta antes de entrar.
		if (Door != ListenedAt && (State == ETDGEnemyState::Investigate || !bCanEnter))
		{
			bGoingToDoor = true;
			Go(GetDoorstep(*Door, false));
			return;
		}
		if (bCanEnter)
		{
			Go(GetDoorstep(*Door, true));
			return;
		}
	}
	if (!bCanEnter)
	{
		FinishSearch();
		return;
	}
	Go(Searched == 0 ? Target->Heard.Place : PickPoint(*Target->Heard.Room, Door ? nullptr : &Target->Heard.Place));
}

FVector ATDGEnemyController::GetDoorstep(const UTDGPortalComponent& Door, bool bFarSide) const
{
	const FVector Across = Door.GetForwardVector() * DoorDistance;
	const bool bAhead = ((Body->GetActorLocation() - Door.GetComponentLocation()) | Across) > 0.0;
	return Door.GetComponentLocation() + (bAhead != bFarSide ? Across : -Across);
}

bool ATDGEnemyController::IsAtDeadEnd() const
{
	const UTDGPortalComponent* Door = Target->Heard.Sum.Via.Get();
	return Door && !CanEnterTargetRoom() && FVector::Dist2D(Body->GetActorLocation(), GetDoorstep(*Door, false)) <= AtDoorstep;
}

bool ATDGEnemyController::CanEnterTargetRoom() const
{
	const UTDGPortalComponent* Door = Target->Heard.Sum.Via.Get();
	const ATDGRoomVolume* Room = Target->Heard.Room.Get();
	return Room && !Room->IsOutdoors() && (!Door || Door->IsWalkable());
}

void ATDGEnemyController::Go(const FVector& Place)
{
	// Sempre no chão em que ela pisa. Um ruído sobre a mesa não pode mandá-la para o tampo.
	FVector OnFloor(Place.X, Place.Y, Body->GetNavAgentLocation().Z);
	ProjectToFloor(OnFloor, FloorSearch);

	// Pedir de novo a mesma rota zeraria a conta de quando ela está presa.
	if (Destination && Destination->Equals(OnFloor, 1.0) && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}
	Destination = OnFloor;
	bRetried = false;
	Move();
}

bool ATDGEnemyController::ProjectToFloor(FVector& Point, double Radius) const
{
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation OnFloor;
	if (!Navigation || !Navigation->ProjectPointToNavigation(Point, OnFloor, FVector(Radius, Radius, FloorTolerance)))
	{
		return false;
	}
	Point = OnFloor.Location;
	return true;
}

void ATDGEnemyController::Move()
{
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(MoveEndTimer);
	if (!Destination || Timers.IsTimerActive(HoldTimer))
	{
		return;
	}
	ClearFocus(EAIFocusPriority::Gameplay);

	FAIMoveRequest Request(*Destination);
	Request.SetAllowPartialPath(false);
	Request.SetReachTestIncludesAgentRadius(false);
	Request.SetAcceptanceRadius(ArrivalRadius);
	MoveTo(Request);
}

void ATDGEnemyController::Stop()
{
	Destination.Reset();
	GetWorldTimerManager().ClearTimer(MoveEndTimer);
	StopMovement();
}

void ATDGEnemyController::Hold(float Seconds)
{
	StopMovement();
	GetWorldTimerManager().SetTimer(HoldTimer, this, &ATDGEnemyController::EndHold, Seconds, false);
}

void ATDGEnemyController::EndHold()
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGCreature);

	GetWorldTimerManager().ClearTimer(HoldTimer);
	Body->SetPassable(false);
	Move();
}

void ATDGEnemyController::HandleDoor(UTDGPortalComponent& Door)
{
	if (Destination && !GetWorldTimerManager().IsTimerActive(HoldTimer))
	{
		Door.RequestOpen(Body, Body->GetProfile().DoorSeconds);
		Hold(Body->GetProfile().DoorSeconds);
	}
}

void ATDGEnemyController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);
	if (Result.Code == EPathFollowingResult::Aborted || !Body)
	{
		return; // Foi ela mesma que mudou de ideia.
	}

	// A Unreal responde na hora quando ela já está no lugar. Esperar um quadro evita que um
	// destino puxe o outro dentro da mesma chamada.
	GetWorldTimerManager().SetTimer(MoveEndTimer, FTimerDelegate::CreateUObject(this, &ATDGEnemyController::HandleMoveEnd, Result.IsSuccess()), 0.01f, false);
}

void ATDGEnemyController::HandleMoveEnd(bool bReached)
{
	CSV_SCOPED_TIMING_STAT_EXCLUSIVE(TDGCreature);

	if (State == ETDGEnemyState::Attack)
	{
		return; // Foi até onde dava. O golpe sai na hora marcada.
	}
	if (bReached)
	{
		HandleArrival();
	}
	else if (!bRetried)
	{
		bRetried = true;
		Move();
	}
	else
	{
		GiveUp();
	}
}

void ATDGEnemyController::HandleArrival()
{
	if (State == ETDGEnemyState::Patrol)
	{
		PatrolPlace.Reset();
		GoOnPatrol();
		return;
	}

	FTDGEnemySituation Now;
	Now.bDone = true;
	if (bGoingToDoor)
	{
		ListenedAt = Target->Heard.Sum.Via;
		if (CanEnterTargetRoom())
		{
			Decide(Now);
		}
		else
		{
			FinishSearch(); // Daqui ela não passa. Só escuta.
		}
		return;
	}

	const bool bJustEntered = Target->Heard.Sum.Via.IsValid() && Searched == 0;
	++Searched;
	if (bJustEntered)
	{
		// Do lado de cá só se sabia a porta. Já dentro, dá para ouvir de onde vem uma TV.
		GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->ListenToSources(*this);
		if (Searched == 0)
		{
			return; // Achou o que seguir.
		}
	}

	if (State == ETDGEnemyState::Hunt)
	{
		if (const TOptional<FTDGEvidence> Newer = Memory.FindBest(Body->GetActorLocation(), GetTime(), Target->Time))
		{
			Follow(*Newer);
			return;
		}
		Decide(Now);
	}
	else if (Searched < Body->GetProfile().SearchPoints)
	{
		GoToTarget();
	}
	else
	{
		FinishSearch();
	}
}

void ATDGEnemyController::GiveUp()
{
	const UTDGPortalComponent* Nearest = nullptr;
	for (const UTDGPortalComponent* Portal : GetWorld()->GetSubsystem<UTDGSoundSubsystem>()->GetPortals())
	{
		if (!Nearest || FVector::DistSquared(Portal->GetComponentLocation(), Body->GetActorLocation()) < FVector::DistSquared(Nearest->GetComponentLocation(), Body->GetActorLocation()))
		{
			Nearest = Portal;
		}
	}
	UE_LOG(LogTDG, Warning, TEXT("A criatura não conseguiu passar e desistiu. Abertura mais próxima: %s."), Nearest ? *Nearest->GetDisplayName().ToString() : TEXT("nenhuma"));

	if (Target)
	{
		CloseSearch();
		Target.Reset();
	}
	PatrolPlace.Reset();
	OnGaveUp.Broadcast(Nearest);
	Enter(ETDGEnemyState::Listen);
}

void ATDGEnemyController::Call()
{
	const FFloatInterval& Seconds = Body->GetProfile().CallSeconds;
	const float Wait = Random.FRandRange(Seconds.Min, Seconds.Max);
	NextCall = GetTime() + Wait;
	GetWorldTimerManager().SetTimer(CallTimer, this, &ATDGEnemyController::Call, Wait, false);
	Body->Cry(ETDGNoiseKind::EnemyCall);
}

void ATDGEnemyController::CryAlert()
{
	NextAlert = GetTime() + Body->GetProfile().AlertPauseSeconds;
	Body->Cry(ETDGNoiseKind::EnemyAlert);
}

FVector ATDGEnemyController::PickPoint(const ATDGRoomVolume& Room, const FVector* Near)
{
	const UTDGSoundSubsystem* Sound = GetWorld()->GetSubsystem<UTDGSoundSubsystem>();
	const FBox Bounds = Room.GetBounds();
	FBox Area = Bounds.ExpandBy(FVector(-WallMargin, -WallMargin, 0.0));
	if (Near)
	{
		Area = Area.Overlap(FBox::BuildAABB(*Near, FVector(Body->GetProfile().SearchRadius)));
	}

	constexpr int32 Tries = 20;
	for (int32 Try = 0; Area.IsValid && Try < Tries; ++Try)
	{
		FVector Point(Random.FRandRange(Area.Min.X, Area.Max.X), Random.FRandRange(Area.Min.Y, Area.Max.Y), Bounds.Min.Z);
		if (ProjectToFloor(Point, 50.0) && Sound->GetRoomAt(Point) == &Room && FVector::Dist2D(Point, Body->GetActorLocation()) >= MinStep)
		{
			return Point;
		}
	}
	return Near ? *Near : Bounds.GetCenter();
}
