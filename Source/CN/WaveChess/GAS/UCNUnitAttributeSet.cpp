// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/UCNUnitAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNAttribute, Log, All);

UCNUnitAttributeSet::UCNUnitAttributeSet()
{
}

void UCNUnitAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHPAttribute())
	{
		const float CurrentMaxHP = GetMaxHP();
		if (CurrentMaxHP > 0.0f)
		{
			NewValue = FMath::Clamp(NewValue, 0.0f, CurrentMaxHP);
		}
	}
	else if (Attribute == GetActionGaugeAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxActionGauge());
	}
}

void UCNUnitAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// IncomingDamage → HP 차감
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float DamageValue = GetIncomingDamage();
		SetIncomingDamage(0.0f);

		if (DamageValue > 0.0f)
		{
			const float NewHP = FMath::Clamp(GetHP() - DamageValue, 0.0f, GetMaxHP());
			SetHP(NewHP);

			if (NewHP <= 0.0f)
			{
				// 사망 처리 — Death GA 트리거 (Dead 태그는 GA 내부에서 부여)
				UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
				if (ASC && !ASC->HasMatchingGameplayTag(TAG_CN_State_Dead))
				{
					FGameplayEventData Payload;
					Payload.EventTag = TAG_CN_Event_Death;
					Payload.Instigator = GetOwningActor();
					Payload.Target = GetOwningActor();
					ASC->HandleGameplayEvent(TAG_CN_Event_Death, &Payload);
				}
			}
		}
	}
	// IncomingHeal → HP 회복
	else if (Data.EvaluatedData.Attribute == GetIncomingHealAttribute())
	{
		const float HealValue = GetIncomingHeal();
		SetIncomingHeal(0.0f);

		if (HealValue > 0.0f)
		{
			const float NewHP = FMath::Clamp(GetHP() + HealValue, 0.0f, GetMaxHP());
			SetHP(NewHP);
		}
	}
	// ActionGauge 만충 → ActionReady 태그 부여 (MaxActionGauge 미초기화 시 무시)
	else if (Data.EvaluatedData.Attribute == GetActionGaugeAttribute())
	{
		const float CurrentMax = GetMaxActionGauge();
		if (CurrentMax > 0.0f && GetActionGauge() >= CurrentMax)
		{
			UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
			if (ASC && !ASC->HasMatchingGameplayTag(TAG_CN_State_ActionReady))
			{
				ASC->AddLooseGameplayTag(TAG_CN_State_ActionReady);
			}
		}
	}
}