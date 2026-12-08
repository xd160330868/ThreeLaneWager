#pragma once

#include "CoreMinimal.h"
#include "TLWUiFanLayout.generated.h"

/** 手牌扇形排布参数（可在 WBP 里直接调手感） */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWFanLayoutParams
{
	GENERATED_BODY()

	/** 卡面尺寸（和 WBP_Card 的 SizeBox 保持一致） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float CardWidth = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float CardHeight = 200.0f;

	/** 虚拟圆心到面板底边的距离；越大越平 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float Radius = 900.0f;

	/** 相邻两张的角度差（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float StepDegrees = 7.0f;

	/** 总张角上限（度），张数多时靠它压住扇形 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float MaxSpreadDegrees = 42.0f;

	/** 悬停时向上抬起的像素 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float HoverLiftPx = 48.0f;

	/** 悬停放大倍数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float HoverScale = 1.08f;
};

/** 一张牌在面板里的目标位姿：Position 是卡牌中心相对「面板底边中点」的偏移 */
USTRUCT(BlueprintType)
struct TLWGAME_API FTLWFanCardTransform
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Fan")
	FVector2D Position = FVector2D::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Fan")
	float AngleDegrees = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Fan")
	float Scale = 1.0f;
};

namespace TLW
{
	namespace UI
	{
		/**
		 * 扇形排布（纯函数，可单测）：
		 * - 角度以面板底边中点为中心左右对称，中间那张角度为 0；
		 * - 张数从 1 增加时先按 StepDegrees 展开，达到 MaxSpreadDegrees 后压住总张角；
		 * - Position 的 Y 为负表示向上（Slate 坐标系）。
		 */
		TLWGAME_API void ComputeFanLayout(int32 Count, const FTLWFanLayoutParams& Params, TArray<FTLWFanCardTransform>& OutTransforms);

		/** 悬停后的位姿：在该牌原位姿基础上抬高 + 放大 */
		TLWGAME_API FTLWFanCardTransform MakeHoveredTransform(const FTLWFanCardTransform& Base, const FTLWFanLayoutParams& Params);
	}
}
