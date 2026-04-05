// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "UCNUnitAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 유닛 전투 스탯 AttributeSet
 * HP, MaxHP, ATK, DEF — 실전 스탯
 * IncomingDamage, IncomingHeal — 메타 어트리뷰트 (GE 파이프라인용)
 */
UCLASS()
class CN_API UCNUnitAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	UCNUnitAttributeSet();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UAttributeSet Interface
	/** GE 실행 직후 — IncomingDamage/Heal → HP 반영, 사망 판정 */
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Attribute 변경 직전 — HP를 [0, MaxHP] 범위로 클램프 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	//~ End UAttributeSet Interface

public:
	/*--------------------------------------------
		Attributes - Combat Stats
	--------------------------------------------*/

	/** 현재 체력 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData HP;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, HP)

	/** 최대 체력 (HP 클램프 상한) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData MaxHP;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, MaxHP)

	/** 공격력 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData ATK;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, ATK)

	/** 방어력 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData DEF;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, DEF)

	/*--------------------------------------------
		Attributes - ATB (Action Time Battle)
	--------------------------------------------*/

	/** 유닛 행동 속도 (ActionGauge 충전 속도 결정) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData Speed;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, Speed)

	/** 현재 행동 게이지 (0 ~ MaxActionGauge, Periodic GE로 충전) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData ActionGauge;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, ActionGauge)

	/** 최대 행동 게이지 (ActionGauge 클램프 상한, 기본 100) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData MaxActionGauge;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, MaxActionGauge)

	/*--------------------------------------------
		Attributes - Meta (GE 파이프라인)
	--------------------------------------------*/

	/** 인커밍 데미지 — GE에서 SetByCaller로 주입, PostExecute에서 HP 차감 후 0 리셋 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, IncomingDamage)

	/** 인커밍 힐 — GE에서 SetByCaller로 주입, PostExecute에서 HP 회복 후 0 리셋 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Combat")
	FGameplayAttributeData IncomingHeal;
	ATTRIBUTE_ACCESSORS(UCNUnitAttributeSet, IncomingHeal)
};