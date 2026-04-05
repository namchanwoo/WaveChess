// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CNMoveTypes.generated.h"

class ACNUnit;

// ============================================================
//  Enums
// ============================================================

/** 이동 결과 유형 */
UENUM(BlueprintType)
enum class ECNMoveResult : uint8
{
	Invalid       UMETA(DisplayName = "Invalid"),       // 이동 불가
	MoveToEmpty   UMETA(DisplayName = "MoveToEmpty"),   // 빈 셀 이동
	AttackKill    UMETA(DisplayName = "AttackKill"),    // 적 공격 -> 처치, 셀 차지
	AttackSurvive UMETA(DisplayName = "AttackSurvive"), // 적 공격 -> 생존, 이동 실패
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
	UPROPERTY(BlueprintReadOnly, Category = "CN|Move")
	ECNMoveResult Result = ECNMoveResult::Invalid;

	/** 이동한 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Move")
	TObjectPtr<ACNUnit> MovedUnit = nullptr;

	/** 공격/스왑 대상 유닛 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Move")
	TObjectPtr<ACNUnit> TargetUnit = nullptr;

	/** 적용된 데미지 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Move")
	float DamageDealt = 0.0f;

	/** 대상 처치 여부 */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Move")
	bool bKilledTarget = false;
};