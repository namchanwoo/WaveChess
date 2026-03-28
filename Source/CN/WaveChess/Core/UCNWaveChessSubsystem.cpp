// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/UCNWaveChessSubsystem.h"

#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "WaveChess/Wave/UCNWaveReactionQueue.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNWaveChess, Log, All);

/*--------------------------------------------
	Lifecycle
--------------------------------------------*/

void UCNWaveChessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// TurnManager 생성 + 초기화
	TurnManager = NewObject<UCNTurnManager>(this);
	TurnManager->Initialize(this);

	// WaveReactionQueue 생성
	WaveReactionQueue = NewObject<UCNWaveReactionQueue>(this);

	// 반응 큐 완료 → TurnManager에 통지
	WaveReactionQueue->OnQueueProcessingComplete.AddDynamic(TurnManager, &UCNTurnManager::OnReactionQueueComplete);

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Initialize 완료 — TurnManager + WaveReactionQueue 생성"));
}

void UCNWaveChessSubsystem::Deinitialize()
{
	if (WaveReactionQueue && TurnManager)
	{
		WaveReactionQueue->OnQueueProcessingComplete.RemoveDynamic(TurnManager, &UCNTurnManager::OnReactionQueueComplete);
	}

	TurnManager = nullptr;
	WaveReactionQueue = nullptr;

	Super::Deinitialize();
}

/*--------------------------------------------
	Board
--------------------------------------------*/

void UCNWaveChessSubsystem::SetBoard(ACNBoard* Board)
{
	CachedBoard = Board;
}

ACNBoard* UCNWaveChessSubsystem::GetBoard() const
{
	return CachedBoard;
}

/*--------------------------------------------
	Owned Systems
--------------------------------------------*/

UCNTurnManager* UCNWaveChessSubsystem::GetTurnManager() const
{
	return TurnManager;
}

UCNWaveReactionQueue* UCNWaveChessSubsystem::GetWaveReactionQueue() const
{
	return WaveReactionQueue;
}

/*--------------------------------------------
	Unit Management
--------------------------------------------*/

ACNUnit* UCNWaveChessSubsystem::SpawnUnit(TSubclassOf<ACNUnit> UnitClass, const FCNGridCoord& Coord, FGameplayTag FactionTag)
{
	if (!UnitClass)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — UnitClass nullptr"));
		return nullptr;
	}

	if (!CachedBoard)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — Board 미설정, SetBoard() 먼저 호출 필요"));
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — World nullptr"));
		return nullptr;
	}

	// 스폰
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACNUnit* NewUnit = World->SpawnActor<ACNUnit>(UnitClass, SpawnParams);
	if (!NewUnit)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnActor 실패 — %s"), *UnitClass->GetName());
		return nullptr;
	}

	// 방향 자동 결정: Ally→Up, Enemy→Down
	const ECNFacingDir Facing = FactionTag.MatchesTagExact(TAG_CN_Faction_Ally) ? ECNFacingDir::Up : ECNFacingDir::Down;

	// 보드 배치
	NewUnit->PlaceOnBoard(CachedBoard, Coord, Facing);

	// GAS 초기화
	NewUnit->InitializeAbilities(FactionTag);
	
	// 목록 등록
	ActiveUnits.Add(NewUnit);

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] 유닛 스폰 — %s, 좌표 %s, 진영 %s"), *NewUnit->GetName(), *Coord.ToString(), *FactionTag.ToString());

	return NewUnit;
}

TArray<ACNUnit*> UCNWaveChessSubsystem::GetUnitsByFaction(FGameplayTag FactionTag) const
{
	TArray<ACNUnit*> Result;
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (!Unit || Unit->IsDead())
		{
			continue;
		}

		if (FactionTag.MatchesTagExact(TAG_CN_Faction_Ally) && Unit->IsAlly())
		{
			Result.Add(Unit);
		}
		else if (FactionTag.MatchesTagExact(TAG_CN_Faction_Enemy) && Unit->IsEnemy())
		{
			Result.Add(Unit);
		}
	}
	return Result;
}

const TArray<ACNUnit*>& UCNWaveChessSubsystem::GetAllUnits() const
{
	CachedRawUnits.Reset();
	CachedRawUnits.Reserve(ActiveUnits.Num());
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (Unit)
		{
			CachedRawUnits.Add(Unit);
		}
	}
	return CachedRawUnits;
}

void UCNWaveChessSubsystem::RemoveDeadUnits()
{
	for (int32 i = ActiveUnits.Num() - 1; i >= 0; --i)
	{
		ACNUnit* Unit = ActiveUnits[i];
		if (Unit && Unit->IsDead())
		{
			GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Dead 유닛 제거 — %s"), *Unit->GetName());
			Unit->RemoveFromBoard();
			ActiveUnits.RemoveAt(i);
		}
	}
}

int32 UCNWaveChessSubsystem::GetActiveUnitCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (Unit && !Unit->IsDead())
		{
			++Count;
		}
	}
	return Count;
}
