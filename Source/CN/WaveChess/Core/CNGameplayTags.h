// Copyright CN Project. All Rights Reserved.

#pragma once

#include "NativeGameplayTags.h"

/**
 * Wave Chess Native GameplayTag 선언
 * 모든 Tag는 CN. 네임스페이스 하위에 정의
 */

// ---- 진영 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Faction_Ally);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Faction_Enemy);

// ---- 유닛 상태 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_State_Dead);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_State_Moving);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_State_ActionReady);

// ---- 이벤트 트리거 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_MoveComplete);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_KillEnemy);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_MoveAction);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_AttackHit);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_Death);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_SoulRewardGranted);

// ---- 어빌리티 식별 (AssetTag / BlockAbilitiesWithTag) ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Ability_MoveAction);

// ---- SetByCaller 데이터 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Data_Damage);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Data_Heal);

// ---- GameplayCue ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_GC_Tempest_AOE);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_GC_Tempest_Hit);