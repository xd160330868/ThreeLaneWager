#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWAimLayer.generated.h"

/**
 * 拖拽指向层：全屏、平时不挡点击，拖拽时从卡牌原位画一条指向指针的箭头。
 * 不合法的落点用另一种颜色（红色）画。
 */
UCLASS()
class TLWGAME_API UTLWAimLayer : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 开始指向：FromScreenPosition 是卡牌中心的屏幕坐标 */
	UFUNCTION(BlueprintCallable, Category = "TLW|Aim")
	void BeginAim(const FVector2D& FromScreenPosition);

	/** 更新指针与合法性（屏幕坐标） */
	UFUNCTION(BlueprintCallable, Category = "TLW|Aim")
	void UpdateAim(const FVector2D& ToScreenPosition, bool bValid);

	UFUNCTION(BlueprintCallable, Category = "TLW|Aim")
	void EndAim();

	UFUNCTION(BlueprintPure, Category = "TLW|Aim")
	bool IsAiming() const { return bAiming; }

	/** 供测试/调试：当前箭头的端点与合法性 */
	UFUNCTION(BlueprintPure, Category = "TLW|Aim")
	void GetAimState(FVector2D& OutFrom, FVector2D& OutTo, bool& bOutValid) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|Aim")
	float LineThickness = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|Aim")
	FLinearColor ValidColor = FLinearColor(0.15f, 0.85f, 0.35f, 0.9f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TLW|Aim")
	FLinearColor InvalidColor = FLinearColor(0.9f, 0.25f, 0.25f, 0.9f);

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	bool bAiming = false;
	bool bCurrentValid = false;

	/** 两端都存**桌面绝对坐标**；绘制时再换算到本控件局部空间 */
	FVector2D FromScreen = FVector2D::ZeroVector;
	FVector2D ToScreen = FVector2D::ZeroVector;

	/**
	 * 桌面绝对坐标 → **视口坐标**（本层铺满视口，所以视口坐标就等于本层局部坐标）。
	 * 不用图层的绝对原点：那个 origin 在「视口内嵌于窗口」时会缺一段偏移，正是箭头整体偏下的来源。
	 */
	FVector2D ScreenToLayerLocal(const FVector2D& ScreenPosition) const;

	/** 换算日志只在拖拽开始时打一次，便于核对参考系（绘制是 const，所以可改） */
	mutable bool bLoggedGeometry = false;
};
