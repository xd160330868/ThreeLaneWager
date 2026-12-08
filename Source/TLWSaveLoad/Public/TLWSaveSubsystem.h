#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TLWSaveLoadArchive.h"
#include "TLWSaveLoadTypes.h"
#include "TLWSaveSubsystem.generated.h"

/** 一次存档/读档事务结束（无论成败都会触发） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTLWOnSlotTransactionCompleted, FName, SlotName, ETLWSaveResult, Result);

/** 槽位列表变化（写入完成/删除），用来驱动界面刷新 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTLWOnSlotListChanged, FName, SlotName);

/**
 * 存档子系统：只管「槽位 → 内存 archive → 磁盘文件」这条链路。
 * 它不认识任何业务类型（牌组、场次、灯一律不认识），也不决定什么时候存档。
 *
 * 所有公开函数必须在游戏线程调用。
 */
UCLASS()
class TLWSAVELOAD_API UTLWSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 槽名会被拼进文件名：不许空、路径分隔符、.. 、Windows 非法字符，最长 64 */
	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	static bool IsSlotNameValid(const FName& SlotName);

	/** 把磁盘上的槽读进内存并广播；读不出来时广播对应错误码 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	ETLWSaveResult LoadSlot(const FName& SlotName);

	/** 只读进内存、不广播（保存流程合并已有内容时用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	ETLWSaveResult LoadSlotSilently(const FName& SlotName);

	/** 把内存里的槽写盘（没有内存镜像时什么都不做）；写盘为同步，单槽位文件很小 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	void SaveSlot(const FName& SlotName);

	/** 卸载内存镜像；bSaveFirst 为真时先写盘 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	bool UnloadSlot(const FName& SlotName, bool bSaveFirst);

	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	ETLWSaveResult DeleteSlot(const FName& SlotName);

	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	bool HasSlot(const FName& SlotName) const;

	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	FTLWSaveSlotSummary GetSlotSummary(const FName& SlotName) const;

	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	TArray<FName> GetSlotNames() const;

	/** 取内存镜像（没有就建一个空的） */
	FTLWSaveArchive& GetOrCreateArchive(const FName& SlotName);
	const FTLWSaveArchive* GetArchive(const FName& SlotName) const;

	/** 内容版本：比存档里的高表示存档来自旧版本，可以迁移 */
	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	int32 GetGameVersion() const { return GameVersion; }

	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	void SetGameVersion(int32 InGameVersion) { GameVersion = InGameVersion; }

	UPROPERTY(BlueprintAssignable, Category = "TLW|Save")
	FTLWOnSlotTransactionCompleted OnSlotTransactionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Save")
	FTLWOnSlotListChanged OnSlotListChanged;

private:
	/** 内容版本：本模块不解释它的含义，只用来判断兼容性 */
	UPROPERTY()
	int32 GameVersion = 1;

	/** 内存镜像：槽名 → archive */
	TMap<FName, FTLWSaveArchive> Archives;
};
