// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"
#include "UCNGameplayAbility_Passive.generated.h"

/**
 * 패시브 GA 베이스
 * BP 서브클래스에서 AbilityTrigger의 EventTag를 설정:
 *   - 이동 완료: CN.Event.MoveComplete
 *   - 적 처치: CN.Event.KillEnemy
 * InstancedPerExecution 정책 사용
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNGameplayAbility_Passive : public UCNGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — InstancingPolicy 설정 (트리거 태그는 BP에서 지정) */
	UCNGameplayAbility_Passive();
};