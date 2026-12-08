#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TLWSaveLoadTypes.h"
#include "TLWSaveLoadInGameTypes.h"
#include "TLWSaveLoadInGameSubsystem.generated.h"

class UTLWSaveSubsystem;

/**
 * 谁是"游戏状态"的提供者：由 GameMode 实现并注册进来。
 * 存档门面因此不需要认识 GameMode / 界面 / 规则层。
 */
class TLWSAVELOADINGAME_API ITLWSaveGameSource
{
public:
	virtual ~ITLWSaveGameSource() = default;

	/** 抓取当前要存的数据；返回 false 表示现在不该存 */
	virtual bool CaptureSavePayload(FTLWSavePayload& OutPayload) = 0;

	/** 用存档数据恢复游戏；返回 false 表示数据不可用 */
	virtual bool ApplySavePayload(const FTLWSavePayload& InPayload) = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTLWOnSaveCompleted, ETLWSaveResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTLWOnLoadCompleted, ETLWSaveResult, Result);

/**
 * 游戏存档门面：只有一个槽位、只做自动存档、不接缩略图。
 * 职责三件——把「存档/读档」翻译成通用层的槽位操作、把游戏状态编解码、把结果广播出去。
 */
UCLASS()
class TLWSAVELOADINGAME_API UTLWSaveLoadInGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 唯一槽位名 */
	static const FName MainSlotName;

	/** 注册状态提供者（GameMode 在 BeginPlay 调） */
	void RegisterSource(ITLWSaveGameSource* InSource);
	void UnregisterSource(ITLWSaveGameSource* InSource);

	/** 现在自动存一次（进入战斗 / 击败敌人拿到奖励 / 完成奖励选择时调用） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	bool SaveNow();

	/** 读档并让状态提供者立刻恢复；返回读档结果 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	ETLWSaveResult LoadNow();

	/** 主界面「继续游戏」是否有档可读 */
	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	bool HasSave() const;

	/** 主界面「开始新游戏」：删掉旧档，避免继续游戏读到上一轮 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Save")
	void DeleteSave();

	/** 最近一次读档内容（调试用） */
	UFUNCTION(BlueprintPure, Category = "TLW|Save")
	FTLWSaveSlotSummary GetSlotSummary() const;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Save")
	FTLWOnSaveCompleted OnSaveCompleted;

	UPROPERTY(BlueprintAssignable, Category = "TLW|Save")
	FTLWOnLoadCompleted OnLoadCompleted;

private:
	UTLWSaveSubsystem* GetSaveSubsystem() const;

	TWeakObjectPtr<UTLWSaveSubsystem> CachedSaveSubsystem;
	ITLWSaveGameSource* Source = nullptr;
};
