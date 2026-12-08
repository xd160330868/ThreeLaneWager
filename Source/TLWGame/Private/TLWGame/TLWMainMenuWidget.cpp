#include "TLWGame/TLWMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UTLWMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureDefaultLayout();
	BindButtons();
	SetContinueAvailable(bContinueAvailable);

	UE_LOG(LogTemp, Display, TEXT("TLW 主界面：控件就绪 新游戏=%s 继续=%s 退出=%s"),
		NewGameButton != nullptr ? TEXT("有") : TEXT("无"),
		ContinueButton != nullptr ? TEXT("有") : TEXT("无"),
		QuitButton != nullptr ? TEXT("有") : TEXT("无"));
}

void UTLWMainMenuWidget::BindButtons()
{
	if (NewGameButton != nullptr)
	{
		NewGameButton->OnClicked.RemoveDynamic(this, &UTLWMainMenuWidget::HandleNewGameClicked);
		NewGameButton->OnClicked.AddDynamic(this, &UTLWMainMenuWidget::HandleNewGameClicked);
	}
	if (ContinueButton != nullptr)
	{
		ContinueButton->OnClicked.RemoveDynamic(this, &UTLWMainMenuWidget::HandleContinueClicked);
		ContinueButton->OnClicked.AddDynamic(this, &UTLWMainMenuWidget::HandleContinueClicked);
	}
	if (QuitButton != nullptr)
	{
		QuitButton->OnClicked.RemoveDynamic(this, &UTLWMainMenuWidget::HandleQuitClicked);
		QuitButton->OnClicked.AddDynamic(this, &UTLWMainMenuWidget::HandleQuitClicked);
	}
}

void UTLWMainMenuWidget::SetContinueAvailable(bool bAvailable)
{
	bContinueAvailable = bAvailable;
	if (ContinueButton != nullptr)
	{
		ContinueButton->SetIsEnabled(bAvailable);
	}
}

void UTLWMainMenuWidget::HandleNewGameClicked()
{
	UE_LOG(LogTemp, Display, TEXT("TLW 主界面：点击 开始新游戏"));
	OnNewGameRequested.Broadcast();
}

void UTLWMainMenuWidget::HandleContinueClicked()
{
	UE_LOG(LogTemp, Display, TEXT("TLW 主界面：点击 继续游戏（可继续=%d）"), bContinueAvailable ? 1 : 0);
	if (bContinueAvailable)
	{
		OnContinueRequested.Broadcast();
	}
}

void UTLWMainMenuWidget::HandleQuitClicked()
{
	UE_LOG(LogTemp, Display, TEXT("TLW 主界面：点击 退出游戏"));
	OnQuitRequested.Broadcast();
}

void UTLWMainMenuWidget::EnsureDefaultLayout()
{
	// WBP 里已经有控件就不动
	if (bBuiltDefaultLayout || WidgetTree == nullptr
		|| (NewGameButton != nullptr && ContinueButton != nullptr && QuitButton != nullptr))
	{
		return;
	}
	bBuiltDefaultLayout = true;

	// 根：铺满的画布
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuRoot"));
	WidgetTree->RootWidget = Root;

	// 内容：垂直排列，整体居中
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuColumn"));
	if (UCanvasPanelSlot* ColumnSlot = Root->AddChildToCanvas(Column))
	{
		ColumnSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		ColumnSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ColumnSlot->SetAutoSize(true);
	}

	auto AddText = [this, Column](const FString& Name, const FText& Text, int32 FontSize)
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*Name));
		Block->SetText(Text);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Block->SetFont(Font);
		Block->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* TextSlot = Column->AddChildToVerticalBox(Block))
		{
			TextSlot->SetPadding(FMargin(0.0f, 12.0f));
			TextSlot->SetHorizontalAlignment(HAlign_Center);
		}
		return Block;
	};

	auto AddButton = [this, Column](const FString& ButtonName, const FString& LabelName, const FText& Label, int32 FontSize)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), FName(*ButtonName));
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*LabelName));
		Block->SetText(Label);
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Block->SetFont(Font);
		Block->SetJustification(ETextJustify::Center);
		Button->AddChild(Block);
		if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
		{
			ButtonSlot->SetPadding(FMargin(0.0f, 10.0f));
			ButtonSlot->SetHorizontalAlignment(HAlign_Center);
		}
		return Button;
	};

	TitleText = AddText(TEXT("TitleText"), TitleLabel, 56);
	NewGameButton = AddButton(TEXT("NewGameButton"), TEXT("NewGameLabel"), FText::FromString(TEXT("开始新游戏")), 28);
	ContinueButton = AddButton(TEXT("ContinueButton"), TEXT("ContinueLabel"), FText::FromString(TEXT("继续游戏")), 28);
	QuitButton = AddButton(TEXT("QuitButton"), TEXT("QuitLabel"), FText::FromString(TEXT("退出游戏")), 28);
}
