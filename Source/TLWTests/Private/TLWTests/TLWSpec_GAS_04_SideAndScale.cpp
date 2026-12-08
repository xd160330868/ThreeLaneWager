#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "AbilitySystemComponent.h"
#include "EngineUtils.h"
#include "TLWAbilities/TLWAbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "TLWAbilities/TLWGasCardStats.h"
#include "TLWAbilities/TLWGasMatchValues.h"
#include "TLWAbilities/TLWMatchActor.h"
#include "TLWAbilities/TLWMatchAttributeSet.h"
#include "TLWAbilities/TLWSideActor.h"
#include "TLWAbilities/TLWSideAttributeSet.h"
#include "TLWCore/TLWCombatState.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * GAS 阶段 4：能量与刻度秤也由 GAS 承载——这样 GE 可以直接改它们。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Gas_SideAndScale, "ThreeLaneWager.GAS.04_SideAndScale", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Gas_SideAndScale::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FWorldFixture Fixture;
	if (!TestNotNull(TEXT("测试世界创建成功"), Fixture.Get()))
	{
		return false;
	}

	FGasStatsFactory Factory(Fixture.Get());

	// —— 能量 ——
	TSharedPtr<IResourcePool> Pool = Factory.CreateResourcePool(EFaction::Player, 4, 2);
	if (!TestTrue(TEXT("GAS 能量池创建成功"), Pool.IsValid()))
	{
		return false;
	}
	TestEqual(TEXT("初始能量 2"), Pool->GetEnergy(), 2);
	TestEqual(TEXT("能量上限 4"), Pool->GetMaxEnergy(), 4);

	Pool->ResetToMax();
	TestEqual(TEXT("回合开始重置到上限 4"), Pool->GetEnergy(), 4);
	Pool->Spend(3);
	TestEqual(TEXT("花 3 剩 1"), Pool->GetEnergy(), 1);
	TestTrue(TEXT("1 点买不起 2 费的牌"), !Pool->CanAfford(2));
	Pool->SetEnergy(99);
	TestEqual(TEXT("超上限被 AttributeSet 钳到 4"), Pool->GetEnergy(), 4);

	// —— GE 直接改能量（用户要的机制）——
	ATLWSideActor* SideActor = nullptr;
	for (TActorIterator<ATLWSideActor> It(Fixture.Get()); It; ++It)
	{
		SideActor = *It;
		break;
	}
	if (!TestNotNull(TEXT("找到阵营 Actor"), SideActor))
	{
		return false;
	}

	UGameplayEffect* EnergyBoost = NewObject<UGameplayEffect>(GetTransientPackage());
	EnergyBoost->DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UTLWSideAttributeSet::GetEnergyAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(2.0f));
	EnergyBoost->Modifiers.Add(Modifier);

	Pool->SetEnergy(1);
	UAbilitySystemComponent* SideAsc = SideActor->GetTLWAbilitySystemComponent();
	SideAsc->ApplyGameplayEffectToTarget(EnergyBoost, SideAsc, 1.0f, SideAsc->MakeEffectContext());
	TestEqual(TEXT("GE 直接把能量从 1 加到 3"), Pool->GetEnergy(), 3);

	// —— 刻度秤 ——
	TSharedPtr<IScaleState> Scale = Factory.CreateScaleState(-1);
	if (!TestTrue(TEXT("GAS 刻度秤创建成功"), Scale.IsValid()))
	{
		return false;
	}
	TestEqual(TEXT("开秤 −1"), Scale->GetValue(), -1);
	TestEqual(TEXT("玩家推 3 生效 3 格"), Scale->Push(EFaction::Player, 3), 3);
	TestEqual(TEXT("刻度到 2"), Scale->GetValue(), 2);
	TestTrue(TEXT("未分胜负"), Scale->GetWinner() == EMatchResult::InProgress);

	Scale->SetValue(9);
	TestEqual(TEXT("推 3 只生效 1 格（端值截断）"), Scale->Push(EFaction::Player, 3), 1);
	TestEqual(TEXT("刻度停在 +10"), Scale->GetValue(), Rules::ScaleMax);
	TestTrue(TEXT("+10 判玩家胜"), Scale->GetWinner() == EMatchResult::PlayerWon);

	// —— GE 直接推秤 ——
	ATLWMatchActor* MatchActor = nullptr;
	for (TActorIterator<ATLWMatchActor> It(Fixture.Get()); It; ++It)
	{
		MatchActor = *It;
		break;
	}
	if (!TestNotNull(TEXT("找到对局 Actor"), MatchActor))
	{
		return false;
	}

	UGameplayEffect* ScalePush = NewObject<UGameplayEffect>(GetTransientPackage());
	ScalePush->DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo ScaleModifier;
	ScaleModifier.Attribute = UTLWMatchAttributeSet::GetTrustScaleAttribute();
	ScaleModifier.ModifierOp = EGameplayModOp::Additive;
	ScaleModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(-3.0f));
	ScalePush->Modifiers.Add(ScaleModifier);

	Scale->SetValue(0);
	UAbilitySystemComponent* MatchAsc = MatchActor->GetTLWAbilitySystemComponent();
	MatchAsc->ApplyGameplayEffectToTarget(ScalePush, MatchAsc, 1.0f, MatchAsc->MakeEffectContext());
	TestEqual(TEXT("GE 直接把刻度推到 −3"), Scale->GetValue(), -3);

	// 端值钳位也由属性集负责
	UGameplayEffect* OverPush = NewObject<UGameplayEffect>(GetTransientPackage());
	OverPush->DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayModifierInfo OverModifier;
	OverModifier.Attribute = UTLWMatchAttributeSet::GetTrustScaleAttribute();
	OverModifier.ModifierOp = EGameplayModOp::Additive;
	OverModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(-99.0f));
	OverPush->Modifiers.Add(OverModifier);
	MatchAsc->ApplyGameplayEffectToTarget(OverPush, MatchAsc, 1.0f, MatchAsc->MakeEffectContext());
	TestEqual(TEXT("GE 推 99 格也被钳在 −10"), Scale->GetValue(), Rules::ScaleMin);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
