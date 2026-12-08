#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"

#include "TLWSaveLoadTypes.generated.h"

/**
 * 存档操作的返回码。
 * 任何路径都不静默失败：调用方拿到的要么是数据，要么是明确的失败原因。
 */
UENUM(BlueprintType)
enum class ETLWSaveResult : uint8
{
	Success                     UMETA(DisplayName = "成功"),
	NotFound                    UMETA(DisplayName = "找不到存档"),
	Corrupted                   UMETA(DisplayName = "文件已损坏"),
	ContainerVersionUnsupported UMETA(DisplayName = "容器版本不支持"),
	GameVersionIncompatible     UMETA(DisplayName = "内容版本不兼容"),
	Busy                        UMETA(DisplayName = "正在读写中"),
	InvalidSlot                 UMETA(DisplayName = "槽位名非法"),
	SerializeFailed             UMETA(DisplayName = "序列化失败"),
	IoError                     UMETA(DisplayName = "磁盘读写失败"),
};

/** 单条记录的编码方式 */
UENUM(BlueprintType)
enum class ETLWSaveFormat : uint8
{
	/** 紧凑，读取时要求属性类型一致（由 TypeHash 把关） */
	Binary UMETA(DisplayName = "二进制"),
	/** 人类可读；结构体加字段后仍能读回旧档 */
	Text   UMETA(DisplayName = "文本"),
};

/**
 * 一条存储记录：Group 是参与者/子系统，Key 是它内部的字段名。
 * 存档模块只认「一段不透明字节」，不认识任何业务类型。
 */
USTRUCT()
struct TLWSAVELOAD_API FTLWSaveEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FName Group;

	UPROPERTY()
	FName Key;

	UPROPERTY()
	ETLWSaveFormat Format = ETLWSaveFormat::Binary;

	UPROPERTY()
	uint32 TypeHash = 0;

	UPROPERTY()
	TArray<uint8> Bytes;
};

/** 槽位摘要：界面显示用，不需要反序列化任何负载 */
USTRUCT(BlueprintType)
struct TLWSAVELOAD_API FTLWSaveSlotSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	FName SlotName;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	bool bHasSave = false;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	bool bIsCorrupted = false;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	bool bIsCompatible = true;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	FString CompatibilityMessage;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	FDateTime SavedAtUtc;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	int32 GameVersion = 0;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	int32 NumEntries = 0;
};
