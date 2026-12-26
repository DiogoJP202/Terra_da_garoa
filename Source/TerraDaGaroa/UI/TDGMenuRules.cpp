// Terra da Garoa

#include "UI/TDGMenuRules.h"

ETDGMenuCommand TDGMenuRules::Translate(const FKey& Key)
{
	static const TMap<FKey, ETDGMenuCommand> Commands = {
		{ EKeys::W, ETDGMenuCommand::Up }, { EKeys::Up, ETDGMenuCommand::Up }, { EKeys::Gamepad_DPad_Up, ETDGMenuCommand::Up }, { EKeys::Gamepad_LeftStick_Up, ETDGMenuCommand::Up },
		{ EKeys::S, ETDGMenuCommand::Down }, { EKeys::Down, ETDGMenuCommand::Down }, { EKeys::Gamepad_DPad_Down, ETDGMenuCommand::Down }, { EKeys::Gamepad_LeftStick_Down, ETDGMenuCommand::Down },
		{ EKeys::A, ETDGMenuCommand::Left }, { EKeys::Left, ETDGMenuCommand::Left }, { EKeys::Gamepad_DPad_Left, ETDGMenuCommand::Left }, { EKeys::Gamepad_LeftStick_Left, ETDGMenuCommand::Left },
		{ EKeys::D, ETDGMenuCommand::Right }, { EKeys::Right, ETDGMenuCommand::Right }, { EKeys::Gamepad_DPad_Right, ETDGMenuCommand::Right }, { EKeys::Gamepad_LeftStick_Right, ETDGMenuCommand::Right },
		{ EKeys::Enter, ETDGMenuCommand::Confirm }, { EKeys::E, ETDGMenuCommand::Confirm }, { EKeys::SpaceBar, ETDGMenuCommand::Confirm }, { EKeys::Gamepad_FaceButton_Bottom, ETDGMenuCommand::Confirm },
		{ EKeys::Escape, ETDGMenuCommand::Back }, { EKeys::BackSpace, ETDGMenuCommand::Back }, { EKeys::Gamepad_FaceButton_Right, ETDGMenuCommand::Back },
		{ EKeys::Q, ETDGMenuCommand::NextTab }, { EKeys::Gamepad_RightShoulder, ETDGMenuCommand::NextTab }, { EKeys::Gamepad_LeftShoulder, ETDGMenuCommand::NextTab },
		{ EKeys::Tab, ETDGMenuCommand::Close }, { EKeys::I, ETDGMenuCommand::Close }, { EKeys::P, ETDGMenuCommand::Close }, { EKeys::Gamepad_Special_Left, ETDGMenuCommand::Close }, { EKeys::Gamepad_Special_Right, ETDGMenuCommand::Close }
	};
	return Commands.FindRef(Key, ETDGMenuCommand::None);
}

int32 TDGMenuRules::MoveInGrid(int32 Index, int32 Count, int32 Columns, ETDGMenuCommand Command)
{
	const int32 Column = Index % Columns;
	int32 Next = Index;
	switch (Command)
	{
	case ETDGMenuCommand::Up:
		Next -= Columns;
		break;
	case ETDGMenuCommand::Down:
		Next += Columns;
		break;
	case ETDGMenuCommand::Left:
		Next -= Column > 0 ? 1 : 0;
		break;
	case ETDGMenuCommand::Right:
		Next += Column + 1 < Columns ? 1 : 0;
		break;
	default:
		break;
	}
	return Next >= 0 && Next < Count ? Next : Index;
}
