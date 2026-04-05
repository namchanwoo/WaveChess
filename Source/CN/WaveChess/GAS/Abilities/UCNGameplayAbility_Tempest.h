// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"
#include "UCNGameplayAbility_Tempest.generated.h"

class UAnimMontage;

/**
 * 템페스트 — 8방향 근접 휘두르기 어빌리티
 * 몽타주 재생 → AnimNotify 타이밍에 주변 8칸 적군 타격
 * 몽타주에 UCNAnimNotify_GameplayEvent(CN.Event.AttackHit) 추가 필요
 */
UCLASS(Blueprintable)
class CN_API UCNGameplayAbility_Tempest : public UCNGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	UCNGameplayAbility_Tempest();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UGameplayAbility Interface
	/** 활성화 → 몽타주 재생 + AttackHit 이벤트 대기 */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	//~ End UGameplayAbility Interface

private:
	/*--------------------------------------------
		Internal Logic - AbilityTask Callbacks
	--------------------------------------------*/

	/** AnimNotify에서 AttackHit GameplayEvent 수신 → 8방향 타격 실행 */
	UFUNCTION()
	void OnAttackHitReceived(FGameplayEventData Payload);

	/** 몽타주 재생 완료 → 어빌리티 종료 */
	UFUNCTION()
	void OnMontageCompleted();

	/** 몽타주 중단 (다른 몽타주가 덮어씀) → 어빌리티 종료 */
	UFUNCTION()
	void OnMontageInterrupted();

	/** 어빌리티 외부 취소 → 어빌리티 종료 */
	UFUNCTION()
	void OnMontageCancelled();

	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 주변 8칸 적군에게 데미지 적용 */
	void ApplyCleaveToSurroundingEnemies();

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 휘두르기 애니메이션 몽타주 (CN.Event.AttackHit AnimNotify 필수) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UAnimMontage> TempestMontage;

	/** 몽타주 재생 속도 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float MontageRate = 1.0f;

	/** ATK 기반 데미지 배율 (1.0 = ATK-DEF 그대로) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "0.1"))
	float DamageMultiplier = 1.0f;

	/** 범위 공격 반경 (cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "10.0"))
	float CleaveSphereRadius = 150.0f;

	/** 디버그: 범위 구체 표시 (에디터 전용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Debug")
	bool bDebugDrawCleaveRadius = true;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 중복 데미지 방지 (InstancedPerExecution — 인스턴스별 독립) */
	bool bDamageApplied = false;

	// TODO: v3.0 — 물리 기반 범위 탐지로 전환 필요 (Overlap Sphere)
};