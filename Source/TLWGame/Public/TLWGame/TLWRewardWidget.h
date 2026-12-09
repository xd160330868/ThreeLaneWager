#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWGame/TLWPileScreenWidget.h"
#include "TLWGame/TLWUIScreen.h"
#include "TLWRewardWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTLWRewardOpenCards, int32, OfferIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWRewardOpenRemove);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTLWRewardContinue);

/** 一级奖励界面要显示的内容（只有必要信息，不再堆卡名） */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWRewardView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward") FText Title;
	/** 两次卡牌奖励是否已用掉 */
	UPROPERTY(BlueprintReadOnly, Category = "Reward") TArray<bool> OfferUsed;
	UPROPERTY(BlueprintReadOnly, Category = "Reward") int32 RemoveRemaining = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Reward") int32 AddRemaining = 0;
};

/**
 * 战后奖励一级界面（WBP_Reward 的父类）：卡牌奖励 ×2 + 删牌 ×1 + 继续。
 * 具体选牌 / 删牌交给二级界面，这里只负责发信号。
 */
UCLASS()
class TLWGAME_API UTLWRewardWidget : public UTLWUIScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWRewardOpenCards OnOpenCards;
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWRewardOpenRemove OnOpenRemove;
	UPROPERTY(BlueprintAssignable, Category = "Reward") FOnTLWRewardContinue OnContinueRequested;

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void ShowReward(const FTLWRewardView& View);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION() void HandleOfferButton0();
	UFUNCTION() void HandleOfferButton1();
	UFUNCTION() void HandleRemoveButton();
	UFUNCTION() void HandleContinueClicked();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UTextBlock> TitleText;
	/** WBP_Reward 里实际用的标题控件名 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UTextBlock> RewardText;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> OfferButton0;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> OfferButton1;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> RemoveButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> ContinueButton;

private:
	void EnsureLayout();
	void RefreshState();
	FTLWRewardView CachedView;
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

/**
 * 二级界面（WBP_SelectReward 的父类）：一排卡（间距大），点一张就选中。
 * WBP 里有 CardRow(HorizontalBox) 就往里放卡；没有就运行时自建。
 */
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
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<class UHorizontalBox> CardRow;
	/** WBP_SelectReward 里实际放卡的那一行 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<class UHorizontalBox> RewardSelectBox;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> BackButton;
	/** WBP_SelectReward 里的返回键名 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Reward") TObjectPtr<UButton> DenyButton;

private:
	void EnsureLayout();
	TSubclassOf<class UTLWCardWidget> ResolveCardClass();

	UPROPERTY() TArray<TObjectPtr<UTLWSelectRewardEntry>> CardEntries;
	UPROPERTY() TSubclassOf<class UTLWCardWidget> CardWidgetClass;
	bool bLayoutBuilt = false;
};
