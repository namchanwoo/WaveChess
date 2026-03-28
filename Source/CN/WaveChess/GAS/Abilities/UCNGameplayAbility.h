// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "UCNGameplayAbility.generated.h"

class ACNUnit;
class ACNBoard;
class UCNUnitAttributeSet;

/**
 * Wave Chess 전용 GA 공통 베이스
 * 유닛/보드 접근 헬퍼, 데미지/힐 적용 유틸 제공
 */
UCLASS(Abstract)
class CN_API UCNGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

protected:
	/*--------------------------------------------
		Helpers - Actor Access
	--------------------------------------------*/

	/** 이 어빌리티를 소유한 유닛 반환 */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	ACNUnit* GetOwnerUnit() const;

	/** 보드 참조 반환 (OwnerUnit→GetBoard) */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	ACNBoard* GetBoard() const;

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

	/** 대상에게 힐 GE 적용 (SetByCaller 방식) */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability")
	void ApplyHealToTarget(ACNUnit* Target, float HealAmount);

	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 데미지 GE 클래스 (BP에서 GE_Damage 할당) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> DamageGEClass;

	/** 힐 GE 클래스 (BP에서 GE_Heal 할당) */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> HealGEClass;
};
