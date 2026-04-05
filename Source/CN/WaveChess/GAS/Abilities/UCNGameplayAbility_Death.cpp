// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility_Death.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Components/CapsuleComponent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNDeath, Log, All);

UCNGameplayAbility_Death::UCNGameplayAbility_Death()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	// CN.Event.Death GameplayEvent로 자동 활성화
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = TAG_CN_Event_Death;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);

	// 중복 사망 방지
	ActivationBlockedTags.AddTag(TAG_CN_State_Dead);

	// 사망 중 다른 어빌리티 차단
	BlockAbilitiesWithTag.AddTag(TAG_CN_Ability_MoveAction);
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNGameplayAbility_Death::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                               const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACNUnit* OwnerUnit = GetOwnerUnit();
	if (!OwnerUnit)
	{
		GLS_LOG(LogCNDeath, Error, TEXT("[Death] OwnerUnit nullptr — 발동 취소"));
		K2_EndAbility();
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();

	// Dead 태그 부여 (loose — 어빌리티 종료 후에도 영구 유지)
	if (ASC)
	{
		ASC->AddLooseGameplayTag(TAG_CN_State_Dead);
	}

	// 슬라이딩 중이면 정지 + Moving 태그 제거
	if (UCapsuleComponent* Capsule = OwnerUnit->GetCapsuleBody())
	{
		Capsule->SetPhysicsLinearVelocity(FVector::ZeroVector);
	}
	if (ASC && ASC->HasMatchingGameplayTag(TAG_CN_State_Moving))
	{
		ASC->RemoveLooseGameplayTag(TAG_CN_State_Moving);
	}

	// 몽타주 없으면 즉시 사망 처리
	if (!DeathMontage)
	{
		GLS_LOG(LogCNDeath, Warning, TEXT("[%s] DeathMontage nullptr — 즉시 사망 처리"), *OwnerUnit->GetName());
		FinalizeDeath();
		return;
	}

	// Death 몽타주 재생
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, TEXT("DeathAnim"), DeathMontage,
		MontageRate, NAME_None, true
	);

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageCompleted);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

/*--------------------------------------------
	AbilityTask Callbacks
--------------------------------------------*/

void UCNGameplayAbility_Death::OnMontageCompleted()
{
	FinalizeDeath();
}

void UCNGameplayAbility_Death::OnMontageInterrupted()
{
	FinalizeDeath();
}

void UCNGameplayAbility_Death::OnMontageCancelled()
{
	FinalizeDeath();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNGameplayAbility_Death::FinalizeDeath()
{
	if (bDeathFinalized)
	{
		return;
	}
	bDeathFinalized = true;

	K2_EndAbility();
}

void UCNGameplayAbility_Death::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                          const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// Super 호출 전에 유닛 참조 캐시 (Super에서 ActorInfo가 정리될 수 있음)
	ACNUnit* OwnerUnit = bDeathFinalized ? GetOwnerUnit() : nullptr;

	// GAS 정리 (AbilityTask 해제, 태그 제거 등)
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	// GAS 정리 완료 후 사망 브로드캐스트 — BattleSubsystem이 구독하여 유닛 제거/파괴
	if (OwnerUnit)
	{
		OwnerUnit->OnUnitDeath.Broadcast(OwnerUnit);
	}
}