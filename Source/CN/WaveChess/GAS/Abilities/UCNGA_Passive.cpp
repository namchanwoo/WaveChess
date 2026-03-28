// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/Abilities/UCNGA_Passive.h"

UCNGA_Passive::UCNGA_Passive()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;

	// AbilityTrigger는 BP 서브클래스에서 설정
	// MoveComplete 패시브: EventTag = CN.Event.MoveComplete
	// KillEnemy 패시브:   EventTag = CN.Event.KillEnemy
}