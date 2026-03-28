// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Turn/UCNTurnManager.h"

#include "WaveChess/Core/UCNWaveChessSubsystem.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Wave/UCNWaveReactionQueue.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNTurnManager, Log, All);

/*--------------------------------------------
	Initialization
--------------------------------------------*/

void UCNTurnManager::Initialize(UCNWaveChessSubsystem* InSubsystem)
{
	OwnerSubsystem = InSubsystem;

	// 보드 클릭 브로드캐스트 구독 (SelectUnit 단계 처리용)
	BoardClickHandle = InSubsystem->OnBoardCellClicked.AddUObject(this, &UCNTurnManager::HandleBoardCellClicked);
}

/*--------------------------------------------
	Match Flow
--------------------------------------------*/

void UCNTurnManager::StartMatch(int32 InTurnLimit)
{
	if (!OwnerSubsystem)
	{
		GLS_LOG(LogCNTurnManager, Error, TEXT("[UCNTurnManager] StartMatch 실패 — OwnerSubsystem nullptr"));
		return;
	}

	TurnState.TurnLimit = InTurnLimit;
	TurnState.TurnNumber = 0;
	TurnState.CurrentPhase = ECNTurnPhase::None;
	TurnState.CurrentInputStep = ECNInputStep::None;

	GLS_LOG(LogCNTurnManager, Display, TEXT("[UCNTurnManager] 매치 시작 — 턴 제한: %d"), InTurnLimit);
	OnMatchStarted.Broadcast();

	BeginTurn();
}

void UCNTurnManager::EndMatch(ECNMatchResult Result)
{
	SetInputStep(ECNInputStep::None);
	SetPhase(ECNTurnPhase::MatchOver);

	GLS_LOG(LogCNTurnManager, Display, TEXT("[UCNTurnManager] 매치 종료 — 결과: %d"), static_cast<int32>(Result));
	OnMatchEnded.Broadcast(Result);
}

/*--------------------------------------------
	Player/AI Actions
--------------------------------------------*/

bool UCNTurnManager::ConfirmUnitSelection(ACNUnit* Unit)
{
	if (TurnState.CurrentInputStep != ECNInputStep::SelectUnit)
	{
		GLS_LOG(LogCNTurnManager, Warning, TEXT("[UCNTurnManager] ConfirmUnitSelection 실패 — 현재 InputStep이 SelectUnit이 아님"));
		return false;
	}

	if (!Unit || Unit->IsDead())
	{
		GLS_LOG(LogCNTurnManager, Warning, TEXT("[UCNTurnManager] ConfirmUnitSelection 실패 — 유닛 nullptr 또는 사망"));
		return false;
	}

	// 진영 검증
	const bool bIsAllyTurn = TurnState.CurrentFaction.MatchesTagExact(TAG_CN_Faction_Ally);
	if ((bIsAllyTurn && !Unit->IsAlly()) || (!bIsAllyTurn && !Unit->IsEnemy()))
	{
		GLS_LOG(LogCNTurnManager, Warning, TEXT("[UCNTurnManager] ConfirmUnitSelection 실패 — 현재 턴 진영과 불일치"));
		return false;
	}

	TurnState.SelectedUnit = Unit;
	OnUnitSelectedForTurn.Broadcast(Unit);

	// 입력 대기 해제 (GA가 AbilityTask로 이후 입력 관리)
	SetInputStep(ECNInputStep::None);

	// UCNGA_MoveAction 활성화 — GA가 AbilityTask 체인으로 이동 목표 + 방향 입력 처리
	UAbilitySystemComponent* ASC = Unit->GetAbilitySystemComponent();
	if (!ASC)
	{
		GLS_LOG(LogCNTurnManager, Error, TEXT("[UCNTurnManager] ConfirmUnitSelection 실패 — ASC nullptr"));
		SetInputStep(ECNInputStep::SelectUnit);
		return false;
	}

	FGameplayEventData EventData;
	EventData.EventTag = TAG_CN_Event_MoveAction;
	EventData.Instigator = Unit;
	ASC->HandleGameplayEvent(TAG_CN_Event_MoveAction, &EventData);

	return true;
}

bool UCNTurnManager::ConfirmWaveFire()
{
	if (TurnState.CurrentInputStep != ECNInputStep::WaveAim)
	{
		return false;
	}

	// 추후 파동 시스템 연동
	return true;
}

/*--------------------------------------------
	Query
--------------------------------------------*/

const FCNTurnState& UCNTurnManager::GetTurnState() const
{
	return TurnState;
}

ECNTurnPhase UCNTurnManager::GetCurrentPhase() const
{
	return TurnState.CurrentPhase;
}

ECNInputStep UCNTurnManager::GetCurrentInputStep() const
{
	return TurnState.CurrentInputStep;
}

FGameplayTag UCNTurnManager::GetCurrentFaction() const
{
	return TurnState.CurrentFaction;
}

bool UCNTurnManager::IsAllyTurn() const
{
	return TurnState.CurrentFaction.MatchesTagExact(TAG_CN_Faction_Ally);
}

bool UCNTurnManager::IsMatchInProgress() const
{
	return TurnState.CurrentPhase != ECNTurnPhase::None
		&& TurnState.CurrentPhase != ECNTurnPhase::MatchOver;
}

