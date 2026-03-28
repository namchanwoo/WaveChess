// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"
#include "WaveChess/Turn/CNTurnTypes.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "UCNGameplayAbility_MoveAction.generated.h"

/**
 * 이동 실행 GameplayAbility
 * TurnManager가 GameplayEvent(CN.Event.MoveAction)로 활성화
 * AbilityTask 체인으로 이동 목표 + 방향 입력을 비동기 대기
 * 이동/공격/스왑 + 방향 설정 + 패시브 이벤트 발행 일괄 처리
 */
UCLASS()
class CN_API UCNGameplayAbility_MoveAction : public UCNGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — InstancingPolicy + AbilityTrigger 설정 */
	UCNGameplayAbility_MoveAction();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UGameplayAbility Interface
	/** 활성화 → WaitBoardInput(이동 목표) 태스크 시작 */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	//~ End UGameplayAbility Interface

private:
	/*--------------------------------------------
		Internal Logic - AbilityTask Callbacks
	--------------------------------------------*/

	/** 이동 목표 셀 클릭 수신 → 보간 이동 시작 */
	UFUNCTION()
	void OnMoveTargetClicked(const FCNGridCoord& Coord);

	/** 이동 목표 셀 호버 수신 (프리뷰용) */
	UFUNCTION()
	void OnMoveTargetHovered(const FCNGridCoord& Coord);

	/** 이동 목표 셀 호버 이탈 수신 */
	UFUNCTION()
	void OnMoveTargetUnhovered(const FCNGridCoord& Coord);

	/** 보간 이동 완료 수신 → 논리 이동 실행 + 방향 선택 단계 진입 */
	UFUNCTION()
	void OnMoveAnimComplete();

	/** 방향 셀 클릭 수신 → 방향 설정 + 패시브 + 정리 */
	UFUNCTION()
	void OnFacingClicked(const FCNGridCoord& Coord);

	/** 방향 셀 호버 수신 (방향 프리뷰용) */
	UFUNCTION()
	void OnFacingHovered(const FCNGridCoord& Coord);

	/** 방향 셀 호버 이탈 수신 */
	UFUNCTION()
	void OnFacingUnhovered(const FCNGridCoord& Coord);

	/*--------------------------------------------
		Internal Logic - Move Execution
	--------------------------------------------*/

	/** 논리 이동 실행 (보드 점유 갱신, 데미지 등) — 보간 이동 완료 후 호출 */
	void ExecuteLogicalMove(const FCNGridCoord& TargetCoord);

	/** 방향 설정 + 패시브 발행 + TurnManager 통지 */
	void FinishWithFacing(ECNFacingDir Facing);

	/** 대상 셀 상태에 따른 이동 유형 판별 */
	ECNMoveResult ClassifyMove(ACNUnit* Mover, const FCNGridCoord& TargetCoord, ACNBoard* Board) const;

	/** 빈 셀 이동 실행 */
	FCNMoveOutcome ExecuteMoveToEmpty(ACNUnit* Mover, const FCNGridCoord& TargetCoord);

	/** 적 유닛 공격 이동 실행 */
	FCNMoveOutcome ExecuteAttackMove(ACNUnit* Mover, ACNUnit* Defender, const FCNGridCoord& TargetCoord);

	/** 아군 위치 교체 실행 */
	FCNMoveOutcome ExecuteSwapMove(ACNUnit* Mover, ACNUnit* SwapTarget, const FCNGridCoord& TargetCoord);

	/** 이동 후 패시브 이벤트 발행 (MoveComplete, KillEnemy) */
	void FirePostMoveEvents(ACNUnit* Mover, const FCNMoveOutcome& Outcome);

	/** 클릭 좌표를 이동 목표 기준 방향으로 변환 */
	bool CoordToFacingDir(const FCNGridCoord& ClickedCoord, const FCNGridCoord& TargetCoord, ECNFacingDir& OutDir) const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 유닛 보간 이동 시간 (초) — BP에서 조정 가능 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	float MoveDuration = 0.5f;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 선택된 이동 목표 좌표 */
	FCNGridCoord PendingMoveTarget;

	/** 보간 이동 시작 전 원래 좌표 (공격 실패 시 복귀용) */
	FCNGridCoord OriginalCoord;

	/** 논리 이동 실행 결과 (FinishWithFacing에서 사용) */
	FCNMoveOutcome CachedMoveOutcome;

	/** 현재 활성 보드 입력 태스크 (교체 시 이전 태스크 종료용) */
	UPROPERTY()
	TObjectPtr<class UCNAbilityTask_WaitBoardInput> ActiveBoardInputTask;
};
