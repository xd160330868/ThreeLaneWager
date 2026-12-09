#include "TLWGame/TLWUIHostWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"

TSharedRef<SWidget> UTLWUIHostWidget::RebuildWidget()
{
	if (WidgetTree != nullptr && WidgetTree->RootWidget == nullptr)
	{
		RootLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("UIRootLayer"));
		WidgetTree->RootWidget = RootLayer;
		// 宿主铺满视口：自身与空地都不吃点击，否则会挡住下面（主界面/战斗 HUD）的所有按钮
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);

		// 五层：Background / Game / HUD / Popup / Modal
		const int32 LayerCount = 5;
		for (int32 Index = 0; Index < LayerCount; ++Index)
		{
			UCanvasPanel* LayerCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *FString::Printf(TEXT("UILayer_%d"), Index));
			LayerCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			LayerCanvases.Add(LayerCanvas);

			if (UCanvasPanelSlot* LayerSlot = RootLayer->AddChildToCanvas(LayerCanvas))
			{
				LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
				LayerSlot->SetOffsets(FMargin(0.0f));
				LayerSlot->SetZOrder(Index * 100);
			}
		}
	}

	return Super::RebuildWidget();
}

UCanvasPanel* UTLWUIHostWidget::GetLayerCanvas(uint8 LayerIndex)
{
	if (!LayerCanvases.IsValidIndex(LayerIndex))
	{
		return nullptr;
	}
	if (LayerCanvases[LayerIndex] == nullptr && WidgetTree != nullptr && RootLayer != nullptr)
	{
		UCanvasPanel* LayerCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *FString::Printf(TEXT("UILayer_%d"), LayerIndex));
		if (UCanvasPanelSlot* LayerSlot = RootLayer->AddChildToCanvas(LayerCanvas))
		{
			LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			LayerSlot->SetOffsets(FMargin(0.0f));
			LayerSlot->SetZOrder(LayerIndex * 100);
		}
		LayerCanvases[LayerIndex] = LayerCanvas;
	}
	return LayerCanvases[LayerIndex];
}
