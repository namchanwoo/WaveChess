// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "UCNAbilityTask_MoveUnit.generated.h"

class ACNUnit;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCNOnMoveUnitFinished);

/**
 * 유닛 보간 이동 AbilityTask
 * 현재 위치에서 목표 위치로 Duration초에 걸쳐 EaseInOut 보간 이동
 * 이동 완료 시 OnMoveFinished 델리게이트 발행
 */
UCLASS()
class CN_API UCNAbilityTask_MoveUnit : public UAbilityTask
{
	GENERATED_UCLASS_BODY()

public:
	/*--------------------------------------------
		Public API - Factory
	--------------------------------------------*/

	/**
	 * 유닛 보간 이동 태스크 생성
	 * @param InUnit 이동할 유닛
	 * @param InTargetLocation 목표 월드 위치
	 * @param InDuration 이동 시간 (초)
	 */
	UFUNCTION(BlueprintCallable, Category = "CN|Ability|Tasks",
		meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UCNAbilityTask_MoveUnit* MoveUnit(
		UGameplayAbility* OwningAbility,
		FName TaskInstanceName,
		ACNUnit* InUnit,
		FVector InTargetLocation,
		float InDuration = 1.0f);

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UAbilityTask Interface
	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;
	virtual void OnDestroy(bool bAbilityEnded) override;
	//~ End UAbilityTask Interface

private:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 이동할 유닛 */
	UPROPERTY()
	TWeakObjectPtr<ACNUnit> MovingUnit;

	/** 시작 위치 */
	FVector StartLocation;

	/** 목표 위치 */
	FVector TargetLocation;

	/** 이동 시간 (초) */
	float Duration;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 경과 시간 */
	float ElapsedTime;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 이동 완료 시 */
	UPROPERTY(BlueprintAssignable)
	FCNOnMoveUnitFinished OnMoveFinished;
};