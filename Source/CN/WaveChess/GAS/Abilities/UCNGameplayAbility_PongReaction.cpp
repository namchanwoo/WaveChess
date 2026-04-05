// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility_WaveReaction.h"

#include "WaveChess/Core/CNGameplayTags.h"

UCNGameplayAbility_WaveReaction::UCNGameplayAbility_WaveReaction()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	// WaveHit GameplayEvent로 자동 활성화
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = TAG_CN_Event_WaveHit;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);

	// AssetTag — BlockAbilitiesWithTag 매칭용
	SetAssetTags(FGameplayTagContainer(TAG_CN_Ability_WaveReaction));

	// WaveReaction 활성 중 → MoveAction 활성화 차단
	BlockAbilitiesWithTag.AddTag(TAG_CN_Ability_MoveAction);

	// 실행 중 ASC에 WaveReacting 태그 부여 (EndAbility 시 자동 제거)
	ActivationOwnedTags.AddTag(TAG_CN_State_WaveReacting);

	// 이미 파동 반응 중이거나 이동 중이면 활성화 차단
	ActivationBlockedTags.AddTag(TAG_CN_State_WaveReacting);
	ActivationBlockedTags.AddTag(TAG_CN_State_Moving);
}