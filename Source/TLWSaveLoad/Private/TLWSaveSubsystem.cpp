#include "TLWSaveSubsystem.h"

#include "TLWSaveFileStore.h"

void UTLWSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UTLWSaveSubsystem::Deinitialize()
{
	Archives.Reset();
	Super::Deinitialize();
}

bool UTLWSaveSubsystem::IsSlotNameValid(const FName& SlotName)
{
	return FTLWSaveFileStore::IsSlotNameValid(SlotName);
}

ETLWSaveResult UTLWSaveSubsystem::LoadSlotSilently(const FName& SlotName)
{
	if (!IsSlotNameValid(SlotName))
	{
		return ETLWSaveResult::InvalidSlot;
	}

	TArray<uint8> Bytes;
	bool bCorrupted = false;
	if (!FTLWSaveFileStore::ReadContainer(SlotName, Bytes, bCorrupted))
	{
		Archives.Remove(SlotName);
		return bCorrupted ? ETLWSaveResult::Corrupted : ETLWSaveResult::NotFound;
	}

	FTLWSaveArchive Archive;
	const ETLWSaveResult Result = FTLWSaveArchive::DeserializeFromBytes(Bytes, Archive);
	if (Result != ETLWSaveResult::Success)
	{
		Archives.Remove(SlotName);
		return Result;
	}

	// 内容版本比当前高说明是更新版本的游戏写的，不敢按老规则解释
	if (Archive.GameVersion > GameVersion)
	{
		Archives.Remove(SlotName);
		return ETLWSaveResult::GameVersionIncompatible;
	}

	Archives.Add(SlotName, MoveTemp(Archive));
	return ETLWSaveResult::Success;
}

ETLWSaveResult UTLWSaveSubsystem::LoadSlot(const FName& SlotName)
{
	const ETLWSaveResult Result = LoadSlotSilently(SlotName);
	OnSlotTransactionCompleted.Broadcast(SlotName, Result);
	return Result;
}

void UTLWSaveSubsystem::SaveSlot(const FName& SlotName)
{
	FTLWSaveArchive* Archive = Archives.Find(SlotName);
	if (Archive == nullptr)
	{
		OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::NotFound);
		return;
	}

	Archive->GameVersion = GameVersion;
	Archive->SavedAtUtc = FDateTime::UtcNow();

	TArray<uint8> Bytes;
	if (!Archive->SerializeToBytes(Bytes))
	{
		OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::SerializeFailed);
		return;
	}

	if (!FTLWSaveFileStore::WriteContainer(SlotName, Bytes))
	{
		OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::IoError);
		return;
	}

	OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::Success);
	OnSlotListChanged.Broadcast(SlotName);
}

bool UTLWSaveSubsystem::UnloadSlot(const FName& SlotName, bool bSaveFirst)
{
	if (!Archives.Contains(SlotName))
	{
		return false;
	}
	if (bSaveFirst)
	{
		SaveSlot(SlotName);
	}
	Archives.Remove(SlotName);
	return true;
}

ETLWSaveResult UTLWSaveSubsystem::DeleteSlot(const FName& SlotName)
{
	if (!IsSlotNameValid(SlotName))
	{
		return ETLWSaveResult::InvalidSlot;
	}
	Archives.Remove(SlotName);
	if (!FTLWSaveFileStore::DeleteSlotFiles(SlotName))
	{
		OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::NotFound);
		return ETLWSaveResult::NotFound;
	}
	OnSlotTransactionCompleted.Broadcast(SlotName, ETLWSaveResult::Success);
	OnSlotListChanged.Broadcast(SlotName);
	return ETLWSaveResult::Success;
}

bool UTLWSaveSubsystem::HasSlot(const FName& SlotName) const
{
	return Archives.Contains(SlotName) || FTLWSaveFileStore::DoesSlotExist(SlotName);
}

FTLWSaveSlotSummary UTLWSaveSubsystem::GetSlotSummary(const FName& SlotName) const
{
	FTLWSaveSlotSummary Summary;
	Summary.SlotName = SlotName;

	if (const FTLWSaveArchive* Archive = Archives.Find(SlotName))
	{
		Summary.bHasSave = true;
		Summary.SavedAtUtc = Archive->SavedAtUtc;
		Summary.GameVersion = Archive->GameVersion;
		Summary.NumEntries = Archive->NumEntries();
		Summary.bIsCompatible = Archive->GameVersion <= GameVersion;
		if (!Summary.bIsCompatible)
		{
			Summary.CompatibilityMessage = TEXT("存档来自更新的版本");
		}
		return Summary;
	}

	TArray<uint8> Bytes;
	bool bCorrupted = false;
	if (!FTLWSaveFileStore::ReadContainer(SlotName, Bytes, bCorrupted))
	{
		Summary.bIsCorrupted = bCorrupted;
		return Summary;
	}

	FTLWSaveArchive Archive;
	const ETLWSaveResult Result = FTLWSaveArchive::DeserializeFromBytes(Bytes, Archive);
	if (Result != ETLWSaveResult::Success)
	{
		Summary.bIsCorrupted = (Result == ETLWSaveResult::Corrupted);
		Summary.bIsCompatible = false;
		Summary.CompatibilityMessage = (Result == ETLWSaveResult::ContainerVersionUnsupported)
			? TEXT("存档容器版本过高")
			: TEXT("存档损坏");
		return Summary;
	}

	Summary.bHasSave = true;
	Summary.SavedAtUtc = Archive.SavedAtUtc;
	Summary.GameVersion = Archive.GameVersion;
	Summary.NumEntries = Archive.NumEntries();
	Summary.bIsCompatible = Archive.GameVersion <= GameVersion;
	return Summary;
}

TArray<FName> UTLWSaveSubsystem::GetSlotNames() const
{
	TArray<FName> Names = FTLWSaveFileStore::FindSlotNames();
	for (const TPair<FName, FTLWSaveArchive>& Pair : Archives)
	{
		Names.AddUnique(Pair.Key);
	}
	Names.Sort(FNameLexicalLess());
	return Names;
}

FTLWSaveArchive& UTLWSaveSubsystem::GetOrCreateArchive(const FName& SlotName)
{
	if (FTLWSaveArchive* Existing = Archives.Find(SlotName))
	{
		return *Existing;
	}
	FTLWSaveArchive Archive;
	Archive.GameVersion = GameVersion;
	Archive.SavedAtUtc = FDateTime::UtcNow();
	return Archives.Add(SlotName, MoveTemp(Archive));
}

const FTLWSaveArchive* UTLWSaveSubsystem::GetArchive(const FName& SlotName) const
{
	return Archives.Find(SlotName);
}
