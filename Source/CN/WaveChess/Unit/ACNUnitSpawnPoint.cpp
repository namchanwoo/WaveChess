// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/ACNUnitSpawnPoint.h"

#include "ACNUnit.h"
#include "WaveChess/Core/UCNBattleSubsystem.h"

ACNUnitSpawnPoint::ACNUnitSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;
#endif
}

void ACNUnitSpawnPoint::BeginPlay()
{
	Super::BeginPlay();

	if (UCNBattleSubsystem* Subsystem = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		Subsystem->OnMatchStarted.AddUObject(this, &ACNUnitSpawnPoint::OnMatchStarted);
	}
}

void ACNUnitSpawnPoint::OnMatchStarted()
{
	if (!UnitClass)
	{
		return;
	}

	if (UCNBattleSubsystem* Subsystem = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		Subsystem->OnMatchStarted.RemoveAll(this);
		Subsystem->SpawnUnit(UnitClass, GetActorLocation(), FactionTag);
	}

	Destroy();
}