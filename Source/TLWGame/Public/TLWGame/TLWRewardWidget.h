#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWPileScreenWidget.h"
#include "TLWGame/TLWUIScreen.h"
#include "TLWRewardWidget.generated.h"

class UButton;
class UTextBlock;
class UScrollBox;
class UHorizontalBox;

/** 一级奖励界面上的一条奖励（=一个按钮） */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWRewardItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward") FText Label;
	UPROPERTY(BlueprintReadOnly, Category = "Reward") int32 ItemIndex = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Reward") bool bUsed = false;
};

/** 一级奖励界面内容：条目由对手数据决定，界面按条目生成按钮 */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWRewardView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward") FText Title;
	UPROPERTY(BlueprintReadOnly, Category = "Reward") TArray<FTLWRewardItem> Items;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTLWRewardItemChosen, int32, ItemIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWRewardContinue);

/** 一条奖励按钮的点击代理 */
UCLASS()
class TLWGAME_API UTLWRewardItemEntry : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 ItemIndex = 0;
	UPROPERTY() TWeakObjectPtr<class UTLWRewardWidget> Owner;

	UFUNCTION()
	void HandleClicked();
};

/**
 * 战后奖励一级界面（WBP_Reward 的父类）：
 * 按钮数量与种类由对手数据的奖励配置决定，代码不再写死「两张卡 + 一次删牌」。
 */
UCLASS()
class TLWGAME_API UTLWRewardWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWRewardItemChosen OnItemChosen;
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWRewardContinue OnContinueRequested;

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void ShowReward(const FTLWRewardView& View);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION() void HandleContinueClicked();

	/** WBP 里建好的标题与滚动框（奖励按钮由代码塞进 RewardBox） */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UTextBlock> RewardText;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UScrollBox> RewardBox;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> ContinueButton;

private:
	void EnsureLayout();
	FTLWRewardView CachedView;
	/** RewardBox 里承载按钮的一列（ScrollBox 本身不能设子项间距） */
	UPROPERTY() TObjectPtr<class UVerticalBox> ItemColumn;
	UPROPERTY() TArray<TObjectPtr<UTLWRewardItemEntry>> ItemEntries;
	bool bLayoutBuilt = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTLWSelectRewardChosen, int32, ChoiceIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWSelectRewardBack);

/** 三选一一格卡牌的点击代理 */
UCLASS()
class TLWGAME_API UTLWSelectRewardEntry : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 ChoiceIndex = 0;
	UPROPERTY() TWeakObjectPtr<class UTLWSelectRewardWidget> Owner;

	UFUNCTION()
	void HandleClicked(class UTLWCardWidget* Card);
};

/** 二级界面（WBP_SelectReward 的父类）：一排卡，点一张即选中 */
UCLASS()
class TLWGAME_API UTLWSelectRewardWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWSelectRewardChosen OnCardChosen;
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWSelectRewardBack OnBackRequested;

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void ShowCards(const FText& InTitle, const TArray<FTLWPileCardView>& Cards);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION() void HandleBackClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UHorizontalBox> CardRow;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UHorizontalBox> RewardSelectBox;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> BackButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> DenyButton;

private:
	void EnsureLayout();
	TSubclassOf<class UTLWCardWidget> ResolveCardClass();

	UPROPERTY() TArray<TObjectPtr<UTLWSelectRewardEntry>> CardEntries;
	UPROPERTY() TSubclassOf<class UTLWCardWidget> CardWidgetClass;
	bool bLayoutBuilt = false;
};