TArray<FCNGridCoord> UCNTurnManager::GetValidMoveTargets(ACNUnit* Unit) const
{
	TArray<FCNGridCoord> Result;

	if (!Unit || !OwnerSubsystem)
	{
		return Result;
	}

	ACNBoard* Board = OwnerSubsystem->GetBoard();
	if (!Board)
	{
		return Result;
	}

	// 인접 4방향 모두 유효 (빈 셀, 적 유닛, 아군 유닛 전부 이동 가능 대상)
	Result = Board->GetAdjacentCoords(Unit->GetGridCoord());

	return Result;
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNTurnManager::SetPhase(ECNTurnPhase NewPhase)
{
	ECNTurnPhase OldPhase = TurnState.CurrentPhase;
	TurnState.CurrentPhase = NewPhase;
	OnPhaseChanged.Broadcast(OldPhase, NewPhase);
}

void UCNTurnManager::SetInputStep(ECNInputStep NewStep)
{
	TurnState.CurrentInputStep = NewStep;
	OnInputStepChanged.Broadcast(NewStep);
}

void UCNTurnManager::BeginTurn()
{
	// 턴 번호 증가 + 진영 결정
	const int32 NewTurnNumber = TurnState.TurnNumber + 1;
	FGameplayTag NewFaction;

	if (NewTurnNumber == 1)
	{
		// 첫 턴은 아군 선공
		NewFaction = TAG_CN_Faction_Ally;
	}
	else
	{
		// 이전 턴의 반대 진영
		NewFaction = GetOpponentFaction();
	}

	TurnState.ResetForNewTurn(NewTurnNumber, NewFaction);

	GLS_LOG(LogCNTurnManager, Display, TEXT("[UCNTurnManager] 턴 %d 시작 — 진영: %s"),
		NewTurnNumber, *NewFaction.ToString());

	SetPhase(ECNTurnPhase::MovePhase);
	SetInputStep(ECNInputStep::SelectUnit);
	OnTurnStarted.Broadcast(NewFaction, NewTurnNumber);
}

void UCNTurnManager::EndTurn()
{
	ECNMatchResult Result = CheckMatchResult();
	if (Result != ECNMatchResult::None)
	{
		EndMatch(Result);
		return;
	}

	// 다음 턴 시작 (진영 교대는 BeginTurn 내부에서 처리)
	BeginTurn();
}

ECNMatchResult UCNTurnManager::CheckMatchResult() const
{
	if (!OwnerSubsystem)
	{
		return ECNMatchResult::None;
	}

	const int32 AllyCount = OwnerSubsystem->GetUnitsByFaction(TAG_CN_Faction_Ally).Num();
	const int32 EnemyCount = OwnerSubsystem->GetUnitsByFaction(TAG_CN_Faction_Enemy).Num();

	if (EnemyCount == 0)
	{
		return ECNMatchResult::AllyWin;
	}
	if (AllyCount == 0)
	{
		return ECNMatchResult::EnemyWin;
	}
	if (TurnState.TurnLimit > 0 && TurnState.TurnNumber >= TurnState.TurnLimit)
	{
		return ECNMatchResult::TurnLimitLoss;
	}

	return ECNMatchResult::None;
}

FGameplayTag UCNTurnManager::GetOpponentFaction() const
{
	if (TurnState.CurrentFaction.MatchesTagExact(TAG_CN_Faction_Ally))
	{
		return TAG_CN_Faction_Enemy;
	}
	return TAG_CN_Faction_Ally;
}

void UCNTurnManager::AdvanceThroughWaveStubs()
{
	SetPhase(ECNTurnPhase::WavePhase);
	SetInputStep(ECNInputStep::None);

	// 파동 시스템 미구현 — 빈 반응 큐로 즉시 처리
	UCNWaveReactionQueue* Queue = OwnerSubsystem->GetWaveReactionQueue();
	if (Queue)
	{
		Queue->SetCurrentTurnFaction(TurnState.CurrentFaction);
		Queue->ProcessQueue(); // 빈 큐 → 즉시 OnQueueProcessingComplete
	}
	else
	{
		// 반응 큐 없으면 직접 턴 종료
		EndTurn();
	}
}

void UCNTurnManager::HandleBoardCellClicked(const FCNGridCoord& Coord)
{
	// SelectUnit 단계에서만 처리 (GA 활성 중에는 AbilityTask가 처리)
	if (TurnState.CurrentInputStep != ECNInputStep::SelectUnit)
	{
		return;
	}

	if (!OwnerSubsystem)
	{
		return;
	}

	ACNBoard* Board = OwnerSubsystem->GetBoard();
	if (!Board)
	{
		return;
	}

	// 클릭한 셀에 유닛이 있는지 확인
	AActor* Occupant = Board->GetOccupant(Coord);
	ACNUnit* Unit = Cast<ACNUnit>(Occupant);
	if (Unit)
	{
		ConfirmUnitSelection(Unit);
	}
}

void UCNTurnManager::OnMoveActionComplete(FCNMoveOutcome Outcome)
{
	TurnState.MoveOutcome = Outcome;
	OnMoveExecuted.Broadcast(Outcome);

	// 이동 후 승패 조기 체크 (패시브로 전멸 가능)
	ECNMatchResult Result = CheckMatchResult();
	if (Result != ECNMatchResult::None)
	{
		EndMatch(Result);
		return;
	}

	// 파동 페이즈로 전환 (현재 스텁)
	AdvanceThroughWaveStubs();
}

void UCNTurnManager::OnReactionQueueComplete()
{
	EndTurn();
}