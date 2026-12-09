#include "TLWGame/TLWUIStackSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TLWGame/TLWUIHostWidget.h"

void UTLWUIStackSubsystem::Deinitialize()
{
	ClearAll();
	if (HostWidget != nullptr)
	{
		HostWidget->RemoveFromParent();
		HostWidget = nullptr;
	}
	Super::Deinitialize();
}

FTLWUILayerStack& UTLWUIStackSubsystem::StackFor(ETLWUILayer Layer)
{
	const int32 Index = static_cast<int32>(Layer);
	while (LayerStacks.Num() <= Index)
	{
		LayerStacks.AddDefaulted();
	}
	return LayerStacks[Index];
}

void UTLWUIStackSubsystem::EnsureHost()
{
	if (HostWidget != nullptr)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
	if (World == nullptr)
	{
		return;
	}

	AWorldSettings* WorldSettings = World->GetWorldSettings();
	if (WorldSettings == nullptr)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	HostWidget = CreateWidget<UTLWUIHostWidget>(PC, UTLWUIHostWidget::StaticClass());
	if (HostWidget == nullptr)
	{
		return;
	}

	HostWidget->AddToViewport(1000);
}

UCanvasPanel* UTLWUIStackSubsystem::GetLayerCanvas(ETLWUILayer Layer)
{
	EnsureHost();
	if (HostWidget == nullptr)
	{
		return nullptr;
	}
	return HostWidget->GetLayerCanvas(static_cast<uint8>(Layer));
}

UUserWidget* UTLWUIStackSubsystem::PushScreen(TSubclassOf<UTLWUIScreen> ScreenClass, ETLWUILayer Layer, FName InScreenId)
{
	if (ScreenClass == nullptr)
	{
		return nullptr;
	}

	UCanvasPanel* LayerCanvas = GetLayerCanvas(Layer);
	if (LayerCanvas == nullptr || HostWidget == nullptr)
	{
		return nullptr;
	}

	UTLWUIScreen* Screen = CreateWidget<UTLWUIScreen>(HostWidget->GetOwningPlayer(), ScreenClass);
	if (Screen == nullptr)
	{
		return nullptr;
	}

	Screen->ScreenId = InScreenId;
	Screen->OwningStack = this;

	if (UCanvasPanelSlot* ScreenSlot = LayerCanvas->AddChildToCanvas(Screen))
	{
		ScreenSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ScreenSlot->SetOffsets(FMargin(0.0f));
		ScreenSlot->SetZOrder(StackFor(Layer).Screens.Num() * 10);
	}

	StackFor(Layer).Screens.Add(Screen);
	Screen->OnScreenShown();
	RefreshLayerInput();
	OnStackChanged.Broadcast();
	return Screen;
}

void UTLWUIStackSubsystem::PopScreen(UTLWUIScreen* Screen)
{
	if (Screen == nullptr)
	{
		return;
	}

	for (int32 LayerIndex = 0; LayerIndex < 5; ++LayerIndex)
	{
		if (StackFor(static_cast<ETLWUILayer>(LayerIndex)).Screens.Remove(Screen) > 0)
		{
			Screen->OnScreenHidden();
			Screen->RemoveFromParent();
			RefreshLayerInput();
			OnStackChanged.Broadcast();
			return;
		}
	}
}

void UTLWUIStackSubsystem::PopTop(ETLWUILayer Layer)
{
	TArray<TObjectPtr<UTLWUIScreen>>& Stack = StackFor(Layer).Screens;
	if (Stack.Num() > 0)
	{
		PopScreen(Stack.Last());
	}
}

void UTLWUIStackSubsystem::PopLayer(ETLWUILayer Layer)
{
	TArray<TObjectPtr<UTLWUIScreen>>& Stack = StackFor(Layer).Screens;
	{
		TArray<TObjectPtr<UTLWUIScreen>> ToClose = Stack;
		Stack.Reset();
		for (UTLWUIScreen* Screen : ToClose)
		{
			if (Screen != nullptr)
			{
				Screen->OnScreenHidden();
				Screen->RemoveFromParent();
			}
		}
		RefreshLayerInput();
		OnStackChanged.Broadcast();
	}
}

void UTLWUIStackSubsystem::ClearAll()
{
	for (int32 LayerIndex = 0; LayerIndex < 5; ++LayerIndex)
	{
		for (UTLWUIScreen* Screen : StackFor(static_cast<ETLWUILayer>(LayerIndex)).Screens)
		{
			if (Screen != nullptr)
			{
				Screen->OnScreenHidden();
				Screen->RemoveFromParent();
			}
		}
		StackFor(static_cast<ETLWUILayer>(LayerIndex)).Screens.Reset();
	}
	OnStackChanged.Broadcast();
}

UTLWUIScreen* UTLWUIStackSubsystem::GetTop(ETLWUILayer Layer) const
{
	const int32 Index = static_cast<int32>(Layer);
	if (LayerStacks.IsValidIndex(Index) && LayerStacks[Index].Screens.Num() > 0)
	{
		return LayerStacks[Index].Screens.Last();
	}
	return nullptr;
}

UUserWidget* UTLWUIStackSubsystem::GetTopWidget(ETLWUILayer Layer) const
{
	return GetTop(Layer);
}

bool UTLWUIStackSubsystem::IsLayerOpen(ETLWUILayer Layer) const
{
	return LayerStacks.IsValidIndex(static_cast<int32>(Layer)) && LayerStacks[static_cast<int32>(Layer)].Screens.Num() > 0;
}

void UTLWUIStackSubsystem::RefreshLayerInput()
{
	// 最上面的非空层独占输入：它以下的层变成 HitTestInvisible，避免点穿
	int32 TopLayerIndex = -1;
	for (int32 LayerIndex = 0; LayerIndex < 5; ++LayerIndex)
	{
		if (StackFor(static_cast<ETLWUILayer>(LayerIndex)).Screens.Num() > 0)
		{
			TopLayerIndex = FMath::Max(TopLayerIndex, LayerIndex);
		}
	}

	if (HostWidget == nullptr)
	{
		return;
	}

	for (int32 LayerIndex = 0; LayerIndex < 5; ++LayerIndex)
	{
		UCanvasPanel* LayerCanvas = HostWidget->GetLayerCanvas(static_cast<uint8>(LayerIndex));
		if (LayerCanvas == nullptr)
		{
			continue;
		}

		// 只有「最上面那一层」正常交互，其余（含空层）都不吃点击
		LayerCanvas->SetVisibility(LayerIndex == TopLayerIndex && TopLayerIndex >= 0
			? ESlateVisibility::Visible
			: ESlateVisibility::SelfHitTestInvisible);

		// 同一层里也只让最上面的那个屏幕吃点击，否则它下面的屏幕（例如奖励列表的「继续」）还能被点
		const TArray<TObjectPtr<UTLWUIScreen>>& Screens = StackFor(static_cast<ETLWUILayer>(LayerIndex)).Screens;
		for (int32 ScreenIndex = 0; ScreenIndex < Screens.Num(); ++ScreenIndex)
		{
			if (Screens[ScreenIndex] == nullptr)
			{
				continue;
			}

			const bool bIsTopInLayer = (ScreenIndex == Screens.Num() - 1);
			// 最上面的屏幕正常交互；它下面的只显示不响应（否则「继续」这类按钮会被隔着点）
			Screens[ScreenIndex]->SetVisibility(bIsTopInLayer
				? ESlateVisibility::Visible
				: ESlateVisibility::HitTestInvisible);
		}
	}
}