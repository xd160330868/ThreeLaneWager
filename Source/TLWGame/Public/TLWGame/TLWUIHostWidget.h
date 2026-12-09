#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TLWUIHostWidget.generated.h"

class UCanvasPanel;

/** UI 栈的宿主：一个铺满视口的画布，下面每层一个画布（按层序 ZOrder） */
UCLASS()
class TLWGAME_API UTLWUIHostWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCanvasPanel* GetLayerCanvas(uint8 LayerIndex);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootLayer;

	UPROPERTY()
	TArray<TObjectPtr<UCanvasPanel>> LayerCanvases;
};
