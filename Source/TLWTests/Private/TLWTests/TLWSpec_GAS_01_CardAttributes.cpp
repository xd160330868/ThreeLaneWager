#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "TLWAbilities/TLWCardActor.h"
#include "TLWAbilities/TLWCardAttributeSet.h"
#include "TLWAbilities/TLWEffectLibrary.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * GAS 阶段 1：卡牌数值的权威搬进 AttributeSet，伤害按「先盾后血」由属性集结算。
 * 这条用例在 UWorld 里跑——这是权威层方案的必然代价。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Gas_CardAttributes, "ThreeLaneWager.GAS.01_CardAttributes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Gas_CardAttributes::RunTest(const FString& Parameters)
{
	using namespace TLW;

	Test::FWorldFixture Fixture;
	UWorld* World = Fixture.Get();
	if (!TestNotNull(TEXT("测试世界创建成功"), World))
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATLWCardActor* Card = World->SpawnActor<ATLWCardActor>(ATLWCardActor::StaticClass(), FTransform::Identity, SpawnParams);
	if (!TestNotNull(TEXT("卡牌 Actor 生成成功"), Card))
	{
		return false;
	}

	UTLWCardAttributeSet* Attributes = Card->GetCardAttributes();
	UAbilitySystemComponent* Asc = Card->GetAbilitySystemComponent();
	if (!TestNotNull(TEXT("属性集存在"), Attributes) || !TestNotNull(TEXT("ASC 存在"), Asc))
	{
		return false;
	}

	Card->InitializeFromDefinition(Test::MakeCard(TEXT("Statue"), 3, 1, 6, false, 2));
	TestEqual(TEXT("初始攻击 1"), Attributes->GetAttack(), 1.0f);
	TestEqual(TEXT("初始生命 6"), Attributes->GetHealth(), 6.0f);
	TestEqual(TEXT("初始生命上限 6"), Attributes->GetMaxHealth(), 6.0f);
	TestEqual(TEXT("初始护盾 2"), Attributes->GetShield(), 2.0f);
	TestFalse(TEXT("刚进场不是死的"), Attributes->IsDead());

	// 3 点伤害：护盾 2 全吃，剩 1 点进生命
	TestTrue(TEXT("伤害 GE 施加成功"), UTLWEffectLibrary::ApplyDamage(nullptr, Asc, 3.0f));
	TestEqual(TEXT("护盾被打空"), Attributes->GetShield(), 0.0f);
	TestEqual(TEXT("生命只掉 1（先盾后血）"), Attributes->GetHealth(), 5.0f);
	TestEqual(TEXT("护盾吸收量记录为 2"), Attributes->GetDamageAbsorbedByShield(), 2.0f);

	TestTrue(TEXT("永久加攻 GE 施加成功"), UTLWEffectLibrary::ApplyAttackBuff(nullptr, Asc, 2.0f));
	TestEqual(TEXT("攻击变 3"), Attributes->GetAttack(), 3.0f);

	TestTrue(TEXT("护盾 GE 施加成功"), UTLWEffectLibrary::ApplyShield(nullptr, Asc, 3.0f));
	TestEqual(TEXT("护盾回到 3（可叠加）"), Attributes->GetShield(), 3.0f);

	TestTrue(TEXT("致死伤害施加成功"), UTLWEffectLibrary::ApplyDamage(nullptr, Asc, 100.0f));
	TestEqual(TEXT("生命夹到 0 不越界"), Attributes->GetHealth(), 0.0f);
	const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(TEXT("Card.State.Dead"), false);
	TestTrue(TEXT("Card.State.Dead 标签已注册"), DeadTag.IsValid());
	TestTrue(TEXT("死亡标签已打上"), Asc->HasMatchingGameplayTag(DeadTag));

	TestFalse(TEXT("0 点伤害不产生结算"), UTLWEffectLibrary::ApplyDamage(nullptr, Asc, 0.0f));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
