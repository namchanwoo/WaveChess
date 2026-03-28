// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CNTurnTypes.generated.h"

class ACNUnit;

// ============================================================
//  Enums
// ============================================================

/** GDD의 2-Phase 구조에 대응하는 턴 페이즈 */
UENUM(BlueprintType)
enum class ECNTurnPhase : uint8
{
	None       UMETA(DisplayName = "None"),       // 매치 시작 전
	MovePhase  UMETA(DisplayName = "MovePhase"),  // 이동 페이즈 (유닛 선택 → 이동 → 방향 → 패시브)
	WavePhase  UMETA(DisplayName = "WavePhase"),  // 파동 페이즈 (스폰 → 조준 → 시뮬 → 반응)
	MatchOver  UMETA(DisplayName = "MatchOver"),  // 매치 종료
};

/** 현재 플레이어/AI에게 요구하는 세부 입력 단계 */
UENUM(BlueprintType)
enum class ECNInputStep : uint8
{
	None             UMETA(DisplayName = "None"),             // 입력 대기 아님
	SelectUnit       UMETA(DisplayName = "SelectUnit"),       // 유닛 선택
	SelectMoveTarget UMETA(DisplayName = "SelectMoveTarget"), // 이동 목표 셀 선택
	SelectFacing     UMETA(DisplayName = "SelectFacing"),     // 바라보는 방향 선택
	WaveAim          UMETA(DisplayName = "WaveAim"),          // 파동 발사 각도 선택 (추후)
};

/** 매치 결과 */
UENUM(BlueprintType)
enum class ECNMatchResult : uint8
{
	None          UMETA(DisplayName = "None"),          // 진행 중
	AllyWin       UMETA(DisplayName = "AllyWin"),       // 적 전멸
	EnemyWin      UMETA(DisplayName = "EnemyWin"),      // 아군 전멸
	TurnLimitLoss UMETA(DisplayName = "TurnLimitLoss"), // 턴 제한 초과 패배
};

/** 이동 결과 유형 */
UENUM(BlueprintType)
enum class ECNMoveResult : uint8
{
	Invalid       UMETA(DisplayName = "Invalid"),       // 이동 불가
	MoveToEmpty   UMETA(DisplayName = "MoveToEmpty"),   // 빈 셀 이동
	AttackKill    UMETA(DisplayName = "AttackKill"),    // 적 공격 → 처치, 셀 차지
	AttackSurvive UMETA(DisplayName = "AttackSurvive"), // 적 공격 → 생존, 이동 실패
	SwapAlly      UMETA(DisplayName = "SwapAlly"),      // 아군 위치 교체
};

// ============================================================
//  Structs
// ============================================================

/** 이동 실행 결과 데이터 */
USTRUCT(BlueprintType)
struct FCNMoveOutcome
{
	GENERATED_BODY()

	/** 이동 결과 유형 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	ECNMoveResult Result = ECNMoveResult::Invalid;

	/** 이동한 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	TObjectPtr<ACNUnit> MovedUnit = nullptr;

	/** 공격/스왑 대상 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	TObjectPtr<ACNUnit> TargetUnit = nullptr;

	/** 적용된 데미지 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	float DamageDealt = 0.0f;

	/** 대상 처치 여부 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	bool bKilledTarget = false;
};

/** 턴 런타임 스냅샷 */
USTRUCT(BlueprintType)
struct FCNTurnState
{
	GENERATED_BODY()

	/** 현재 턴 진영 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	FGameplayTag CurrentFaction;

	/** 현재 페이즈 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	ECNTurnPhase CurrentPhase = ECNTurnPhase::None;

	/** 현재 입력 단계 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	ECNInputStep CurrentInputStep = ECNInputStep::None;

	/** 턴 번호 (1부터, 양측 합산) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	int32 TurnNumber = 0;

	/** 턴 제한 (0 = 무제한) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	int32 TurnLimit = 0;

	/** 이번 턴 선택된 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	TObjectPtr<ACNUnit> SelectedUnit = nullptr;

	/** 이번 턴 이동 결과 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Turn")
	FCNMoveOutcome MoveOutcome;

	/** 새 턴 시작 시 리셋 */
	void ResetForNewTurn(int32 NewTurnNumber, FGameplayTag NewFaction)
	{
		TurnNumber = NewTurnNumber;
		CurrentFaction = NewFaction;
		CurrentPhase = ECNTurnPhase::MovePhase;
		CurrentInputStep = ECNInputStep::SelectUnit;
		SelectedUnit = nullptr;
		MoveOutcome = FCNMoveOutcome();
	}
};

// ============================================================
//  Delegates
// ============================================================

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCNOnMatchStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnMatchEnded, ECNMatchResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNOnTurnStarted, FGameplayTag, Faction, int32, TurnNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNOnPhaseChanged, ECNTurnPhase, OldPhase, ECNTurnPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnInputStepChanged, ECNInputStep, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnUnitSelectedForTurn, ACNUnit*, Unit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnMoveExecuted, FCNMoveOutcome, Outcome);