#include "WaveChess/GAS/Abilities/UCNGameplayAbility_Tempest.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GameplayCueInterface.h"
#include "GLSMacroses.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNTempest, Log, All);


UCNGameplayAbility_Tempest::UCNGameplayAbility_Tempest()
{
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNGameplayAbility_Tempest::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                                 const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACNUnit* OwnerUnit = GetOwnerUnit();

	if (!OwnerUnit)
	{
		GLS_LOG(LogCNTempest, Error, TEXT("[Tempest] OwnerUnit nullptr — 발동 취소"));
		K2_EndAbility();
		return;
	}

	if (!TempestMontage)
	{
		GLS_LOG(LogCNTempest, Warning, TEXT("[Tempest] TempestMontage nullptr — 즉시 타격 실행"));
		ApplyCleaveToSurroundingEnemies();
		K2_EndAbility();
		return;
	}

	// AOE 범위 이펙트 (바닥 원형 나이아가라) + 디버그 범위 구체
	{
		FGameplayCueParameters CueParams;
		CueParams.Location = OwnerUnit->GetActorLocation();
		CueParams.Normal = FVector::UpVector;
		CueParams.SourceObject = OwnerUnit;
		K2_ExecuteGameplayCueWithParams(TAG_CN_GC_Tempest_AOE, CueParams);

#if ENABLE_DRAW_DEBUG
		if (bDebugDrawCleaveRadius)
		{
			DrawDebugSphere(GetWorld(), OwnerUnit->GetActorLocation(), CleaveSphereRadius, 24,
				FColor::Cyan, false, 3.0f, 0, 2.0f);
		}
#endif
	}

	// 몽타주 재생
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, TEXT("TempestSwing"), TempestMontage,
		MontageRate, NAME_None, true
	);

	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageCompleted);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageCancelled);
	MontageTask->ReadyForActivation();

	// AttackHit 이벤트 대기
	UAbilityTask_WaitGameplayEvent* EventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this,
	                                                                                              TAG_CN_Event_AttackHit,
	                                                                                              nullptr, true);

	EventTask->EventReceived.AddDynamic(this, &ThisClass::OnAttackHitReceived);
	EventTask->ReadyForActivation();
}

/*--------------------------------------------
	AbilityTask Callbacks
--------------------------------------------*/

void UCNGameplayAbility_Tempest::OnAttackHitReceived(FGameplayEventData Payload)
{
	if (bDamageApplied)
	{
		return;
	}

	ApplyCleaveToSurroundingEnemies();
	bDamageApplied = true;
}

void UCNGameplayAbility_Tempest::OnMontageCompleted()
{
	if (!bDamageApplied)
	{
		GLS_LOG(LogCNTempest, Warning, TEXT("[Tempest] 몽타주 완료까지 AttackHit 미수신 — 즉시 타격"));
		ApplyCleaveToSurroundingEnemies();
	}

	K2_EndAbility();
}

void UCNGameplayAbility_Tempest::OnMontageInterrupted()
{
	K2_EndAbility();
}

void UCNGameplayAbility_Tempest::OnMontageCancelled()
{
	K2_EndAbility();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNGameplayAbility_Tempest::ApplyCleaveToSurroundingEnemies()
{
	ACNUnit* OwnerUnit = GetOwnerUnit();
	const UCNUnitAttributeSet* OwnerAttr = GetOwnerAttributeSet();

	if (!OwnerUnit || !OwnerAttr)
	{
		GLS_LOG(LogCNTempest, Error, TEXT("[Tempest] 타격 실행 실패 — 필수 참조 nullptr"));
		return;
	}

	const FVector Origin = OwnerUnit->GetActorLocation();
	const float OwnerATK = OwnerAttr->GetATK();
	const bool bOwnerIsAlly = OwnerUnit->IsAlly();

	// Overlap Sphere로 범위 내 유닛 탐색
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerUnit);

	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Origin, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(CleaveSphereRadius),
		QueryParams);

	int32 HitCount = 0;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACNUnit* TargetUnit = Cast<ACNUnit>(Overlap.GetActor());
		if (!TargetUnit || TargetUnit->IsDead())
		{
			continue;
		}

		// 같은 진영이면 스킵
		if (TargetUnit->IsAlly() == bOwnerIsAlly)
		{
			continue;
		}

		const UCNUnitAttributeSet* TargetAttr = TargetUnit->GetAttributeSet();
		if (!TargetAttr)
		{
			continue;
		}

		const float FinalDamage = CalculateDamage(OwnerATK, TargetAttr->GetDEF()) * DamageMultiplier;
		ApplyDamageToTarget(TargetUnit, FinalDamage);

		// 히트 이펙트 + 카메라 셰이크 (적중 대상 위치)
		{
			FGameplayCueParameters HitCueParams;
			HitCueParams.Location = TargetUnit->GetActorLocation();
			HitCueParams.Normal = (TargetUnit->GetActorLocation() - Origin).GetSafeNormal();
			HitCueParams.SourceObject = OwnerUnit;
			K2_ExecuteGameplayCueWithParams(TAG_CN_GC_Tempest_Hit, HitCueParams);
		}

		++HitCount;
	}
}