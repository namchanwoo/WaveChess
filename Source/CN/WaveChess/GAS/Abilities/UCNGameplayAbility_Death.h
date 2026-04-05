// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"
#include "UCNGameplayAbility_Death.generated.h"

class UAnimMontage;

/**
 * 사망 GA — HP 0 시 CN.Event.Death로 자동 발동
 * Dead 태그 부여 → Death 몽타주 재생 → 유닛 월드 제거
 */
UCLASS(Blueprintable)
class CN_API UCNGameplayAbility_Death : public UCNGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — 트리거 + 태그 설정 */
	UCNGameplayAbility_Death();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UGameplayAbility Interface
	/** 활성화 → Dead 태그 부여 + Death 몽타주 재생 */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** 어빌리티 종료 — GAS 정리 완료 후 OnUnitDeath 브로드캐스트 */
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	//~ End UGameplayAbility Interface

private:
	/*--------------------------------------------
		Internal Logic - AbilityTask Callbacks
	--------------------------------------------*/

	/** 몽타주 재생 완료 → 사망 최종 처리 */
	UFUNCTION()
	void OnMontageCompleted();

	/** 몽타주 중단 → 사망 최종 처리 */
	UFUNCTION()
	void OnMontageInterrupted();

	/** 어빌리티 외부 취소 → 사망 최종 처리 */
	UFUNCTION()
	void OnMontageCancelled();

	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 사망 최종 처리 — OnUnitDeath 브로드캐스트 + RemoveFromArena */
	void FinalizeDeath();

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 사망 애니메이션 몽타주 (없으면 즉시 사망 처리) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UAnimMontage> DeathMontage;

	/** 몽타주 재생 속도 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float MontageRate = 1.0f;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 중복 처리 방지 */
	bool bDeathFinalized = false;
};