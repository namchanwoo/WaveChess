// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CNUnitTypes.generated.h"

/**
 * 유닛 바라보는 방향
 * 파동 굴절면 결정: 상/하 → 가로벽, 좌/우 → 세로벽
 */
UENUM(BlueprintType)
enum class ECNFacingDir : uint8
{
	Up		UMETA(DisplayName = "Up"),		// 상 → 가로벽 생성
	Down	UMETA(DisplayName = "Down"),	// 하 → 가로벽 생성
	Left	UMETA(DisplayName = "Left"),	// 좌 → 세로벽 생성
	Right	UMETA(DisplayName = "Right"),	// 우 → 세로벽 생성
};