#include "TLWSaveFileStore.h"

#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
	const TCHAR* const SaveExtension = TEXT(".sav");
	const TCHAR* const BackupExtension = TEXT(".bak");
	const TCHAR* const TempExtension = TEXT(".tmp");
}

bool FTLWSaveFileStore::IsSlotNameValid(const FName& SlotName)
{
	const FString Name = SlotName.ToString();
	if (Name.IsEmpty() || Name.Len() > 64)
	{
		return false;
	}
	if (Name.Contains(TEXT("/")) || Name.Contains(TEXT("\\")) || Name.Contains(TEXT("..")))
	{
		return false;
	}
	for (const TCHAR Character : Name)
	{
		if (Character < 0x20 || FString(TEXT("<>:\"|?*")).Contains(FString::Chr(Character)))
		{
			return false;
		}
	}
	return true;
}

FString FTLWSaveFileStore::GetSlotDirectory()
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), TEXT("TLW"));
}

FString FTLWSaveFileStore::GetSlotFilePath(const FName& SlotName)
{
	return FPaths::Combine(GetSlotDirectory(), SlotName.ToString() + SaveExtension);
}

FString FTLWSaveFileStore::GetSlotBackupPath(const FName& SlotName)
{
	return FPaths::Combine(GetSlotDirectory(), SlotName.ToString() + BackupExtension);
}

bool FTLWSaveFileStore::DoesSlotExist(const FName& SlotName)
{
	return IsSlotNameValid(SlotName) && IFileManager::Get().FileExists(*GetSlotFilePath(SlotName));
}

bool FTLWSaveFileStore::WriteContainer(const FName& SlotName, const TArray<uint8>& Bytes)
{
	if (!IsSlotNameValid(SlotName) || Bytes.Num() == 0)
	{
		return false;
	}

	IFileManager& FileManager = IFileManager::Get();
	if (!FileManager.DirectoryExists(*GetSlotDirectory()))
	{
		FileManager.MakeDirectory(*GetSlotDirectory(), true);
	}

	const FString FilePath = GetSlotFilePath(SlotName);
	const FString BackupPath = GetSlotBackupPath(SlotName);
	const FString TempPath = FilePath + TempExtension;

	// 先写临时文件
	if (FArchive* Writer = FileManager.CreateFileWriter(*TempPath))
	{
		Writer->Serialize(const_cast<uint8*>(Bytes.GetData()), Bytes.Num());
		const bool bOk = Writer->Close();
		if (!bOk)
		{
			FileManager.Delete(*TempPath, false, true, true);
			return false;
		}
	}
	else
	{
		return false;
	}

	// 轮换：主档 → 备份（失败不致命，继续覆盖主档）
	if (FileManager.FileExists(*FilePath))
	{
		FileManager.Move(*BackupPath, *FilePath, true, true, false, true);
	}

	return FileManager.Move(*FilePath, *TempPath, true, true, false, true);
}

bool FTLWSaveFileStore::ReadContainer(const FName& SlotName, TArray<uint8>& OutBytes, bool& bOutCorrupted)
{
	bOutCorrupted = false;
	OutBytes.Reset();

	if (!IsSlotNameValid(SlotName))
	{
		bOutCorrupted = true;
		return false;
	}

	IFileManager& FileManager = IFileManager::Get();
	const FString FilePath = GetSlotFilePath(SlotName);
	const FString BackupPath = GetSlotBackupPath(SlotName);

	auto ReadAll = [](const FString& Path, TArray<uint8>& OutResult) -> bool
	{
		IFileManager& Manager = IFileManager::Get();
		if (!Manager.FileExists(*Path))
		{
			return false;
		}
		if (FArchive* Reader = Manager.CreateFileReader(*Path))
		{
			OutResult.SetNumUninitialized(Reader->TotalSize());
			Reader->Serialize(OutResult.GetData(), OutResult.Num());
			const bool bError = Reader->GetError();
			Reader->Close();
			return !bError && OutResult.Num() > 0;
		}
		return false;
	};

	if (ReadAll(FilePath, OutBytes))
	{
		return true;
	}

	if (ReadAll(BackupPath, OutBytes))
	{
		return true;
	}

	bOutCorrupted = true;
	return false;
}

TArray<FName> FTLWSaveFileStore::FindSlotNames()
{
	TArray<FName> Names;
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(GetSlotDirectory() / (TEXT("*") + FString(SaveExtension))), true, false);
	for (const FString& File : Files)
	{
		Names.Add(FName(*FPaths::GetBaseFilename(File)));
	}
	Names.Sort(FNameLexicalLess());
	return Names;
}

bool FTLWSaveFileStore::DeleteSlotFiles(const FName& SlotName)
{
	if (!IsSlotNameValid(SlotName))
	{
		return false;
	}
	IFileManager& FileManager = IFileManager::Get();
	const bool bMain = FileManager.Delete(*GetSlotFilePath(SlotName), true, true, true);
	FileManager.Delete(*GetSlotBackupPath(SlotName), true, true, true);
	return bMain;
}
