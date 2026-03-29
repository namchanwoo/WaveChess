// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "WaveChess/GAS/Abilities/UCNGameplayAbility.h"
#include "UCNGameplayAbility_WaveReaction.generated.h"

/**
 * 파동 반응 스킬 GA 베이스
 * WaveHit 이벤트로 자동 활성화, InstancedPerExecution (중복 히트 대응)
 * BP 서브클래스에서 ActivateAbility를 오버라이드하여 구체적 스킬 효과 구현
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNGameplayAbility_WaveReaction : public UCNGameplayAbility
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — InstancingPolicy + AbilityTrigger 설정 */
	UCNGameplayAbility_WaveReaction();
};