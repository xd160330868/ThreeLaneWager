#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"
#include "TLWSaveLoadTypes.h"

/** 磁盘容器的身份信息：只有字节布局变了才动 Current；玩法内容变化改 GameVersion */
namespace TLWSaveFormat
{
	/** 四字符码 'TLWS'，挡住"这不是本模块写的文件" */
	inline constexpr uint32 Magic = 0x53574C54u;

	/** 字节布局版本 */
	inline constexpr uint32 Current = 1u;
}

/**
 * 一个存档槽在内存中的完整镜像。
 * 有意写成普通 C++ struct：可按值放进 TMap、可廉价拷贝，也能交给工作线程写盘。
 * 它不认识槽位、文件、游戏，只认识字节。
 */
struct TLWSAVELOAD_API FTLWSaveArchive
{
	/** 内容版本，由业务代码维护，本模块不解释它的含义 */
	int32 GameVersion = 1;

	/** 从磁盘读到的字节布局版本 */
	uint32 ContainerVersion = TLWSaveFormat::Current;

	FDateTime SavedAtUtc;

	TArray<FTLWSaveEntry> Entries;

	int32 NumEntries() const { return Entries.Num(); }

	const FTLWSaveEntry* FindEntry(FName Group, FName Key) const;
	FTLWSaveEntry* FindEntry(FName Group, FName Key);

	/** 写一条记录（同 Group+Key 覆盖）；Format 默认二进制 */
	void SetEntry(FName Group, FName Key, const TArray<uint8>& InBytes, ETLWSaveFormat InFormat = ETLWSaveFormat::Binary);

	/** 读一条记录；找不到返回 false */
	bool GetEntryBytes(FName Group, FName Key, TArray<uint8>& OutBytes) const;

	bool RemoveEntry(FName Group, FName Key);

	/** 序列化到字节流（含 magic / 容器版本 / 负载 CRC / 负载长度） */
	bool SerializeToBytes(TArray<uint8>& OutBytes) const;

	/** 从字节流解析；失败时返回对应错误码 */
	static ETLWSaveResult DeserializeFromBytes(const TArray<uint8>& InBytes, FTLWSaveArchive& OutArchive);
};
