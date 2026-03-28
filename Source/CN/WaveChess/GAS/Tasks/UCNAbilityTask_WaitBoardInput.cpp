// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Tasks/UCNAbilityTask_WaitBoardInput.h"

#include "WaveChess/Core/UCNWaveChessSubsystem.h"

UCNAbilityTask_WaitBoardInput::UCNAbilityTask_WaitBoardInput(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

/*--------------------------------------------
	Factory
--------------------------------------------*/

UCNAbilityTask_WaitBoardInput* UCNAbilityTask_WaitBoardInput::WaitBoardInput(
	UGameplayAbility* OwningAbility,
	FName TaskInstanceName,
	const TArray<FCNGridCoord>& InValidCoords)
{
	UCNAbilityTask_WaitBoardInput* Task = NewAbilityTask<UCNAbilityTask_WaitBoardInput>(OwningAbility, TaskInstanceName);
	Task->ValidCoords = InValidCoords;
	return Task;
}

/*--------------------------------------------
	AbilityTask Lifecycle
--------------------------------------------*/

void UCNAbilityTask_WaitBoardInput::Activate()
{
	Super::Activate();

	UWorld* World = GetWorld();
	if (!World)
	{
		EndTask();
		return;
	}

	UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>();
	if (!Subsystem)
	{
		EndTask();
		return;
	}

	ClickHandle = Subsystem->OnBoardCellClicked.AddUObject(this, &UCNAbilityTask_WaitBoardInput::HandleBoardCellClicked);
	HoverHandle = Subsystem->OnBoardCellHovered.AddUObject(this, &UCNAbilityTask_WaitBoardInput::HandleBoardCellHovered);
	UnhoverHandle = Subsystem->OnBoardCellUnhovered.AddUObject(this, &UCNAbilityTask_WaitBoardInput::HandleBoardCellUnhovered);
}

void UCNAbilityTask_WaitBoardInput::OnDestroy(bool bAbilityEnded)
{
	UWorld* World = GetWorld();
	if (World)
	{
		if (UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>())
		{
			Subsystem->OnBoardCellClicked.Remove(ClickHandle);
			Subsystem->OnBoardCellHovered.Remove(HoverHandle);
			Subsystem->OnBoardCellUnhovered.Remove(UnhoverHandle);
		}
	}

	Super::OnDestroy(bAbilityEnded);
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNAbilityTask_WaitBoardInput::HandleBoardCellClicked(const FCNGridCoord& Coord)
{
	if (ShouldBroadcastAbilityTaskDelegates() && IsCoordValid(Coord))
	{
		OnCellClicked.Broadcast(Coord);
	}
}

void UCNAbilityTask_WaitBoardInput::HandleBoardCellHovered(const FCNGridCoord& Coord)
{
	if (ShouldBroadcastAbilityTaskDelegates() && IsCoordValid(Coord))
	{
		OnCellHovered.Broadcast(Coord);
	}
}

void UCNAbilityTask_WaitBoardInput::HandleBoardCellUnhovered(const FCNGridCoord& Coord)
{
	if (ShouldBroadcastAbilityTaskDelegates() && IsCoordValid(Coord))
	{
		OnCellUnhovered.Broadcast(Coord);
	}
}

bool UCNAbilityTask_WaitBoardInput::IsCoordValid(const FCNGridCoord& Coord) const
{
	if (ValidCoords.IsEmpty())
	{
		return true;
	}
	return ValidCoords.Contains(Coord);
}