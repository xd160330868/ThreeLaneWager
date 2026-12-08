#pragma once

#include "CoreMinimal.h"
#include "TLWSaveLoadParticipant.generated.h"

namespace TLWSaveParticipant
{
	/** 参与者数据在存档里的固定 Key：一个参与者对应一条记录 */
	inline const TCHAR* const StateKey = TEXT("State");
}

/** 一个参与者的捕获结果：id + 它自己序列化出来的字节 */
USTRUCT(BlueprintType)
struct TLWSAVELOAD_API FTLWSaveParticipantData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	FName ParticipantId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "TLW|Save")
	TArray<uint8> Data;
};

/**
 * 希望参与存档的系统实现这个接口。
 * 模块只认「一个 id + 一段不透明字节」，版本兼容由参与者自己负责。
 */
class TLWSAVELOAD_API ITLWSaveParticipant
{
public:
	virtual ~ITLWSaveParticipant() = default;

	/** 存档里的 Group 名 */
	virtual FName GetParticipantId() const = 0;

	/** 把当前状态写成字节；返回 false 表示这次没准备好 */
	virtual bool CaptureState(TArray<uint8>& OutBytes) = 0;

	/** 用存档里的字节恢复状态；返回 false 表示数据不可用 */
	virtual bool ApplyState(const TArray<uint8>& InBytes) = 0;
};
