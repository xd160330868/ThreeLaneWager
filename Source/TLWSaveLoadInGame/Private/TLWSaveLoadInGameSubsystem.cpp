#include "TLWSaveLoadInGameSubsystem.h"

#include "Engine/GameInstance.h"
#include "TLW_SLCodec.h"
#include "TLWSaveSubsystem.h"

const FName UTLWSaveLoadInGameSubsystem::MainSlotName(TEXT("TLW_Main"));

void UTLWSaveLoadInGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UTLWSaveSubsystem>();
}

void UTLWSaveLoadInGameSubsystem::Deinitialize()
{
	Source = nullptr;
	CachedSaveSubsystem.Reset();
	Super::Deinitialize();
}

UTLWSaveSubsystem* UTLWSaveLoadInGameSubsystem::GetSaveSubsystem() const
{
	if (CachedSaveSubsystem.IsValid())
	{
		return CachedSaveSubsystem.Get();
	}
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance != nullptr ? GameInstance->GetSubsystem<UTLWSaveSubsystem>() : nullptr;
}

void UTLWSaveLoadInGameSubsystem::RegisterSource(ITLWSaveGameSource* InSource)
{
	Source = InSource;
}

void UTLWSaveLoadInGameSubsystem::UnregisterSource(ITLWSaveGameSource* InSource)
{
	if (Source == InSource)
	{
		Source = nullptr;
	}
}

bool UTLWSaveLoadInGameSubsystem::SaveNow()
{
	UTLWSaveSubsystem* SaveSubsystem = GetSaveSubsystem();
	if (SaveSubsystem == nullptr || Source == nullptr)
	{
		OnSaveCompleted.Broadcast(ETLWSaveResult::SerializeFailed);
		return false;
	}

	FTLWSavePayload Payload;
	if (!Source->CaptureSavePayload(Payload))
	{
		OnSaveCompleted.Broadcast(ETLWSaveResult::SerializeFailed);
		return false;
	}

	FTLWSaveArchive& Archive = SaveSubsystem->GetOrCreateArchive(MainSlotName);
	Archive.Entries.Reset();
	if (!FTLW_SLCodec::Encode(Payload, Archive))
	{
		OnSaveCompleted.Broadcast(ETLWSaveResult::SerializeFailed);
		return false;
	}

	// 同步写盘：单槽位、文件只有几百字节，卡帧可以忽略；这样存档时机是确定的
	TArray<uint8> Bytes;
	if (!Archive.SerializeToBytes(Bytes))
	{
		OnSaveCompleted.Broadcast(ETLWSaveResult::SerializeFailed);
		return false;
	}

	Archive.GameVersion = SaveSubsystem->GetGameVersion();
	Archive.SavedAtUtc = FDateTime::UtcNow();
	SaveSubsystem->SaveSlot(MainSlotName);
	OnSaveCompleted.Broadcast(ETLWSaveResult::Success);
	return true;
}

ETLWSaveResult UTLWSaveLoadInGameSubsystem::LoadNow()
{
	UTLWSaveSubsystem* SaveSubsystem = GetSaveSubsystem();
	if (SaveSubsystem == nullptr)
	{
		OnLoadCompleted.Broadcast(ETLWSaveResult::IoError);
		return ETLWSaveResult::IoError;
	}

	const ETLWSaveResult LoadResult = SaveSubsystem->LoadSlotSilently(MainSlotName);
	if (LoadResult != ETLWSaveResult::Success)
	{
		OnLoadCompleted.Broadcast(LoadResult);
		return LoadResult;
	}

	const FTLWSaveArchive* Archive = SaveSubsystem->GetArchive(MainSlotName);
	FTLWSavePayload Payload;
	const ETLWSaveResult DecodeResult = (Archive != nullptr)
		? FTLW_SLCodec::Decode(*Archive, Payload)
		: ETLWSaveResult::NotFound;
	if (DecodeResult != ETLWSaveResult::Success)
	{
		OnLoadCompleted.Broadcast(DecodeResult);
		return DecodeResult;
	}

	if (Source == nullptr || !Source->ApplySavePayload(Payload))
	{
		OnLoadCompleted.Broadcast(ETLWSaveResult::SerializeFailed);
		return ETLWSaveResult::SerializeFailed;
	}

	OnLoadCompleted.Broadcast(ETLWSaveResult::Success);
	return ETLWSaveResult::Success;
}

bool UTLWSaveLoadInGameSubsystem::HasSave() const
{
	const UTLWSaveSubsystem* SaveSubsystem = GetSaveSubsystem();
	return SaveSubsystem != nullptr && SaveSubsystem->HasSlot(MainSlotName);
}

void UTLWSaveLoadInGameSubsystem::DeleteSave()
{
	if (UTLWSaveSubsystem* SaveSubsystem = GetSaveSubsystem())
	{
		SaveSubsystem->DeleteSlot(MainSlotName);
	}
}

FTLWSaveSlotSummary UTLWSaveLoadInGameSubsystem::GetSlotSummary() const
{
	const UTLWSaveSubsystem* SaveSubsystem = GetSaveSubsystem();
	return SaveSubsystem != nullptr ? SaveSubsystem->GetSlotSummary(MainSlotName) : FTLWSaveSlotSummary();
}
