#pragma once

#include "CoreMinimal.h"
#include "TLWSaveLoadArchive.h"
#include "TLWSaveLoadInGameTypes.h"

namespace TLWSaveEntryNames
{
	/** 本轮数据在存档里的 Group */
	inline const TCHAR* const RunGroup = TEXT("Run");

	/** 本轮数据在存档里的 Key */
	inline const TCHAR* const RunKey = TEXT("State");
}

/** 游戏负载 ↔ 通用存档条目 的编解码 */
class TLWSAVELOADINGAME_API FTLW_SLCodec
{
public:
	/** 把负载写进 archive（覆盖同名 Group/Key） */
	static bool Encode(const FTLWSavePayload& Payload, FTLWSaveArchive& InOutArchive);

	/** 从 archive 读回负载；缺条目或内容版本过高都返回 false 并给出原因 */
	static ETLWSaveResult Decode(const FTLWSaveArchive& Archive, FTLWSavePayload& OutPayload);

	/** 只把 FRunSaveData 编成字节 / 从字节解回来（测试与门面共用） */
	static bool SerializeRun(const TLW::FRunSaveData& Run, TArray<uint8>& OutBytes);
	static bool DeserializeRun(const TArray<uint8>& InBytes, TLW::FRunSaveData& OutRun);
};
