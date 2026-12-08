#include "TLWSaveLoadArchive.h"

#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

const FTLWSaveEntry* FTLWSaveArchive::FindEntry(FName Group, FName Key) const
{
	return Entries.FindByPredicate([Group, Key](const FTLWSaveEntry& Entry)
	{
		return Entry.Group == Group && Entry.Key == Key;
	});
}

FTLWSaveEntry* FTLWSaveArchive::FindEntry(FName Group, FName Key)
{
	return Entries.FindByPredicate([Group, Key](const FTLWSaveEntry& Entry)
	{
		return Entry.Group == Group && Entry.Key == Key;
	});
}

void FTLWSaveArchive::SetEntry(FName Group, FName Key, const TArray<uint8>& InBytes, ETLWSaveFormat InFormat)
{
	if (FTLWSaveEntry* Existing = FindEntry(Group, Key))
	{
		Existing->Format = InFormat;
		Existing->Bytes = InBytes;
		return;
	}

	FTLWSaveEntry Entry;
	Entry.Group = Group;
	Entry.Key = Key;
	Entry.Format = InFormat;
	Entry.Bytes = InBytes;
	Entries.Add(MoveTemp(Entry));
}

bool FTLWSaveArchive::GetEntryBytes(FName Group, FName Key, TArray<uint8>& OutBytes) const
{
	const FTLWSaveEntry* Entry = FindEntry(Group, Key);
	if (Entry == nullptr)
	{
		return false;
	}
	OutBytes = Entry->Bytes;
	return true;
}

bool FTLWSaveArchive::RemoveEntry(FName Group, FName Key)
{
	const int32 Index = Entries.IndexOfByPredicate([Group, Key](const FTLWSaveEntry& Entry)
	{
		return Entry.Group == Group && Entry.Key == Key;
	});
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Entries.RemoveAt(Index);
	return true;
}

bool FTLWSaveArchive::SerializeToBytes(TArray<uint8>& OutBytes) const
{
	// 负载 = 内容版本 + 保存时间 + 记录表
	TArray<uint8> Payload;
	{
		FMemoryWriter Writer(Payload, true);
		int32 Version = GameVersion;
		int64 SavedTicks = SavedAtUtc.GetTicks();
		Writer << Version;
		Writer << SavedTicks;

		int32 Count = Entries.Num();
		Writer << Count;
		for (const FTLWSaveEntry& Entry : Entries)
		{
			FString Group = Entry.Group.ToString();
			FString Key = Entry.Key.ToString();
			uint8 FormatValue = static_cast<uint8>(Entry.Format);
			uint32 Hash = Entry.TypeHash;
			TArray<uint8> Bytes = Entry.Bytes;
			Writer << Group;
			Writer << Key;
			Writer << FormatValue;
			Writer << Hash;
			Writer << Bytes;
		}
	}

	OutBytes.Reset();
	{
		FMemoryWriter Writer(OutBytes, true);
		uint32 Magic = TLWSaveFormat::Magic;
		uint32 WrittenContainerVersion = TLWSaveFormat::Current;
		uint32 PayloadCrc = FCrc::MemCrc32(Payload.GetData(), Payload.Num());
		int32 PayloadSize = Payload.Num();
		Writer << Magic;
		Writer << WrittenContainerVersion;
		Writer << PayloadCrc;
		Writer << PayloadSize;
		Writer.Serialize(Payload.GetData(), Payload.Num());
	}

	return OutBytes.Num() > 0;
}

ETLWSaveResult FTLWSaveArchive::DeserializeFromBytes(const TArray<uint8>& InBytes, FTLWSaveArchive& OutArchive)
{
	FMemoryReader HeaderReader(InBytes, true);

	uint32 Magic = 0;
	uint32 FileContainerVersion = 0;
	uint32 PayloadCrc = 0;
	int32 PayloadSize = 0;
	HeaderReader << Magic;
	HeaderReader << FileContainerVersion;
	HeaderReader << PayloadCrc;
	HeaderReader << PayloadSize;

	if (Magic != TLWSaveFormat::Magic)
	{
		return ETLWSaveResult::Corrupted;
	}
	if (FileContainerVersion > TLWSaveFormat::Current)
	{
		return ETLWSaveResult::ContainerVersionUnsupported;
	}

	// 头部固定 16 字节：magic(4) + 容器版本(4) + 负载CRC(4) + 负载长度(4)
	const int32 HeaderSize = 16;
	if (PayloadSize <= 0 || HeaderSize + PayloadSize != InBytes.Num())
	{
		return ETLWSaveResult::Corrupted;
	}

	TArray<uint8> Payload;
	Payload.SetNumUninitialized(PayloadSize);
	HeaderReader.Serialize(Payload.GetData(), PayloadSize);
	if (HeaderReader.GetError())
	{
		return ETLWSaveResult::Corrupted;
	}

	if (FCrc::MemCrc32(Payload.GetData(), Payload.Num()) != PayloadCrc)
	{
		return ETLWSaveResult::Corrupted;
	}

	FTLWSaveArchive Archive;
	Archive.ContainerVersion = FileContainerVersion;
	{
		FMemoryReader Reader(Payload, true);
		int32 Version = 0;
		int64 SavedTicks = 0;
		int32 Count = 0;
		Reader << Version;
		Reader << SavedTicks;
		Reader << Count;
		if (Reader.GetError() || Count < 0 || Count > 100000)
		{
			return ETLWSaveResult::Corrupted;
		}

		Archive.GameVersion = Version;
		Archive.SavedAtUtc = FDateTime(SavedTicks);
		Archive.Entries.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FTLWSaveEntry Entry;
			FString Group;
			FString Key;
			uint8 FormatValue = 0;
			uint32 Hash = 0;
			TArray<uint8> Bytes;
			Reader << Group;
			Reader << Key;
			Reader << FormatValue;
			Reader << Hash;
			Reader << Bytes;
			if (Reader.GetError())
			{
				return ETLWSaveResult::Corrupted;
			}
			Entry.Group = FName(Group);
			Entry.Key = FName(Key);
			Entry.Format = static_cast<ETLWSaveFormat>(FormatValue);
			Entry.TypeHash = Hash;
			Entry.Bytes = MoveTemp(Bytes);
			Archive.Entries.Add(MoveTemp(Entry));
		}
	}

	OutArchive = MoveTemp(Archive);
	return ETLWSaveResult::Success;
}
