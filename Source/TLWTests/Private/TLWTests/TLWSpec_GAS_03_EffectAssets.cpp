#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "AbilitySystemComponent.h"
#include "TLWAbilities/TLWCardActor.h"
#include "TLWAbilities/TLWCardAttributeSet.h"
#include "TLWAbilities/TLWEffectAssetLibrary.h"
#include "TLWTestFixtures.h"
#include "TLWWorldFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * GE 资产落地：三个 SetByCaller 效果资产（攻/盾/伤害）由 Editor.02_SeedEffects 生成，
 * 这里验证它们真的能施加到 AttributeSet 上。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWSpec_Gas_EffectAssets, "ThreeLaneWager.GAS.03_EffectAssets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTLWSpec_Gas_EffectAssets::RunTest(const FString& Parameters)
{
	using namespace TLW;

	if (!TestTrue(TEXT("三个效果资产都已就位（先跑 Editor.02_SeedEffects）"), UTLWEffectAssetLibrary::HasEffectAssets()))
	{
		return false;
	}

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

	Card->InitializeFromDefinition(Test::MakeCard(TEXT("Statue"), 3, 1, 6, false, 2));
	UAbilitySystemComponent* Asc = Card->GetAbilitySystemComponent();
	UTLWCardAttributeSet* Attributes = Card->GetCardAttributes();

	TestTrue(TEXT("攻击资产施加成功"), UTLWEffectAssetLibrary::ApplyAttackBuff(Asc, Asc, 2.0f));
	TestEqual(TEXT("资产把攻击改成 3（1 + 2）"), Attributes->GetAttack(), 3.0f);

	TestTrue(TEXT("护盾资产施加成功"), UTLWEffectAssetLibrary::ApplyShield(Asc, Asc, 3.0f));
	TestEqual(TEXT("护盾变成 5（2 + 3）"), Attributes->GetShield(), 5.0f);

	TestTrue(TEXT("伤害资产施加成功"), UTLWEffectAssetLibrary::ApplyDamage(Asc, Asc, 6.0f));
	TestEqual(TEXT("护盾吃满 5 点"), Attributes->GetShield(), 0.0f);
	TestEqual(TEXT("生命只掉 1 点"), Attributes->GetHealth(), 5.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
