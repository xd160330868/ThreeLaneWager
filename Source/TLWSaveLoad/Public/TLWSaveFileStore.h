#pragma once

#include "CoreMinimal.h"
#include "TLWSaveLoadTypes.h"

/**
 * 槽位文件的落盘细节：路径、校验、写 tmp→主档→.bak、读主档失败回退 .bak。
 * 只管字节，不认识存档内容。
 */
class TLWSAVELOAD_API FTLWSaveFileStore
{
public:
	/** 槽名会被直接拼进文件名：不允许空名、路径分隔符、.. 、Windows 非法字符，最长 64 */
	static bool IsSlotNameValid(const FName& SlotName);

	static FString GetSlotDirectory();
	static FString GetSlotFilePath(const FName& SlotName);
	static FString GetSlotBackupPath(const FName& SlotName);

	static bool DoesSlotExist(const FName& SlotName);

	/** 写盘：先写 .tmp，再轮换主档为 .bak，最后把 .tmp 挪成主档 */
	static bool WriteContainer(const FName& SlotName, const TArray<uint8>& Bytes);

	/** 读盘：主档坏了自动回退 .bak；bOutCorrupted 表示两处都读不出来 */
	static bool ReadContainer(const FName& SlotName, TArray<uint8>& OutBytes, bool& bOutCorrupted);

	/** 列出磁盘上已有的槽位名（排序后返回） */
	static TArray<FName> FindSlotNames();

	static bool DeleteSlotFiles(const FName& SlotName);
};
