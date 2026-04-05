// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Effects/UCNGameplayEffect_ActionGaugeCharge.h"

#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GameplayEffectComponents/TargetTagRequirementsGameplayEffectComponent.h"

UCNGameplayEffect_ActionGaugeCharge::UCNGameplayEffect_ActionGaugeCharge(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Infinite Duration — 유닛 생존 동안 영구 유지
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	// Period 0.05s (20Hz) — 12유닛 × 20 = 240 exec/sec
	Period = FScalableFloat(0.05f);
	bExecutePeriodicEffectOnApplication = false;
	PeriodicInhibitionPolicy = EGameplayEffectPeriodInhibitionRemovedPolicy::NeverReset;

	// Modifier: ActionGauge += Speed * 0.05 per tick (초당 Speed × 1.0)
	FGameplayModifierInfo GaugeModifier;
	GaugeModifier.Attribute = UCNUnitAttributeSet::GetActionGaugeAttribute();
	GaugeModifier.ModifierOp = EGameplayModOp::Additive;

	FAttributeBasedFloat SpeedBased;
	SpeedBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UCNUnitAttributeSet::GetSpeedAttribute(),
		EGameplayEffectAttributeCaptureSource::Target,
		false // bSnapshot = false → 매 tick Speed 재평가
	);
	SpeedBased.Coefficient = FScalableFloat(0.05f);
	SpeedBased.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
	SpeedBased.PostMultiplyAdditiveValue = FScalableFloat(0.0f);
	SpeedBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;

	GaugeModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SpeedBased);
	Modifiers.Add(GaugeModifier);

	// GE Component: OngoingTagRequirements — Dead/ActionReady 시 자동 억제
	UTargetTagRequirementsGameplayEffectComponent* TagReqComp =
		CreateDefaultSubobject<UTargetTagRequirementsGameplayEffectComponent>(TEXT("TargetTagRequirements"));

	TagReqComp->OngoingTagRequirements.IgnoreTags.AddTag(TAG_CN_State_Dead);
	TagReqComp->OngoingTagRequirements.IgnoreTags.AddTag(TAG_CN_State_ActionReady);
	TagReqComp->OngoingTagRequirements.IgnoreTags.AddTag(TAG_CN_State_Moving);

	GEComponents.Add(TagReqComp);
}