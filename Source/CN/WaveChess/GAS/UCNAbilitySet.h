// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpec.h"
#include "ActiveGameplayEffectHandle.h"
#include "UCNAbilitySet.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;
class UAttributeSet;

/*--------------------------------------------
	AbilitySet 항목 구조체
--------------------------------------------*/

/** 부여할 어빌리티 항목 */
USTRUCT(BlueprintType)
struct FCNAbilitySet_Ability
{
	GENERATED_BODY()

	/** 어빌리티 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayAbility> Ability;

	/** 어빌리티 레벨 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	int32 AbilityLevel = 1;
};

/** 부여할 GameplayEffect 항목 (스탯 초기화 GE 포함) */
USTRUCT(BlueprintType)
struct FCNAbilitySet_Effect
{
	GENERATED_BODY()

	/** GE 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> Effect;

	/** GE 레벨 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	float EffectLevel = 1.0f;
};

/** 부여할 AttributeSet 항목 */
USTRUCT(BlueprintType)
struct FCNAbilitySet_AttributeSet
{
	GENERATED_BODY()

	/** AttributeSet 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UAttributeSet> AttributeSet;
};

/*--------------------------------------------
	부여 핸들 (해제용)
--------------------------------------------*/

/** AbilitySet 부여 후 반환되는 핸들 — 해제 시 사용 */
USTRUCT(BlueprintType)
struct FCNAbilitySet_GrantedHandles
{
	GENERATED_BODY()

	/** 부여된 모든 항목을 ASC에서 제거 */
	void RemoveFromAbilitySystem(UAbilitySystemComponent* ASC);

	/** 부여된 어빌리티 핸들 */
	UPROPERTY()
	TArray<FGameplayAbilitySpecHandle> AbilityHandles;

	/** 부여된 이펙트 핸들 */
	UPROPERTY()
	TArray<FActiveGameplayEffectHandle> EffectHandles;

	/** 부여된 AttributeSet 인스턴스 (GC 방지용 강참조) */
	UPROPERTY()
	TArray<TObjectPtr<UAttributeSet>> AttributeSets;
};

/*--------------------------------------------
	AbilitySet DataAsset
--------------------------------------------*/

/**
 * GA + GE + AttributeSet을 묶어 ASC에 일괄 부여하는 데이터 에셋
 * Lyra ULyraAbilitySet / AirGAS UGSCAbilitySet 패턴 참고
 */
UCLASS(BlueprintType)
class CN_API UCNAbilitySet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** ASC에 이 세트의 모든 항목 부여 */
	void GiveToAbilitySystem(UAbilitySystemComponent* ASC, FCNAbilitySet_GrantedHandles& OutHandles) const;

	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 부여할 어빌리티 목록 (스킬 + 패시브) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TArray<FCNAbilitySet_Ability> GrantedAbilities;

	/** 부여할 GE 목록 (첫 번째 = 스탯 초기화 GE) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TArray<FCNAbilitySet_Effect> GrantedEffects;

	/** 부여할 AttributeSet 목록 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TArray<FCNAbilitySet_AttributeSet> GrantedAttributes;
};