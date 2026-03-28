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
				// 사망 처리 — Dead 태그만 추가 (Destroy는 큐 처리 완료 후)
				UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
				if (ASC && !ASC->HasMatchingGameplayTag(TAG_CN_State_Dead))
				{
					ASC->AddLooseGameplayTag(TAG_CN_State_Dead);

					GLS_LOG(LogCNAttribute, Display, TEXT("[%s] 사망 — HP 0 도달, Dead 태그 부여"),
						*GetOwningActor()->GetName());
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
}