#include "TLWGame/TLWEndWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UTLWEndWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (PlayAgain != nullptr)
	{
		PlayAgain->OnClicked.AddUniqueDynamic(this, &UTLWEndWidget::HandlePlayAgainClicked);
	}
	if (ToMainMenu != nullptr)
	{
		ToMainMenu->OnClicked.AddUniqueDynamic(this, &UTLWEndWidget::HandleToMainMenuClicked);
	}
	if (TryAgain != nullptr)
	{
		TryAgain->OnClicked.AddUniqueDynamic(this, &UTLWEndWidget::HandleTryAgainClicked);
	}

	UE_LOG(LogTemp, Display, TEXT("TLW 结算界面：WinOrLose=%d PlayAgain=%d ToMainMenu=%d TryAgain=%d"),
		WinOrLose ? 1 : 0, PlayAgain ? 1 : 0, ToMainMenu ? 1 : 0, TryAgain ? 1 : 0);
}

void UTLWEndWidget::ShowResult(bool bPlayerWon)
{
	if (WinOrLose != nullptr)
	{
		WinOrLose->SetText(FText::FromString(bPlayerWon ? TEXT("你赢了") : TEXT("你输了")));
	}

	// 重打只在输掉这一场时出现
	if (TryAgain != nullptr)
	{
		TryAgain->SetVisibility(bPlayerWon ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
}

void UTLWEndWidget::HandlePlayAgainClicked()
{
	OnPlayAgainRequested.Broadcast();
}

void UTLWEndWidget::HandleToMainMenuClicked()
{
	OnToMainMenuRequested.Broadcast();
}

void UTLWEndWidget::HandleTryAgainClicked()
{
	OnTryAgainRequested.Broadcast();
}
