#pragma once

#include "CoreMinimal.h"

namespace TLW
{
	/**
	 * 按资产名查找资源（不依赖目录）：
	 * 先试几个常见目录（快），再查资产注册表（资产被移动/重命名也能找到）。
	 * 项目里多数资源是运行时按字符串加载的，写死路径会因为有人在编辑器里挪目录而整片失效。
	 */
	TLWDATA_API UObject* FindAssetByName(const FName AssetName);

	/** 带类型检查的版本 */
	template <typename T>
	T* FindAssetByNameAs(const FName AssetName)
	{
		return Cast<T>(FindAssetByName(AssetName));
	}
}
