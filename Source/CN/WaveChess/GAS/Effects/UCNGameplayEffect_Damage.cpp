// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Effects/UCNGameplayEffect_Damage.h"

#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/Core/CNGameplayTags.h"

UCNGameplayEffect_Damage::UCNGameplayEffect_Damage(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// IncomingDamage += SetByCaller(CN.Data.Damage)
	FGameplayModifierInfo DamageModifier;
	DamageModifier.Attribute = UCNUnitAttributeSet::GetIncomingDamageAttribute();
	DamageModifier.ModifierOp = EGameplayModOp::Additive;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = TAG_CN_Data_Damage;
	DamageModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);

	Modifiers.Add(DamageModifier);
}