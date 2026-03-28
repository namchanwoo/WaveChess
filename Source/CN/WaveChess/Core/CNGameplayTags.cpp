// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/CNGameplayTags.h"

// ---- 진영 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Faction_Ally, "CN.Faction.Ally", "아군 진영");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Faction_Enemy, "CN.Faction.Enemy", "적군 진영");

// ---- 유닛 상태 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_State_Dead, "CN.State.Dead", "사망 상태 — HP 0 이하 시 부여");

// ---- 이벤트 트리거 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_WaveHit, "CN.Event.WaveHit", "파동 히트 — 스킬 GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_MoveComplete, "CN.Event.MoveComplete", "이동 완료 — 패시브 GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_KillEnemy, "CN.Event.KillEnemy", "적 처치 — 패시브 GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_MoveAction, "CN.Event.MoveAction", "이동 실행 — UCNGA_MoveAction 활성화 트리거");

// ---- SetByCaller 데이터 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Data_Damage, "CN.Data.Damage", "GE_Damage SetByCaller 수치");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Data_Heal, "CN.Data.Heal", "GE_Heal SetByCaller 수치");