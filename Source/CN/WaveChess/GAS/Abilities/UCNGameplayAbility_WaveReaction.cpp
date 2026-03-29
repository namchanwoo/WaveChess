// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility_WaveReaction.h"

#include "WaveChess/Core/CNGameplayTags.h"

UCNGameplayAbility_WaveReaction::UCNGameplayAbility_WaveReaction()
{
	// 동일 유닛 중복 히트 시 각각 독립 인스턴스로 발동
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	// WaveHit GameplayEvent로 자동 활성화
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = TAG_CN_Event_WaveHit;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}