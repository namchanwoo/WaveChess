// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction.h"

#include "AbilitySystemComponent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Core/UCNWaveChessSubsystem.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "WaveChess/GAS/Tasks/UCNAbilityTask_WaitBoardInput.h"
#include "WaveChess/GAS/Tasks/UCNAbilityTask_MoveUnit.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNMoveAction, Log, All);

UCNGameplayAbility_MoveAction::UCNGameplayAbility_MoveAction()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = TAG_CN_Event_MoveAction;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

/*--------------------------------------------
	ActivateAbility
--------------------------------------------*/

void UCNGameplayAbility_MoveAction::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                    const FGameplayAbilityActorInfo* ActorInfo,
                                                    const FGameplayAbilityActivationInfo ActivationInfo,
                                                    const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ACNUnit* Mover = GetOwnerUnit();
	ACNBoard* Board = GetBoard();

	if (!Mover || !Board)
	{
		GLS_LOG(LogCNMoveAction, Error, TEXT("[MoveAction] ActivateAbility 실패 — Mover/Board nullptr"));
		K2_EndAbility();
		return;
	}

	// Subsystem에서 GE 클래스 참조 복사
	if (UWorld* World = GetWorld())
	{
		if (UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>())
		{
			if (!DamageGEClass) { DamageGEClass = Subsystem->DamageGEClass; }
			if (!HealGEClass) { HealGEClass = Subsystem->HealGEClass; }
		}
	}

	// 원래 좌표 저장 (공격 실패 시 복귀용)
	OriginalCoord = Mover->GetGridCoord();

	// 유효 이동 목표 = 인접 4방향
	TArray<FCNGridCoord> ValidTargets = Board->GetAdjacentCoords(Mover->GetGridCoord());

	// 하이라이트: 유닛 셀 = Selected, 인접 셀 = Movable
	Board->ClearAllHighlights();
	Board->SetCellHighlight(Mover->GetGridCoord(), ECNHighlightType::Selected);
	Board->SetCellHighlightBatch(ValidTargets, ECNHighlightType::Movable);

	// 이동 목표 입력 대기
	ActiveBoardInputTask = UCNAbilityTask_WaitBoardInput::WaitBoardInput(
		this, TEXT("WaitMoveTarget"), ValidTargets);
	ActiveBoardInputTask->OnCellClicked.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnMoveTargetClicked);
	ActiveBoardInputTask->OnCellHovered.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnMoveTargetHovered);
	ActiveBoardInputTask->OnCellUnhovered.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnMoveTargetUnhovered);
	ActiveBoardInputTask->ReadyForActivation();
}

/*--------------------------------------------
	AbilityTask Callbacks - Move Target
--------------------------------------------*/

void UCNGameplayAbility_MoveAction::OnMoveTargetClicked(const FCNGridCoord& Coord)
{
	ACNUnit* Mover = GetOwnerUnit();
	ACNBoard* Board = GetBoard();
	if (!Mover || !Board)
	{
		K2_EndAbility();
		return;
	}

	PendingMoveTarget = Coord;

	// 이동 방향으로 유닛 회전 (이동 전 방향 전환)
	ECNFacingDir MoveDir;
	if (CoordToFacingDir(Coord, OriginalCoord, MoveDir))
	{
		Mover->SetFacingDir(MoveDir);
	}

	// 이전 보드 입력 태스크 종료 (호버 오염 방지)
	if (ActiveBoardInputTask)
	{
		ActiveBoardInputTask->EndTask();
		ActiveBoardInputTask = nullptr;
	}

	// 하이라이트 클리어 (이동 중에는 표시 불필요)
	Board->ClearAllHighlights();

	// 보간 이동 태스크 시작
	const FVector TargetWorldPos = Board->GridToWorld(Coord);
	UCNAbilityTask_MoveUnit* MoveTask = UCNAbilityTask_MoveUnit::MoveUnit(
		this, TEXT("MoveAnim"), Mover, TargetWorldPos, MoveDuration);
	MoveTask->OnMoveFinished.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnMoveAnimComplete);
	MoveTask->ReadyForActivation();
}

