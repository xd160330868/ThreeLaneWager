#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "GameplayEffect.h"
#include "HAL/FileManager.h"
#include "TLWAbilities/TLWCardAttributeSet.h"
#include "TLWCore/TLWGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * 生成三个效果资产（/Game/Data/Effects）：都用 SetByCaller 数值，
 * 一张资产服务所有同类卡（磨刀 +2 与军旗 +1 共用 GE_Card_AttackBuff）。
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTLWEditorSeedEffects, "ThreeLaneWager.Editor.02_SeedEffects", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
	UGameplayEffect* MakeSetByCallerEffect(const FGameplayAttribute& Attribute)
	{
		UGameplayEffect* Effect = NewObject<UGameplayEffect>();
		Effect->DurationPolicy = EGameplayEffectDurationType::Instant;

		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = TLWTag::Data_Magnitude;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Effect->Modifiers.Add(Modifier);
		return Effect;
	}

	bool SaveEffectAsset(const TCHAR* AssetName, const TCHAR* PackageName, const FGameplayAttribute& Attribute)
	{
		const FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());

		// 幂等：已存在且结构正确就跳过。
		// 想重新生成就先删掉对应 .uasset —— 资产注册表在启动时会内存映射它们，
		// 覆盖写会失败（SavePackage 返回 false），删文件也可能被拒。
		if (const UGameplayEffect* Existing = LoadObject<UGameplayEffect>(nullptr, *FString::Printf(TEXT("%s.%s"), PackageName, AssetName)))
		{
			if (Existing->Modifiers.Num() > 0)
			{
				UE_LOG(LogTemp, Display, TEXT("TLWSeedEffects: %s 已存在，跳过"), AssetName);
				return true;
			}
		}

		UPackage* Package = CreatePackage(PackageName);
		UGameplayEffect* Effect = NewObject<UGameplayEffect>(Package, AssetName, RF_Public | RF_Standalone);
		if (Effect == nullptr)
		{
			return false;
		}

		Effect->DurationPolicy = EGameplayEffectDurationType::Instant;

		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = TLWTag::Data_Magnitude;

		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
		Effect->Modifiers.Add(Modifier);

		Package->MarkPackageDirty();

		UE_LOG(LogTemp, Display, TEXT("TLWSeedEffects: package=%s effect=%s modifiers=%d dirty=%d"),
			*Package->GetName(), *Effect->GetClass()->GetName(), Effect->Modifiers.Num(), Package->IsDirty() ? 1 : 0);

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_None;
		const bool bSaved = UPackage::SavePackage(Package, Effect, *FileName, SaveArgs);

		UE_LOG(LogTemp, Display, TEXT("TLWSeedEffects: file=%s saved=%d exists=%d"),
			*FileName, bSaved ? 1 : 0, IFileManager::Get().FileExists(*FileName) ? 1 : 0);
		return bSaved;
	}
}

namespace
{
	/** 两个属性各一个 modifier 的 GE（GE_Card_HealthBuff 用：Health + MaxHealth） */
	bool SaveTwoModifierEffectAsset(const TCHAR* AssetName, const TCHAR* PackageName,
		const FGameplayAttribute& AttributeA, const FGameplayAttribute& AttributeB)
	{
		const FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());

		if (const UGameplayEffect* Existing = LoadObject<UGameplayEffect>(nullptr, *FString::Printf(TEXT("%s.%s"), PackageName, AssetName)))
		{
			if (Existing->Modifiers.Num() >= 2)
			{
				UE_LOG(LogTemp, Display, TEXT("TLWSeedEffects: %s 已存在（2 modifiers），跳过"), AssetName);
				return true;
			}
		}

		UPackage* Package = CreatePackage(PackageName);
		UGameplayEffect* Effect = NewObject<UGameplayEffect>(Package, AssetName, RF_Public | RF_Standalone);
		if (Effect == nullptr)
		{
			return false;
		}

		Effect->DurationPolicy = EGameplayEffectDurationType::Instant;

		for (const FGameplayAttribute& Attribute : { AttributeA, AttributeB })
		{
			FSetByCallerFloat SetByCaller;
			SetByCaller.DataTag = TLWTag::Data_Magnitude;

			FGameplayModifierInfo Modifier;
			Modifier.Attribute = Attribute;
			Modifier.ModifierOp = EGameplayModOp::Additive;
			Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
			Effect->Modifiers.Add(Modifier);
		}

		Package->MarkPackageDirty();

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_None;
		return UPackage::SavePackage(Package, Effect, *FileName, SaveArgs);
	}
}

bool FTLWEditorSeedEffects::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Data.Magnitude 标签已注册"), TLWTag::Data_Magnitude.GetTag().IsValid());

	TestTrue(TEXT("GE_Card_AttackBuff 生成并落盘"), SaveEffectAsset(
		TEXT("GE_Card_AttackBuff"), TEXT("/Game/Data/Effects/GE_Card_AttackBuff"), UTLWCardAttributeSet::GetAttackAttribute()));

	TestTrue(TEXT("GE_Card_Shield 生成并落盘"), SaveEffectAsset(
		TEXT("GE_Card_Shield"), TEXT("/Game/Data/Effects/GE_Card_Shield"), UTLWCardAttributeSet::GetShieldAttribute()));

	TestTrue(TEXT("GE_Card_Damage 生成并落盘"), SaveEffectAsset(
		TEXT("GE_Card_Damage"), TEXT("/Game/Data/Effects/GE_Card_Damage"), UTLWCardAttributeSet::GetIncomingDamageAttribute()));

	TestTrue(TEXT("GE_Card_HealthBuff 生成并落盘（Health + MaxHealth 双 modifier）"), SaveTwoModifierEffectAsset(
		TEXT("GE_Card_HealthBuff"), TEXT("/Game/Data/Effects/GE_Card_HealthBuff"),
		UTLWCardAttributeSet::GetHealthAttribute(), UTLWCardAttributeSet::GetMaxHealthAttribute()));

	for (const TCHAR* Asset : { TEXT("GE_Card_AttackBuff"), TEXT("GE_Card_Shield"), TEXT("GE_Card_Damage"), TEXT("GE_Card_HealthBuff") })
	{
		const FString FileName = FPackageName::LongPackageNameToFilename(
			*FString::Printf(TEXT("/Game/Data/Effects/%s"), Asset), FPackageName::GetAssetPackageExtension());
		TestTrue(*FString::Printf(TEXT("%s 文件已落盘"), Asset), IFileManager::Get().FileExists(*FileName));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS