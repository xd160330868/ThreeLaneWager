#pragma once

#include "CoreMinimal.h"
#include "TLWCore/TLWRulesTypes.h"

namespace TLW
{
	class FCombatState;
	struct FCardInstance;

	namespace UI
	{
		/**
		 * 临时的手牌落点选择：没有拖拽/点选目标之前，按卡牌类型自动挑一条路。
		 * - 随从：己方最左的空路
		 * - 指向敌方一张牌的法术：敌方最左有牌的路
		 * - 指向己方一张牌的法术：己方最左有牌的路
		 * - 其余（抽牌等）：己方最左的空路（无路可用时退回左路）
		 * 返回 INDEX_NONE 表示当前没有合法落点。
		 */
		TLWGAME_API int32 PickLaneForCard(const FCombatState& State, EFaction Side, const FCardInstance& Card);
	}
}
