// Terra da Garoa

#include "Persistence/TDGSaveFile.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Persistence/TDGSaveGame.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "TerraDaGaroa.h"

namespace
{
	constexpr int32 LocalUser = 0;

	struct FHeader
	{
		static constexpr uint32 ExpectedMagic = 0x53474454; // "TDGS"

		uint32 Magic = ExpectedMagic;
		int32 Version = UTDGSaveGame::CurrentVersion;
		uint32 Sequence = 0;
		uint32 Size = 0;
		uint32 Crc = 0;

		friend FArchive& operator<<(FArchive& Ar, FHeader& Header)
		{
			return Ar << Header.Magic << Header.Version << Header.Sequence << Header.Size << Header.Crc;
		}
	};

	struct FSlot
	{
		ETDGSaveStatus Status = ETDGSaveStatus::Missing;
		uint32 Sequence = 0;
		TArray<uint8> Content;
	};

	FSlot ReadSlot(const FString& SlotName)
	{
		FSlot Slot;
		TArray<uint8> File;
		if (!UGameplayStatics::DoesSaveGameExist(SlotName, LocalUser))
		{
			return Slot;
		}
		Slot.Status = ETDGSaveStatus::Damaged;
		if (!UGameplayStatics::LoadDataFromSlot(File, SlotName, LocalUser))
		{
			return Slot;
		}

		FMemoryReader Reader(File);
		FHeader Header;
		Reader << Header;
		const int64 Start = Reader.Tell();
		if (Reader.IsError() || Header.Magic != FHeader::ExpectedMagic || File.Num() - Start != Header.Size || FCrc::MemCrc32(File.GetData() + Start, Header.Size) != Header.Crc)
		{
			return Slot;
		}
		Slot.Sequence = Header.Sequence;
		Slot.Status = Header.Version > UTDGSaveGame::CurrentVersion ? ETDGSaveStatus::TooNew : ETDGSaveStatus::Ready;
		Slot.Content = TArray<uint8>(File.GetData() + Start, Header.Size);
		return Slot;
	}

	/** Qual dos dois vale. Índice inválido se nenhum está inteiro. */
	int32 FindNewest(const TArray<FSlot>& Slots)
	{
		int32 Newest = INDEX_NONE;
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			if (Slots[Index].Status == ETDGSaveStatus::Ready && (Newest == INDEX_NONE || Slots[Index].Sequence > Slots[Newest].Sequence))
			{
				Newest = Index;
			}
		}
		return Newest;
	}

	/**
	 * Em qual dos dois gravar: no que faz menos falta. O último inteiro só é escrito por cima se não
	 * houver outro lugar, e isso nunca acontece com dois arquivos.
	 */
	int32 ChooseTarget(const TArray<FSlot>& Slots)
	{
		const int32 Newest = FindNewest(Slots);
		const auto GetWorth = [&Slots, Newest](int32 Index)
		{
			switch (Slots[Index].Status)
			{
			case ETDGSaveStatus::Missing:
				return 0;
			case ETDGSaveStatus::Damaged:
				return 1;
			case ETDGSaveStatus::TooNew:
				return 3; // Este jogo não o lê, mas quem o fez lê.
			default:
				return Index == Newest ? 4 : 2;
			}
		};
		const int32 First = GetWorth(0);
		const int32 Second = GetWorth(1);
		return First != Second ? (First < Second ? 0 : 1) : (Slots[0].Sequence <= Slots[1].Sequence ? 0 : 1);
	}

	TArray<FSlot> ReadSlots(const FString& Name)
	{
		TArray<FSlot> Slots;
		for (const FString& SlotName : TDGSaveFile::GetSlots(Name))
		{
			Slots.Add(ReadSlot(SlotName));
		}
		return Slots;
	}
}

TArray<FString> TDGSaveFile::GetSlots(const FString& Name)
{
	return { Name + TEXT("_A"), Name + TEXT("_B") };
}

bool TDGSaveFile::Write(const FString& Name, UTDGSaveGame& Save)
{
	const TArray<FSlot> Slots = ReadSlots(Name);
	const int32 Target = ChooseTarget(Slots);

	TArray<uint8> Content;
	if (!UGameplayStatics::SaveGameToMemory(&Save, Content))
	{
		return false;
	}
	FHeader Header;
	Header.Sequence = FMath::Max(Slots[0].Sequence, Slots[1].Sequence) + 1;
	Header.Size = Content.Num();
	Header.Crc = FCrc::MemCrc32(Content.GetData(), Content.Num());

	TArray<uint8> File;
	FMemoryWriter Writer(File);
	Writer << Header;
	File.Append(Content);

	// Ler de volta é o único jeito de saber que o disco aceitou tudo.
	const FString SlotName = GetSlots(Name)[Target];
	TArray<uint8> Written;
	const bool bWritten = UGameplayStatics::SaveDataToSlot(File, SlotName, LocalUser) && UGameplayStatics::LoadDataFromSlot(Written, SlotName, LocalUser) && Written == File;
	if (!bWritten)
	{
		UE_LOG(LogTDG, Error, TEXT("Não foi possível gravar o save em %s. O anterior continua valendo."), *SlotName);
	}
	return bWritten;
}

TDGSaveFile::FFound TDGSaveFile::Read(const FString& Name)
{
	const TArray<FSlot> Slots = ReadSlots(Name);
	const int32 Newest = FindNewest(Slots);
	const auto HasAny = [&Slots](ETDGSaveStatus Status) { return Slots.ContainsByPredicate([Status](const FSlot& Slot) { return Slot.Status == Status; }); };

	FFound Found;
	Found.bOtherIsDamaged = HasAny(ETDGSaveStatus::Damaged);
	if (Newest != INDEX_NONE)
	{
		Found.Save = Cast<UTDGSaveGame>(UGameplayStatics::LoadGameFromMemory(Slots[Newest].Content));
		Found.Status = Found.Save ? ETDGSaveStatus::Ready : ETDGSaveStatus::Damaged;
	}
	else
	{
		Found.Status = HasAny(ETDGSaveStatus::TooNew) ? ETDGSaveStatus::TooNew : Found.bOtherIsDamaged ? ETDGSaveStatus::Damaged : ETDGSaveStatus::Missing;
	}
	return Found;
}

void TDGSaveFile::Delete(const FString& Name)
{
	for (const FString& SlotName : GetSlots(Name))
	{
		UGameplayStatics::DeleteGameInSlot(SlotName, LocalUser);
	}
}
