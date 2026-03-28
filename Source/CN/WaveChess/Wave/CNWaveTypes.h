// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CNWaveTypes.generated.h"

class ACNUnit;

/** 파동이 유닛을 히트한 개별 기록 */
USTRUCT(BlueprintType)
struct FCNWaveHitEntry
{
	GENERATED_BODY()

	/** 히트된 유닛 */
	UPROPERTY(BlueprintReadWrite, Category = "CN|Wave")
	TObjectPtr<ACNUnit> HitUnit = nullptr;

	/** 히트 순서 (0부터 시작, 파동 진행 중 누적) */
	UPROPERTY(BlueprintReadWrite, Category = "CN|Wave")
	int32 HitOrder = 0;
};