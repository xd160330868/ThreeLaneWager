#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWUIScreen.generated.h"

class UTLWUIStackSubsystem;

/** 屏幕被显示 / 被隐藏（弹栈时） */
UCLASS()
class TLWGAME_API UTLWUIScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 调试与返回定位用 */
	UPROPERTY(BlueprintReadOnly, Category = "TLW|UI")
	FName ScreenId;

	/** 压进栈、真正显示时调用 */
	virtual void OnScreenShown() {}

	/** 被弹出（或上层被清空）时调用 */
	virtual void OnScreenHidden() {}

	/** 屏幕自己的“返回/关闭”按钮调它：默认把自己弹出栈 */
	UFUNCTION(BlueprintCallable, Category = "TLW|UI")
	virtual void RequestClose();

	UPROPERTY()
	TObjectPtr<UTLWUIStackSubsystem> OwningStack;
};
