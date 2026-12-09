#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "TLWCore/TLWCardInstance.h"
#include "TLWCore/TLWCardStats.h"
#include "TLWCore/TLWRulesConstants.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWRules/TLWEffectResolver.h"
#include "TLWTestFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 三个新效果原语：
 *   BuffHealth —— 永久 +生命，当前值与上限一起长
 *   Heal       —— 只能恢复生命，且钳制在上限内
 *   Weaken     —— 复用 BuffAttack 的负值（-N 攻击）
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_19_EffectPrimitives, "ThreeLaneWager.Day4.19_EffectPrimitives", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_19_EffectPrimitives::RunTest(const FString& Parameters)
{
	using namespace TLW;

	// —— 1. BuffHealth：当前生命与上限同时 +2 ——
	{
		FPlainCardStats Stats(2, 3, 0);
		TestEqual(TEXT("初始生命 3"), Stats.GetHealth(), 3);
		TestEqual(TEXT("初始上限 3"), Stats.GetMaxHealth(), 3);

		Stats.AddHealth(2);
		TestEqual(TEXT("加血后当前生命 5"), Stats.GetHealth(), 5);
		TestEqual(TEXT("加血后上限 5"), Stats.GetMaxHealth(), 5);
	}

	// —— 2. Heal：钳制在上限 ——
	{
		FPlainCardStats Stats(2, 5, 0);
		Stats.ApplyDamage(3);
		TestEqual(TEXT("受伤后生命 2"), Stats.GetHealth(), 2);

		Stats.Heal(10);
		TestEqual(TEXT("治疗被钳制在上限 5"), Stats.GetHealth(), 5);
		TestEqual(TEXT("上限没有被治疗改变"), Stats.GetMaxHealth(), 5);

		Stats.Heal(3);
		TestEqual(TEXT("满血再治疗仍为 5"), Stats.GetHealth(), 5);
	}

	// —— 3. Weaken：负值攻击（并保持不为负） ——
	{
		FPlainCardStats Stats(4, 5, 0);
		Stats.AddAttack(-3);
		TestEqual(TEXT("削弱后攻击 1"), Stats.GetAttack(), 1);

		Stats.AddAttack(-5);
		TestEqual(TEXT("攻击不会低于 0"), Stats.GetAttack(), 0);
	}

	// —— 4. 通过效果解析器走一遍（BuffHealth 生效在目标卡上） ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		Test::PlaceCard(State, EFaction::Player, ELane::Left, Test::MakeCard(TEXT("HealTarget"), 1, 1, 3));

		FCardEffect HealthBuffEffect;
		HealthBuffEffect.Kind = EEffectKind::BuffHealth;
		HealthBuffEffect.Magnitude = 2;
		HealthBuffEffect.TargetKind = ETargetKind::SelfLane;

		FCardDefinition HealthBuff;
		HealthBuff.Id = TEXT("HealthBuffCard");
		HealthBuff.Effects.Add(HealthBuffEffect);

		TestTrue(TEXT("加血效果解析成功"),
			FEffectResolver::ResolveCardEffect(State, EFaction::Player, HealthBuff, ELane::Left));

		const FCardInstance* Target = State.GetBoard().GetCard(EFaction::Player, ELane::Left);
		if (TestNotNull(TEXT("目标还在场上"), Target))
		{
			TestEqual(TEXT("解析器把生命提到 5"), Target->GetHealth(), 5);
			TestEqual(TEXT("解析器把上限提到 5"), Target->GetMaxHealth(), 5);
		}
	}

	// —— 5. 治疗效果同样经过解析器 ——
	{
		FCombatState State;
		State.SetPhase(EMatchPhase::MainPhase);
		Test::PlaceCard(State, EFaction::Player, ELane::Middle, Test::MakeCard(TEXT("HurtTarget"), 1, 1, 4));

		FCardInstance* Target = State.GetBoard().GetCard(EFaction::Player, ELane::Middle);
		if (TestNotNull(TEXT("治疗目标存在"), Target))
		{
			Target->ApplyDamage(3);
			TestEqual(TEXT("受伤后生命 1"), Target->GetHealth(), 1);

			FCardEffect HealEffect;
			HealEffect.Kind = EEffectKind::Heal;
			HealEffect.Magnitude = 10;
			HealEffect.TargetKind = ETargetKind::SelfLane;

			FCardDefinition HealCard;
			HealCard.Id = TEXT("HealCard");
			HealCard.Effects.Add(HealEffect);

			TestTrue(TEXT("治疗效果解析成功"),
				FEffectResolver::ResolveCardEffect(State, EFaction::Player, HealCard, ELane::Middle));
			TestEqual(TEXT("治疗钳制在上限 4"), Target->GetHealth(), 4);
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
