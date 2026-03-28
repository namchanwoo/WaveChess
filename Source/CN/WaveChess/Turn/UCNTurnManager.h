// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "WaveChess/Turn/CNTurnTypes.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "UCNTurnManager.generated.h"

class UCNWaveChessSubsystem;
class UCNWaveReactionQueue;
class ACNUnit;
class ACNBoard;

/**
 * 턴 상태머신 — 페이즈 전환, 승패 판정, Confirm 패턴 API
 * UCNWaveChessSubsystem이 소유하며 NewObject로 생성
 */
UCLASS(BlueprintType)
class CN_API UCNTurnManager : public UObject
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API - Initialization
	--------------------------------------------*/

	/** Subsystem에서 생성 직후 호출 */
	void Initialize(UCNWaveChessSubsystem* InSubsystem);

	/*--------------------------------------------
		Public API - Match Flow
	--------------------------------------------*/

	/** 매치 시작 — 턴 1, 아군 선공 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	void StartMatch(int32 InTurnLimit = 0);

	/** 매치 종료 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	void EndMatch(ECNMatchResult Result);

	/*--------------------------------------------
		Public API - Player/AI Actions
	--------------------------------------------*/

	/** 유닛 선택 확인 (SelectUnit 단계) → MoveAction GA 활성화 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	bool ConfirmUnitSelection(ACNUnit* Unit);

	/** 파동 발사 확인 (WaveAim 단계, 추후 구현) */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	bool ConfirmWaveFire();

	/*--------------------------------------------
		Public API - Callbacks
	--------------------------------------------*/

	/** UCNGA_MoveAction 완료 시 직접 호출 (동기 실행, 델리게이트 대신) */
	void OnMoveActionComplete(FCNMoveOutcome Outcome);

	/*--------------------------------------------
		Public API - Query
	--------------------------------------------*/

	/** 전체 턴 상태 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	const FCNTurnState& GetTurnState() const;

	/** 현재 페이즈 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	ECNTurnPhase GetCurrentPhase() const;

	/** 현재 입력 단계 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	ECNInputStep GetCurrentInputStep() const;

	/** 현재 턴 진영 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	FGameplayTag GetCurrentFaction() const;

	/** 아군 턴 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	bool IsAllyTurn() const;

	/** 매치 진행 중 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	bool IsMatchInProgress() const;

	/** 유효 이동 목표 좌표 목록 (하이라이트용) */
	UFUNCTION(BlueprintCallable, Category = "CN|Turn")
	TArray<FCNGridCoord> GetValidMoveTargets(ACNUnit* Unit) const;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 페이즈 전환 + 델리게이트 */
	void SetPhase(ECNTurnPhase NewPhase);

	/** 입력 단계 전환 + 델리게이트 */
	void SetInputStep(ECNInputStep NewStep);

	/** 새 턴 시작 */
	void BeginTurn();

	/** 턴 종료 → 승패 체크 → 진영 교대 또는 EndMatch */
	void EndTurn();

	/** 승패 판정 */
	ECNMatchResult CheckMatchResult() const;

	/** 반대 진영 태그 반환 */
	FGameplayTag GetOpponentFaction() const;

	/** 파동 미구현 시 WavePhase 자동 통과 */
	void AdvanceThroughWaveStubs();

	/** Subsystem 보드 클릭 수신 → SelectUnit 단계일 때 유닛 선택 처리 */
	void HandleBoardCellClicked(const FCNGridCoord& Coord);

	/*--------------------------------------------
		Broadcast Handles
	--------------------------------------------*/

	/** OnBoardCellClicked 구독 핸들 */
	FDelegateHandle BoardClickHandle;

public:
	/** 반응 큐 처리 완료 콜백 (Subsystem에서 AddDynamic 바인딩) */
	UFUNCTION()
	void OnReactionQueueComplete();

private:

	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 소유 Subsystem */
	UPROPERTY()
	TObjectPtr<UCNWaveChessSubsystem> OwnerSubsystem;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 턴 상태 */
	UPROPERTY()
	FCNTurnState TurnState;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 매치 시작 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnMatchStarted OnMatchStarted;

	/** 매치 종료 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnMatchEnded OnMatchEnded;

	/** 턴 시작 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnTurnStarted OnTurnStarted;

	/** 페이즈 전환 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnPhaseChanged OnPhaseChanged;

	/** 입력 단계 전환 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnInputStepChanged OnInputStepChanged;

	/** 유닛 선택 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnUnitSelectedForTurn OnUnitSelectedForTurn;

	/** 이동 실행 완료 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnMoveExecuted OnMoveExecuted;
};