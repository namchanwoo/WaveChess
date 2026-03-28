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

// ---- 이벤트 트리거 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_WaveHit);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_MoveComplete);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_KillEnemy);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Event_MoveAction);

// ---- SetByCaller 데이터 ----
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Data_Damage);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_CN_Data_Heal);