void UCNGameplayAbility_MoveAction::OnMoveTargetHovered(const FCNGridCoord& Coord)
{
	ACNBoard* Board = GetBoard();
	if (Board)
	{
		Board->SetCellHighlight(Coord, ECNHighlightType::Selected);
	}
}

void UCNGameplayAbility_MoveAction::OnMoveTargetUnhovered(const FCNGridCoord& Coord)
{
	ACNBoard* Board = GetBoard();
	if (Board)
	{
		Board->SetCellHighlight(Coord, ECNHighlightType::Movable);
	}
}

/*--------------------------------------------
	AbilityTask Callbacks - Move Animation
--------------------------------------------*/

void UCNGameplayAbility_MoveAction::OnMoveAnimComplete()
{
	// 보간 이동 완료 → 논리 이동 실행 (보드 점유, 데미지 등)
	ExecuteLogicalMove(PendingMoveTarget);

	ACNUnit* Mover = GetOwnerUnit();
	ACNBoard* Board = GetBoard();
	if (!Mover || !Board)
	{
		K2_EndAbility();
		return;
	}

	// 유닛의 실제 현재 좌표 기준 (공격 실패 시 원래 위치에 있음)
	const FCNGridCoord UnitCurrentCoord = Mover->GetGridCoord();

	// 방향 선택 단계: 유닛 현재 위치의 인접 셀만 (유닛 셀 제외)
	TArray<FCNGridCoord> FacingOptions = Board->GetAdjacentCoords(UnitCurrentCoord);

	// 하이라이트: 유닛 셀 = Selected, 인접 셀 = Movable
	Board->ClearAllHighlights();
	Board->SetCellHighlight(UnitCurrentCoord, ECNHighlightType::Selected);
	Board->SetCellHighlightBatch(FacingOptions, ECNHighlightType::Movable);

	// 방향 입력 대기 (이전 태스크 이미 종료됨)
	ActiveBoardInputTask = UCNAbilityTask_WaitBoardInput::WaitBoardInput(
		this, TEXT("WaitFacing"), FacingOptions);
	ActiveBoardInputTask->OnCellClicked.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnFacingClicked);
	ActiveBoardInputTask->OnCellHovered.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnFacingHovered);
	ActiveBoardInputTask->OnCellUnhovered.AddDynamic(this, &UCNGameplayAbility_MoveAction::OnFacingUnhovered);
	ActiveBoardInputTask->ReadyForActivation();
}

/*--------------------------------------------
	AbilityTask Callbacks - Facing
--------------------------------------------*/

void UCNGameplayAbility_MoveAction::OnFacingClicked(const FCNGridCoord& Coord)
{
	ACNUnit* Mover = GetOwnerUnit();
	if (!Mover)
	{
		K2_EndAbility();
		return;
	}

	// 유닛의 실제 현재 좌표 기준으로 방향 계산
	ECNFacingDir Facing;
	if (!CoordToFacingDir(Coord, Mover->GetGridCoord(), Facing))
	{
		return;
	}

	ACNBoard* Board = GetBoard();
	if (Board)
	{
		Board->ClearAllHighlights();
	}

	FinishWithFacing(Facing);
}

void UCNGameplayAbility_MoveAction::OnFacingHovered(const FCNGridCoord& Coord)
{
	ACNBoard* Board = GetBoard();
	if (Board)
	{
		Board->SetCellHighlight(Coord, ECNHighlightType::Selected);
	}
}

void UCNGameplayAbility_MoveAction::OnFacingUnhovered(const FCNGridCoord& Coord)
{
	ACNUnit* Mover = GetOwnerUnit();
	ACNBoard* Board = GetBoard();
	if (Board && Mover && Coord != Mover->GetGridCoord())
	{
		Board->SetCellHighlight(Coord, ECNHighlightType::Movable);
	}
}

/*--------------------------------------------
	Move Execution
--------------------------------------------*/

