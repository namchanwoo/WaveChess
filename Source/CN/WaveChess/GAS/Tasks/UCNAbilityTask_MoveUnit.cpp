// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Tasks/UCNAbilityTask_MoveUnit.h"

#include "WaveChess/Unit/ACNUnit.h"

UCNAbilityTask_MoveUnit::UCNAbilityTask_MoveUnit(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, Duration(1.0f)
	, ElapsedTime(0.0f)
{
	bTickingTask = true;
}

/*--------------------------------------------
	Factory
--------------------------------------------*/

UCNAbilityTask_MoveUnit* UCNAbilityTask_MoveUnit::MoveUnit(
	UGameplayAbility* OwningAbility,
	FName TaskInstanceName,
	ACNUnit* InUnit,
	FVector InTargetLocation,
	float InDuration)
{
	UCNAbilityTask_MoveUnit* Task = NewAbilityTask<UCNAbilityTask_MoveUnit>(OwningAbility, TaskInstanceName);
	Task->MovingUnit = InUnit;
	Task->TargetLocation = InTargetLocation;
	Task->Duration = FMath::Max(0.01f, InDuration);
	return Task;
}

/*--------------------------------------------
	AbilityTask Lifecycle
--------------------------------------------*/

void UCNAbilityTask_MoveUnit::Activate()
{
	Super::Activate();

	if (!MovingUnit.IsValid())
	{
		EndTask();
		return;
	}

	StartLocation = MovingUnit->GetActorLocation();
	ElapsedTime = 0.0f;

	MovingUnit->SetIsMoving(true);
}

void UCNAbilityTask_MoveUnit::TickTask(float DeltaTime)
{
	if (!MovingUnit.IsValid())
	{
		EndTask();
		return;
	}

	ElapsedTime += DeltaTime;
	const float Alpha = FMath::Clamp(ElapsedTime / Duration, 0.0f, 1.0f);

	// EaseInOut 보간
	const float EasedAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
	const FVector NewLocation = FMath::Lerp(StartLocation, TargetLocation, EasedAlpha);
	MovingUnit->SetActorLocation(NewLocation);

	if (Alpha >= 1.0f)
	{
		// 최종 위치 정확히 스냅
		MovingUnit->SetActorLocation(TargetLocation);

		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnMoveFinished.Broadcast();
		}
		EndTask();
	}
}

void UCNAbilityTask_MoveUnit::OnDestroy(bool bAbilityEnded)
{
	if (MovingUnit.IsValid())
	{
		MovingUnit->SetIsMoving(false);
	}

	Super::OnDestroy(bAbilityEnded);
}