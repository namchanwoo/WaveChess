// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/CNGameplayTags.h"

// ---- 진영 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Faction_Ally, "CN.Faction.Ally", "아군 진영");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Faction_Enemy, "CN.Faction.Enemy", "적군 진영");

// ---- 유닛 상태 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_State_Dead, "CN.State.Dead", "사망 상태 — HP 0 이하 시 부여");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_State_Moving, "CN.State.Moving", "이동 중 — MoveAction GA 활성 시 부여");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_State_ActionReady, "CN.State.ActionReady", "행동 준비 완료 — ActionGauge 만충 시 부여, 행동 완료 후 제거");

// ---- 이벤트 트리거 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_MoveComplete, "CN.Event.MoveComplete", "이동 완료 — 패시브 GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_KillEnemy, "CN.Event.KillEnemy", "적 처치 — 패시브 GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_MoveAction, "CN.Event.MoveAction", "이동 실행 — UCNGA_MoveAction 활성화 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_AttackHit, "CN.Event.AttackHit", "공격 판정 — 몽타주 AnimNotify에서 발사, WaitGameplayEvent로 수신");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_Death, "CN.Event.Death", "사망 — HP 0 도달 시 Death GA 트리거");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Event_SoulRewardGranted, "CN.Event.SoulRewardGranted", "소울 보상 부여 — 즉시 보상 GA 자동 실행 트리거");

// ---- 어빌리티 식별 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Ability_MoveAction, "CN.Ability.MoveAction", "이동 GA 식별 — BlockAbilitiesWithTag 매칭용");

// ---- SetByCaller 데이터 ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Data_Damage, "CN.Data.Damage", "GE_Damage SetByCaller 수치");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_Data_Heal, "CN.Data.Heal", "GE_Heal SetByCaller 수치");

// ---- GameplayCue ----
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_GC_Tempest_AOE, "GameplayCue.CN.Ability.Tempest.AOE", "템페스트 AOE 범위 이펙트");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_CN_GC_Tempest_Hit, "GameplayCue.CN.Ability.Tempest.Hit", "템페스트 적중 이펙트 + 카메라 셰이크");