void UCNGameplayAbility_MoveAction::ExecuteLogicalMove(const FCNGridCoord& TargetCoord)
{
	ACNUnit* Mover = GetOwnerUnit();
	ACNBoard* Board = GetBoard();

	if (!Mover || !Board)
	{
		GLS_LOG(LogCNMoveAction, Error, TEXT("[MoveAction] ExecuteLogicalMove 실패 — Mover/Board nullptr"));
		return;
	}

	const ECNMoveResult MoveType = ClassifyMove(Mover, TargetCoord, Board);

	switch (MoveType)
	{
	case ECNMoveResult::MoveToEmpty:
		CachedMoveOutcome = ExecuteMoveToEmpty(Mover, TargetCoord);
		break;

	case ECNMoveResult::AttackKill:
	case ECNMoveResult::AttackSurvive:
	{
		ACNUnit* Defender = Cast<ACNUnit>(Board->GetOccupant(TargetCoord));
		if (Defender)
		{
			CachedMoveOutcome = ExecuteAttackMove(Mover, Defender, TargetCoord);

			// 공격 실패(생존) 시 원래 위치로 복귀
			if (CachedMoveOutcome.Result == ECNMoveResult::AttackSurvive)
			{
				Mover->SetActorLocation(Board->GridToWorld(OriginalCoord));
			}
		}
		break;
	}

	case ECNMoveResult::SwapAlly:
	{
		ACNUnit* SwapTarget = Cast<ACNUnit>(Board->GetOccupant(TargetCoord));
		if (SwapTarget)
		{
			CachedMoveOutcome = ExecuteSwapMove(Mover, SwapTarget, TargetCoord);
		}
		break;
	}

	default:
		GLS_LOG(LogCNMoveAction, Warning, TEXT("[MoveAction] 유효하지 않은 이동 — %s → %s"), *Mover->GetName(), *TargetCoord.ToString());
		break;
	}
}

void UCNGameplayAbility_MoveAction::FinishWithFacing(ECNFacingDir Facing)
{
	ACNUnit* Mover = GetOwnerUnit();
	if (!Mover)
	{
		K2_EndAbility();
		return;
	}

	// 방향 설정
	Mover->SetFacingDir(Facing);

	// 패시브 이벤트 발행
	FirePostMoveEvents(Mover, CachedMoveOutcome);

	// Dead 유닛 정리 + TurnManager에 결과 전달
	if (UWorld* World = GetWorld())
	{
		if (UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>())
		{
			Subsystem->RemoveDeadUnits();

			if (UCNTurnManager* TurnMgr = Subsystem->GetTurnManager())
			{
				K2_EndAbility();
				TurnMgr->OnMoveActionComplete(CachedMoveOutcome);
				return;
			}
		}
	}

	K2_EndAbility();
}

/*--------------------------------------------
	Move Type Helpers
--------------------------------------------*/

ECNMoveResult UCNGameplayAbility_MoveAction::ClassifyMove(ACNUnit* Mover, const FCNGridCoord& TargetCoord, ACNBoard* Board) const
{
	if (!Board->IsValidCoord(TargetCoord))
	{
		return ECNMoveResult::Invalid;
	}

	AActor* Occupant = Board->GetOccupant(TargetCoord);
	if (!Occupant)
	{
		return ECNMoveResult::MoveToEmpty;
	}

	ACNUnit* OccupantUnit = Cast<ACNUnit>(Occupant);
	if (!OccupantUnit)
	{
		return ECNMoveResult::Invalid;
	}

	if (Mover->IsAlly() == OccupantUnit->IsAlly())
	{
		return ECNMoveResult::SwapAlly;
	}

	return ECNMoveResult::AttackKill;
}

FCNMoveOutcome UCNGameplayAbility_MoveAction::ExecuteMoveToEmpty(ACNUnit* Mover, const FCNGridCoord& TargetCoord)
{
	FCNMoveOutcome Outcome;
	Outcome.MovedUnit = Mover;
	Outcome.Result = ECNMoveResult::MoveToEmpty;

	Mover->MoveToCoord(TargetCoord);

	return Outcome;
}

