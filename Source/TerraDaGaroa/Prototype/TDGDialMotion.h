// Terra da Garoa

#pragma once

#include "CoreMinimal.h"
#include "TDGDialMotion.generated.h"

/** O ritmo de quem disca e o do disco. */
USTRUCT()
struct FTDGDialPace
{
	GENERATED_BODY()

	/** O dedo indo até o furo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.01", Units = "s"))
	float ReachSeconds = 0.12f;

	/** O dedo levando o furo até o batente, em graus por segundo. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "30"))
	float TurnSpeed = 450.f;

	/** O dedo saindo do furo, com o disco ainda no batente. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "0.01", Units = "s"))
	float LiftSeconds = 0.05f;

	/** O disco voltando sozinho, em graus por segundo. Com 300, são 10 estalos por segundo, como em um telefone de verdade. */
	UPROPERTY(EditAnywhere, Category = "TDG", meta = (ClampMin = "30"))
	float ReturnSpeed = 300.f;
};

/** O que o disco fez em um avanço. */
struct FTDGDialEvents
{
	/** Furos que passaram na ida. */
	int32 Notches = 0;

	/** Estalos da volta. São eles que dizem o número à central. */
	int32 Pulses = 0;

	/** Números que terminaram de ser discados. */
	TArray<int32> Digits;
};

/**
 * Um telefone de disco e o dedo que o gira, sem malha nem som. Dá para testar sem abrir um
 * mapa, e a mão, o disco e os estalos leem a mesma regra.
 *
 * Os furos ficam a cada 30 graus, do 1 ao 0 no sentido anti-horário. Discar é levar o furo do
 * número até o batente e soltar. O disco volta sozinho e estala uma vez por unidade; o zero
 * vale dez.
 */
class FTDGDialMotion
{
public:
	static constexpr float HoleStep = 30.f;

	/** O batente, na posição das 4 horas: graus no sentido anti-horário, a partir da direita. */
	static constexpr float StopAngle = -30.f;

	static int32 GetPulses(int32 Digit) { return Digit == 0 ? 10 : Digit; }

	/** Quanto o disco gira para o furo do número chegar ao batente. */
	static float GetTurn(int32 Digit) { return (GetPulses(Digit) + 1) * HoleStep; }

	/** O furo de um número com o disco girado, visto de frente: Y para a direita e Z para cima, em raios do círculo dos furos. X é zero, no disco. */
	static FVector GetHole(int32 Digit, float Angle);

	/** Põe um número na fila. Dá para digitar mais rápido do que o disco gira. */
	void Press(int32 Digit) { Queue.Add(Digit); }

	/** Larga tudo: esquece a fila e volta ao repouso. */
	void Reset() { *this = FTDGDialMotion(); }

	FTDGDialEvents Advance(float Seconds, const FTDGDialPace& Pace);

	/** Quanto o disco está girado, no sentido horário. */
	float GetAngle() const { return Angle; }

	/** A ponta do dedo, como em GetHole. X é quanto ela está fora do disco: 0 no furo, 1 em repouso. */
	const FVector& GetFinger() const { return Finger; }

	/** O dedo está no furo, levando o disco. */
	bool IsTurning() const { return Step == EStep::Turn; }

	/** Nem discando nem com números na fila. */
	bool IsIdle() const { return Step == EStep::Rest && Queue.IsEmpty(); }

	/** Números na fila, contando o que está sendo discado. */
	int32 GetPending() const { return Queue.Num(); }

private:
	enum class EStep : uint8
	{
		Rest,
		Reach,
		Turn,
		Lift,
		Return
	};

	float GetStepSeconds(const FTDGDialPace& Pace) const;
	void Enter(EStep NewStep);

	/** Leva a mão para perto de um lugar, sem encostar no disco. */
	void Hover(const FVector& Place, float Seconds);

	/** Onde a mão espera: embaixo, à direita do disco. */
	static const FVector RestFinger;

	/** O primeiro é o que está sendo discado. */
	TArray<int32> Queue;

	EStep Step = EStep::Rest;
	float Elapsed = 0.f;
	float Angle = 0.f;
	FVector Finger = RestFinger;

	/** Onde o dedo estava ao começar a ir para o furo. */
	FVector ReachFrom = RestFinger;
};
