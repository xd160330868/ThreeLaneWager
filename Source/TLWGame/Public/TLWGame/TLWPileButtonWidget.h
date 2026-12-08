#pragma once

#include "CoreMinimal.h"
#include "TLWGame/TLWActionButtonWidget.h"
#include "TLWGame/TLWUiTypes.h"
#include "TLWPileButtonWidget.generated.h"

class UTextBlock;

/** 抽牌堆 / 弃牌堆按钮：按钮上带剩余张数，点击后由外部打开牌堆界面。 */
UCLASS(Abstract)
class TLWGAME_API UTLWPileButtonWidget : public UTLWActionButtonWidget
{
	GENERATED_BODY()

public:
	/** 这一堆是哪一堆（在 WBP 里设，或代码里设） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|UI")
	ETLWPileKind PileKind = ETLWPileKind::DrawPile;

	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	void SetCount(int32 InCount);

	UFUNCTION(BlueprintPure, Category = "TLW|UI")
	int32 GetCount() const { return Count; }

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "TLW|UI")
	TObjectPtr<UTextBlock> CountLabel;

	int32 Count = 0;
};
