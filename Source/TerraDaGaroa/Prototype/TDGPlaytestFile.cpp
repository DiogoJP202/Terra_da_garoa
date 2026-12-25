// Terra da Garoa

#include "Prototype/TDGPlaytestFile.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TerraDaGaroa.h"

FString TDGPlaytestFile::GetBuildLabel()
{
	FString Label;
	return FFileHelper::LoadFileToString(Label, *(FPaths::ProjectDir() / TEXT("versao.txt"))) ? Label.TrimStartAndEnd() : TEXT("editor");
}

const FString& TDGPlaytestFile::GetSession()
{
	static const FString Session = FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
	return Session;
}

void TDGPlaytestFile::Append(const FString& File, const TCHAR* Header, const FString& Lines)
{
	// O Excel só mostra os acentos se o arquivo começar com a marca de UTF-8. No meio dele, ela seria lixo.
	const bool bNew = !IFileManager::Get().FileExists(*File);
	const FFileHelper::EEncodingOptions Encoding = bNew ? FFileHelper::EEncodingOptions::ForceUTF8 : FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
	const FString Text = bNew ? FString(Header) + TEXT("\n") + Lines : Lines;
	if (!FFileHelper::SaveStringToFile(Text, *File, Encoding, &IFileManager::Get(), FILEWRITE_Append))
	{
		UE_LOG(LogTDG, Error, TEXT("Não foi possível gravar o playtest em %s. O arquivo está aberto em outro programa?"), *File);
	}
}