FCNMoveOutcome UCNGameplayAbility_MoveAction::ExecuteAttackMove(ACNUnit* Mover, ACNUnit* Defender, const FCNGridCoord& TargetCoord)
{
	FCNMoveOutcome Outcome;
	Outcome.MovedUnit = Mover;
	Outcome.TargetUnit = Defender;

	const UCNUnitAttributeSet* MoverAttrs = GetOwnerAttributeSet();
	const UCNUnitAttributeSet* DefenderAttrs = Defender->GetAttributeSet();

	if (!MoverAttrs || !DefenderAttrs)
	{
		GLS_LOG(LogCNMoveAction, Error, TEXT("[MoveAction] AttributeSet nullptr — 공격 불가"));
		Outcome.Result = ECNMoveResult::Invalid;
		return Outcome;
	}

	const float Damage = CalculateDamage(MoverAttrs->GetATK(), DefenderAttrs->GetDEF());
	Outcome.DamageDealt = Damage;

	ApplyDamageToTarget(Defender, Damage);

	if (Defender->IsDead())
	{
		Outcome.Result = ECNMoveResult::AttackKill;
		Outcome.bKilledTarget = true;
		Defender->RemoveFromBoard();
		Mover->MoveToCoord(TargetCoord);
	}
	else
	{
		Outcome.Result = ECNMoveResult::AttackSurvive;
		Outcome.bKilledTarget = false;
		// 원래 좌표로 논리 위치 복귀 (시각 복귀는 ExecuteLogicalMove에서 처리)
	}

	return Outcome;
}

FCNMoveOutcome UCNGameplayAbility_MoveAction::ExecuteSwapMove(ACNUnit* Mover, ACNUnit* SwapTarget, const FCNGridCoord& TargetCoord)
{
	FCNMoveOutcome Outcome;
	Outcome.MovedUnit = Mover;
	Outcome.TargetUnit = SwapTarget;
	Outcome.Result = ECNMoveResult::SwapAlly;

	ACNBoard* Board = GetBoard();
	const FCNGridCoord MoverCoord = OriginalCoord;

	Board->ClearOccupant(MoverCoord);
	Board->ClearOccupant(TargetCoord);

	Mover->RelocateToCoord(TargetCoord);
	SwapTarget->RelocateToCoord(MoverCoord);

	Board->SetOccupant(TargetCoord, Mover);
	Board->SetOccupant(MoverCoord, SwapTarget);

	return Outcome;
}

void UCNGameplayAbility_MoveAction::FirePostMoveEvents(ACNUnit* Mover, const FCNMoveOutcome& Outcome)
{
	UAbilitySystemComponent* ASC = Mover->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	{
		FGameplayEventData Payload;
		Payload.EventTag = TAG_CN_Event_MoveComplete;
		Payload.Instigator = Mover;
		Payload.Target = Mover;
		ASC->HandleGameplayEvent(TAG_CN_Event_MoveComplete, &Payload);
	}

	if (Outcome.bKilledTarget)
	{
		FGameplayEventData KillPayload;
		KillPayload.EventTag = TAG_CN_Event_KillEnemy;
		KillPayload.Instigator = Mover;
		KillPayload.Target = Outcome.TargetUnit;
		ASC->HandleGameplayEvent(TAG_CN_Event_KillEnemy, &KillPayload);
	}
}

bool UCNGameplayAbility_MoveAction::CoordToFacingDir(const FCNGridCoord& ClickedCoord, const FCNGridCoord& TargetCoord, ECNFacingDir& OutDir) const
{
	const int32 DeltaRow = ClickedCoord.Row - TargetCoord.Row;
	const int32 DeltaCol = ClickedCoord.Col - TargetCoord.Col;

	if (DeltaRow == -1 && DeltaCol == 0) { OutDir = ECNFacingDir::Up; return true; }
	if (DeltaRow == 1 && DeltaCol == 0)  { OutDir = ECNFacingDir::Down; return true; }
	if (DeltaRow == 0 && DeltaCol == -1) { OutDir = ECNFacingDir::Left; return true; }
	if (DeltaRow == 0 && DeltaCol == 1)  { OutDir = ECNFacingDir::Right; return true; }

	if (DeltaRow == 0 && DeltaCol == 0)
	{
		ACNUnit* Unit = GetOwnerUnit();
		if (Unit)
		{
			OutDir = Unit->GetFacingDir();
			return true;
		}
	}

	return false;
}
