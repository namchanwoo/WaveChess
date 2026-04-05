// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "UCNGameplayAbility.generated.h"

class ACNUnit;
class UCNUnitAttributeSet;

/**
 * Wave Chess 전용 GA 공통 베이스
 * 유닛 접근 헬퍼, 데미지/힐 적용 유틸 제공
 */
UCLASS(Abstract)
class CN_API UCNGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — DamageGEClass 기본값 설정 */
	UCNGameplayAbility();

protected:
	/*--------------------------------------------
		Helpers - Actor Access
	--------------------------------------------*/

	/** 이 어빌리티를 소유한 유닛 반환 */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	ACNUnit* GetOwnerUnit() const;

	/** OwnerUnit의 AttributeSet 반환 */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	const UCNUnitAttributeSet* GetOwnerAttributeSet() const;

	/*--------------------------------------------
		Helpers - Combat
	--------------------------------------------*/

	/** ATK - DEF (최소 1) 데미지 계산 (GDD 8장) */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	static float CalculateDamage(float AttackerATK, float DefenderDEF);

	/** 대상에게 데미지 GE 적용 (SetByCaller 방식) */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	void ApplyDamageToTarget(ACNUnit* Target, float DamageAmount);
	

	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 데미지 GE 클래스 (BP에서 GE_Damage 할당) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> DamageGEClass;
	
};
