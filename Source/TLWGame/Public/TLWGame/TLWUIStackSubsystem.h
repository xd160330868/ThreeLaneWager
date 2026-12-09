#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TLWUIScreen.h"
#include "TLWUIStackSubsystem.generated.h"

class UCanvasPanel;

/** 界面分层：越靠后越上层 */
UENUM(BlueprintType)
enum class ETLWUILayer : uint8
{
	Background UMETA(DisplayName = "背景"),
	Game UMETA(DisplayName = "游戏"),
	HUD UMETA(DisplayName = "HUD"),
	Popup UMETA(DisplayName = "弹层"),
	Modal UMETA(DisplayName = "模态"),
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWUIStackChanged);

/** 一层的栈（UHT 不允许嵌套容器，所以包一层结构体） */
USTRUCT()
struct FTLWUILayerStack
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<UTLWUIScreen>> Screens;
};

/**
 * UI 栈：分层管理弹层界面，负责“谁盖住谁”“弹出后回到谁”“模态层独占输入”。
 * 只做这些事，不认识任何具体界面。
 */
UCLASS()
class TLWGAME_API UTLWUIStackSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** 压入一个屏幕（同层叠在上一个之上）；返回屏幕实例 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	UUserWidget* PushScreen(TSubclassOf<UTLWUIScreen> ScreenClass, ETLWUILayer Layer, FName InScreenId);

	/** 弹出指定屏幕；它下面的屏幕自动恢复 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void PopScreen(UTLWUIScreen* Screen);

	/** 弹出某层最上面的屏幕 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void PopTop(ETLWUILayer Layer);

	/** 清空某层 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void PopLayer(ETLWUILayer Layer);

	/** 清空全部 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void ClearAll();

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	UTLWUIScreen* GetTop(ETLWUILayer Layer) const;

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	UUserWidget* GetTopWidget(ETLWUILayer Layer) const;

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	bool IsLayerOpen(ETLWUILayer Layer) const;

	UPROPERTY(BlueprintAssignable, Category = "TLW|UI")
	FOnTLWUIStackChanged OnStackChanged;

protected:
	/** 懒创建：一个铺满视口的宿主，里面每层一个画布 */
	UCanvasPanel* GetLayerCanvas(ETLWUILayer Layer);
	FTLWUILayerStack& StackFor(ETLWUILayer Layer);
	void EnsureHost();
	void RefreshLayerInput();

private:
	UPROPERTY()
	TObjectPtr<class UTLWUIHostWidget> HostWidget;

	/** 每层一个栈，按下标对应 ETLWUILayer */
	UPROPERTY()
	TArray<FTLWUILayerStack> LayerStacks;
};
