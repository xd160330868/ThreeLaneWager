#pragma once

#include "CoreMinimal.h"

namespace TLW
{
	/** 每个人格一组 AI 行为参数（第 7 节表格）。 */
	struct FAiWeights
	{
		float Aggression = 0.5f;           // 侵略性
		float EmptyLanePreference = 0.5f;  // 空路偏好
		float BlockPreference = 0.5f;      // 阻挡偏好
	};
}
