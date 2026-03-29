// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGameplayAbility_Passive.h"

UCNGameplayAbility_Passive::UCNGameplayAbility_Passive()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	// AbilityTrigger는 BP 서브클래스에서 설정
	// MoveComplete 패시브: EventTag = CN.Event.MoveComplete
	// KillEnemy 패시브:   EventTag = CN.Event.KillEnemy
}