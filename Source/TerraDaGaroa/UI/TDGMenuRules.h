// Terra da Garoa

#pragma once

#include "InputCoreTypes.h"

/** O que se pode pedir a uma tela, venha do teclado ou do controle. */
enum class ETDGMenuCommand : uint8
{
	None,
	Up,
	Down,
	Left,
	Right,
	Confirm,
	Back,
	NextTab,
	/** Fecha tudo de uma vez, com a mesma tecla que abriu. */
	Close
};

/** Teclas das telas e o caminho da seleção. Sem widget, para os testes. */
namespace TDGMenuRules
{
	ETDGMenuCommand Translate(const FKey& Key);

	inline bool IsDirection(ETDGMenuCommand Command)
	{
		return Command == ETDGMenuCommand::Up || Command == ETDGMenuCommand::Down || Command == ETDGMenuCommand::Left || Command == ETDGMenuCommand::Right;
	}

	/** O vizinho em uma grade. Na borda, fica onde está. */
	int32 MoveInGrid(int32 Index, int32 Count, int32 Columns, ETDGMenuCommand Command);

	/** O próximo de uma lista, que dá a volta no fim. */
	inline int32 Cycle(int32 Index, int32 Count, int32 Step)
	{
		return Count > 0 ? ((Index + Step) % Count + Count) % Count : INDEX_NONE;
	}
}
