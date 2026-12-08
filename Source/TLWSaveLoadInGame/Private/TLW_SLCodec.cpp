#include "TLW_SLCodec.h"

#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

bool FTLW_SLCodec::SerializeRun(const TLW::FRunSaveData& Run, TArray<uint8>& OutBytes)
{
	OutBytes.Reset();
	TLW::FRunSaveData Copy = Run;
	FMemoryWriter Writer(OutBytes, true);
	return Copy.Serialize(Writer) && !Writer.GetError();
}

bool FTLW_SLCodec::DeserializeRun(const TArray<uint8>& InBytes, TLW::FRunSaveData& OutRun)
{
	if (InBytes.Num() == 0)
	{
		return false;
	}
	FMemoryReader Reader(InBytes, true);
	return OutRun.Serialize(Reader) && !Reader.GetError();
}

bool FTLW_SLCodec::Encode(const FTLWSavePayload& Payload, FTLWSaveArchive& InOutArchive)
{
	TArray<uint8> Header;
	{
		FMemoryWriter Writer(Header, true);
		int32 Version = Payload.ContentVersion;
		uint8 bHasRun = Payload.bHasRun ? 1 : 0;
		Writer << Version;
		Writer << bHasRun;
		TArray<uint8> RunBytes = Payload.RunBytes;
		Writer << RunBytes;
	}

	if (Header.Num() == 0)
	{
		return false;
	}

	InOutArchive.SetEntry(FName(TLWSaveEntryNames::RunGroup), FName(TLWSaveEntryNames::RunKey), Header, ETLWSaveFormat::Binary);
	return true;
}

ETLWSaveResult FTLW_SLCodec::Decode(const FTLWSaveArchive& Archive, FTLWSavePayload& OutPayload)
{
	const FTLWSaveEntry* Entry = Archive.FindEntry(FName(TLWSaveEntryNames::RunGroup), FName(TLWSaveEntryNames::RunKey));
	if (Entry == nullptr || Entry->Bytes.Num() == 0)
	{
		return ETLWSaveResult::NotFound;
	}

	FMemoryReader Reader(Entry->Bytes, true);
	int32 Version = 0;
	uint8 bHasRun = 0;
	TArray<uint8> RunBytes;
	Reader << Version;
	Reader << bHasRun;
	Reader << RunBytes;
	if (Reader.GetError())
	{
		return ETLWSaveResult::Corrupted;
	}

	OutPayload.ContentVersion = Version;
	OutPayload.bHasRun = bHasRun != 0;
	OutPayload.RunBytes = MoveTemp(RunBytes);
	return ETLWSaveResult::Success;
}
