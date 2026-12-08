#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

/**
 * 工程级 GameplayTag：用 C++ 原生注册，不依赖 ini 字符串
 * （ini 注册在无编辑器的命令行环境里不可靠，本项目踩过）。
 * 声明必须带 TLWCORE_API，否则别的模块链接不到这个全局对象。
 */
namespace TLWTag
{
	/** 冲锋：进场当回合即可攻击（第 5.1 节） */
	TLWCORE_API extern FNativeGameplayTag Card_Keyword_Charge;

	/** 生命归零，卡牌离场（第 4 节第 4 步） */
	TLWCORE_API extern FNativeGameplayTag Card_State_Dead;

	/** 效果数值的 SetByCaller 键：GE 资产通用，数值由卡牌数据在运行时给 */
	TLWCORE_API extern FNativeGameplayTag Data_Magnitude;
}
