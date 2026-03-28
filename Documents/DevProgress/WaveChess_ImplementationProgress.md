# Wave Chess - 구현 진행 상황

**최종 갱신**: 2026-03-28

**GDD 버전**: 1.0 (2026-03-26)

---

## 전체 요약

| 구분 | 상태 | 비고 |
|------|------|------|
| **코어 인프라** | 100% | GameMode, Camera, PlayerController, HUD, Subsystem |
| **보드 시스템** (GDD 4장) | 100% | 6x3 그리드, 점유, 하이라이트, 벽 |
| **유닛 시스템** (GDD 5장) | 85% | 기본 구조 완료, 구체적 유닛 타입 미설계 |
| **턴 구조** (GDD 6장) | 90% | MovePhase 완전, WavePhase 스텁 |
| **이동 규칙** (GDD 7장) | 100% | 빈칸/공격/교체 모두 구현 |
| **데미지 계산** (GDD 8장) | 100% | ATK-DEF(최소1), SetByCaller GE |
| **파동 시스템** (GDD 9장) | 5% | **미구현** - 핵심 차별화 시스템 |
| **반응 해석** (GDD 10장) | 70% | Queue 인프라 완료, 파동 시뮬레이션 미연결 |
| **승리/패배** (GDD 11장) | 100% | AllyWin/EnemyWin/TurnLimitLoss 판정 |
| **유닛 설계** (GDD 12장) | 0% | 프레임워크만 있고 구체적 유닛 미설계 |
| **PvE 시스템** (GDD 14장) | 0% | 미구현 |
| **데이터 테이블** (GDD 15장) | 30% | DataAsset 구조만 존재, 실제 데이터 없음 |
| **UI/UX** | 20% | 텍스트 기반 턴 정보만 표시 |
| **AI 시스템** | 0% | 미구현 |
| **비주얼/VFX** | 0% | 미구현 |

**종합 진행률**: 약 45% (코어 게임루프의 "이동 페이즈"는 완성, "파동 페이즈"는 미착수)

---

## 1. 코어 인프라 (Core) - 100%

### 1.1 ACNGameMode - COMPLETE
- **파일**: `WaveChess/Core/ACNGameMode.h/cpp`
- **상태**: 완료
- DefaultPawnClass = ACNCameraPawn
- PlayerControllerClass = ACNPlayerController
- HUDClass = ACNHUD

### 1.2 ACNCameraPawn - COMPLETE
- **파일**: `WaveChess/Core/ACNCameraPawn.h/cpp`
- **상태**: 완료 (GDD 1.2 "자유 회전/줌" 요구사항 충족)
- WASD 패닝, 마우스 휠 줌(부드러운 보간), 자유 마우스 룩, R/T 스냅 회전(90도)
- EnhancedInput 기반, SpringArm+Camera 구조

### 1.3 ACNPlayerController - COMPLETE
- **파일**: `WaveChess/Core/ACNPlayerController.h/cpp`
- **상태**: 완료
- 마우스 클릭 → 보드 좌표 변환 → Subsystem 브로드캐스트
- 호버 감지 (매 프레임 레이캐스트)
- OnBoardCellClicked/Hovered/Unhovered 이벤트

### 1.4 ACNHUD - COMPLETE
- **파일**: `WaveChess/Core/ACNHUD.h/cpp`
- **상태**: 완료
- HUD 위젯 생성, TurnManager 바인딩

### 1.5 CNGameplayTags - COMPLETE
- **파일**: `WaveChess/Core/CNGameplayTags.h/cpp`
- **상태**: 완료 (12개 네이티브 태그)
- Faction: Ally, Enemy
- State: Dead
- Event: WaveHit, MoveComplete, KillEnemy, MoveAction
- Data: Damage, Heal

### 1.6 UCNWaveChessSubsystem - COMPLETE
- **파일**: `WaveChess/Core/UCNWaveChessSubsystem.h/cpp`
- **상태**: 완료 (중앙 허브)
- TurnManager, WaveReactionQueue 소유/생성
- 유닛 스폰/관리/제거
- 입력 브로드캐스트 릴레이
- DamageGE/HealGE 참조 관리

---

## 2. 보드 시스템 (GDD 4장) - 100%

### 2.1 ACNBoard - COMPLETE
- **파일**: `WaveChess/Board/ACNBoard.h/cpp`
- **상태**: 완료
- 6x3 그리드 (FCNBoardConfig: NumRows=6, NumCols=3, CellSize=100cm)
- 셀별 StaticMeshComponent + MaterialInstanceDynamic
- 좌표 변환: GridToWorld, WorldToGrid, CoordToIndex, IndexToCoord
- 점유 관리: SetOccupant, ClearOccupant, IsOccupied, GetOccupant
- 하이라이트: None/Selected/Movable/Danger (색상 매핑)
- 벽: InstancedStaticMesh (4면 N/S/E/W)
- 인접 좌표: GetAdjacentCoords (4방향)

### 2.2 CNBoardTypes - COMPLETE
- **파일**: `WaveChess/Board/CNBoardTypes.h`
- **상태**: 완료
- FCNGridCoord (Row, Col, 연산자, Hash)
- FCNCellData (Coord, Terrain, Passable, Occupant, Highlight, Mesh, DynMaterial)
- FCNBoardConfig (전체 보드 설정)
- ECNTerrainType::Normal (확장 가능)
- ECNHighlightType (None/Selected/Movable/Danger)

### GDD 대비 누락 사항
- [x] 6x3 보드 ✅
- [x] 외곽 벽 ✅
- [x] 좌표 체계 (행, 열) ✅
- [ ] 보드와 벽 사이의 "파동이 이동할 수 있는 약간의 공간" - 파동 시스템 구현 시 필요
- [ ] 벽의 파동 반사 물리 - 파동 시스템에서 구현 필요

---

## 3. 유닛 시스템 (GDD 5장) - 85%

### 3.1 ACNUnit - COMPLETE
- **파일**: `WaveChess/Unit/ACNUnit.h/cpp`
- **상태**: 완료
- APawn + IAbilitySystemInterface
- SkeletalMeshComponent (BP에서 설정)
- UCNAbilitySystemComponent 소유
- 보드 배치: PlaceOnBoard, MoveToCoord, RelocateToCoord, RemoveFromBoard
- 방향: SetFacingDir (Up/Down/Left/Right → Yaw 변환)
- 사망: Dead 태그 → OnUnitDeath 델리게이트
- 팩션: IsAlly/IsEnemy 쿼리

### 3.2 UCNUnitDefinition - COMPLETE
- **파일**: `WaveChess/Unit/UCNUnitDefinition.h/cpp`
- **상태**: 완료 (DataAsset 구조)
- UnitID, UnitName, AbilitySet, UnitTags
- PrimaryDataAsset 기반

### 3.3 UCNUnitAnimInstance - COMPLETE
- **파일**: `WaveChess/Unit/UCNUnitAnimInstance.h/cpp`
- **상태**: 완료 (최소 구현)
- bIsMoving, FacingDirection 동기화

### GDD 대비 체크리스트
- [x] 아군 6 + 적 6 = 12유닛 지원 ✅
- [x] ATK, DEF, HP 3가지 스탯 ✅
- [x] 4방향 바라보기 ✅ (Up/Down/Left/Right)
- [x] 게임 시작 시 기본 방향 (아군↑, 적↓) ✅
- [x] 사망 시 보드 즉시 제거 ✅
- [ ] 구체적 유닛 6종 설계 (GDD 12장) - **미설계**
- [ ] 스킬/패시브 구체적 효과 - **미구현** (GA 베이스만 존재)
- [ ] 유닛 획득/선택 시스템 - **미구현**

---

## 4. GAS (Gameplay Ability System) - 90%

### 4.1 UCNAbilitySystemComponent - COMPLETE (Stub)
- **파일**: `WaveChess/GAS/UCNAbilitySystemComponent.h/cpp`
- 확장용 빈 래퍼 (의도적 설계)

### 4.2 UCNUnitAttributeSet - COMPLETE
- **파일**: `WaveChess/GAS/UCNUnitAttributeSet.h/cpp`
- 전투 스탯: HP, MaxHP, ATK, DEF
- 메타 어트리뷰트: IncomingDamage, IncomingHeal
- PreAttributeChange: HP 클램핑
- PostGameplayEffectExecute: 데미지/힐 처리 + Dead 태그 부여

### 4.3 UCNAbilitySet - COMPLETE
- **파일**: `WaveChess/GAS/UCNAbilitySet.h/cpp`
- Lyra/AirGAS 패턴 (AttributeSet → GE → GA 순서)
- GiveToAbilitySystem/RemoveFromAbilitySystem

### 4.4 UCNGameplayAbility (Base) - COMPLETE
- **파일**: `WaveChess/GAS/Abilities/UCNGameplayAbility.h/cpp`
- 유틸리티: GetOwnerUnit, GetBoard, GetOwnerAttributeSet
- 데미지 계산: CalculateDamage(ATK, DEF) = max(1, ATK-DEF)
- GE 적용: ApplyDamageToTarget, ApplyHealToTarget (SetByCaller)

### 4.5 UCNGameplayAbility_MoveAction - COMPLETE
- **파일**: `WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction.h/cpp`
- **상태**: 완전 구현 (463줄, 가장 복잡한 GA)
- 이동 대상 선택 → 이동 애니메이션 → 논리적 이동 → 방향 선택
- ClassifyMove: MoveToEmpty / AttackKill / AttackSurvive / SwapAlly
- 포스트 이동 이벤트: MoveComplete, KillEnemy

### 4.6 UCNGA_Passive - COMPLETE (Stub)
- **파일**: `WaveChess/GAS/Abilities/UCNGA_Passive.h/cpp`
- BP에서 ActivateAbility 오버라이드 필요
- 트리거: MoveComplete 또는 KillEnemy (BP에서 설정)

### 4.7 UCNGA_WaveReaction - COMPLETE (Stub)
- **파일**: `WaveChess/GAS/Abilities/UCNGA_WaveReaction.h/cpp`
- BP에서 ActivateAbility 오버라이드 필요
- 트리거: WaveHit 이벤트

### 4.8 AbilityTasks - COMPLETE
- **UCNAbilityTask_WaitBoardInput**: 보드 입력 대기 + 유효 좌표 필터링
- **UCNAbilityTask_MoveUnit**: 부드러운 이동 보간 (EaseInOut)

---

## 5. 턴 시스템 (GDD 6장) - 90%

### 5.1 UCNTurnManager - COMPLETE (WavePhase 스텁)
- **파일**: `WaveChess/Turn/UCNTurnManager.h/cpp`
- **상태**: MovePhase 완전 구현, WavePhase는 auto-complete 스텁
- 턴 교대: Ally 선공, 이후 교대 (GDD 6.1 충족)
- 페이즈: MovePhase → WavePhase → 턴 종료 (GDD 6.2 충족, 단 WavePhase 내부 미구현)
- 입력 스텝: SelectUnit → (GA가 MoveTarget/Facing 처리) → WaveAim(미구현)
- 매치 결과: AllyWin / EnemyWin / TurnLimitLoss
- ConfirmUnitSelection → MoveAction GA 활성화 → OnMoveActionComplete → CheckMatchResult

### 5.2 CNTurnTypes - COMPLETE
- **파일**: `WaveChess/Turn/CNTurnTypes.h`
- ECNTurnPhase, ECNInputStep, ECNMatchResult, ECNMoveResult
- FCNMoveOutcome, FCNTurnState
- 모든 델리게이트 정의

### GDD 대비 체크리스트
- [x] 턴 교대 (아군 선공) ✅
- [x] 이동 페이즈: 유닛 선택 → 이동 → 방향 지정 ✅
- [x] 이동 완료 후 패시브 발동 (이벤트 전송) ✅
- [ ] 파동 페이즈: 파동 스폰 → 각도 지정 → 발사 → 히트 기록 → 소멸 - **미구현**
- [ ] 파동 소멸 후 반응 해석 순차 발동 연결 - Queue 인프라만 존재
- [x] 턴 종료 → 상대 턴 ✅
- [x] 매치 종료 판정 ✅

---

## 6. 이동 규칙 (GDD 7장) - 100%

모든 이동 규칙이 `UCNGameplayAbility_MoveAction`에 구현됨:

- [x] 상하좌우 1칸 이동 ✅
- [x] 빈 칸 이동 ✅ (ExecuteMoveToEmpty)
- [x] 이동 공격 - 적 처치 시 칸 차지 ✅ (ExecuteAttackMove → AttackKill)
- [x] 이동 공격 - 적 생존 시 제자리 ✅ (ExecuteAttackMove → AttackSurvive)
- [x] 아군 위치 교체 ✅ (ExecuteSwapMove)
- [x] 이동 후 방향 재지정 ✅ (FinishWithFacing)
- [x] 보드 밖 이동 불가 (유효 좌표 필터링) ✅
- [x] 적 처치 시 패시브 이벤트 ✅ (FirePostMoveEvents)

---

## 7. 데미지 계산 (GDD 8장) - 100%

- [x] 피해량 = ATK - DEF (최소 1) ✅ (`UCNGameplayAbility::CalculateDamage`)
- [x] SetByCaller GE 파이프라인 ✅
- [x] 메타 어트리뷰트 처리 (IncomingDamage/IncomingHeal) ✅
- [x] HP 0 → Dead 태그 → 보드 제거 ✅

---

## 8. 파동 시스템 (GDD 9장) - 5% *** 최우선 구현 대상 ***

**현재 상태**: 인프라(WaveReactionQueue)만 존재. 파동의 물리적 이동/반사/굴절/충돌 시뮬레이션은 전혀 미구현.

### 필요한 구현 목록

| 항목 | GDD 절 | 상태 | 설명 |
|------|--------|------|------|
| 파동 스폰 | 9.1 | 미구현 | 벽 위 랜덤 포인트에서 파동 생성 |
| 파동 발사 UI | 9.2 | 미구현 | 360도 자유 각도 조준 + 발사 |
| 파동 물리 이동 | 9.2 | 미구현 | 자유각도 직선 이동 시뮬레이션 |
| 벽 반사 | 9.4 | 미구현 | 입사각=반사각, 히트카운트 소모 없음 |
| 유닛 굴절 | 9.5 | 미구현 | 방향별 벽면 생성 (↑↓=가로벽, ←→=세로벽) |
| 평행 진입 관통 | 9.5 | 미구현 | 방향 변화 없이 관통, 반응은 발동 |
| 셀 단위 충돌 판정 | 9.6 | 미구현 | 파동 경로선이 셀 영역 교차 시 히트 |
| 히트 카운트 | 9.7 | 미구현 | 3회 유닛 충돌 → 소멸 |
| 동일 유닛 중복 히트 | 9.8 | 미구현 | 같은 유닛 여러 번 히트 가능 |
| 순환 경로 소멸 | 9.9 | 미구현 | 같은 위치+방향 반복 시 소멸 |
| 벽 모서리 반사 | 16.2 | 미구현 | X,Y 모두 반전 |
| 동시 셀 경계 | 16.2 | 미구현 | 진행 방향 기준 우선 판정 |

### 예상 클래스 구조
```
WaveChess/Wave/
  ACNWaveProjectile.h/cpp       -- 파동 액터 (비주얼 + 시뮬레이션)
  UCNWaveSimulator.h/cpp        -- 파동 물리 시뮬레이션 (순수 로직)
  UCNWaveAimComponent.h/cpp     -- 360도 조준 UI/입력 처리
  UCNAbilityTask_WaitWaveAim.h/cpp -- 조준 입력 대기 AbilityTask
  UCNGameplayAbility_WaveAction.h/cpp -- 파동 페이즈 GA
  CNWaveTypes.h                 -- 확장 (기존 파일에 추가)
```

---

## 9. 반응 해석 시스템 (GDD 10장) - 70%

### 구현 완료
- [x] UCNWaveReactionQueue 큐 구조 ✅
- [x] 히트 기록 저장 (FCNWaveHitEntry: HitUnit, HitOrder) ✅
- [x] 순차 발동 (ProcessQueue: HitOrder 정렬 → HandleGameplayEvent) ✅
- [x] 사망 유닛 스킵 ✅ (IsDead 체크)
- [x] 처리 완료 후 Dead 유닛 정리 ✅
- [x] OnQueueProcessingComplete → TurnManager.EndTurn 연결 ✅

### 미구현
- [ ] 파동 시뮬레이션에서 큐로 히트 기록 전달 - 파동 시스템 미구현으로 불가
- [ ] 반응 발동 중 유닛 위치 이동 처리 (GDD 16.3) - 스킬 구현 후 검증 필요
- [ ] 양측 동시 전멸 시 공격 측 우선 판정 (GDD 16.3) - 검증 필요

---

## 10. 승리/패배 조건 (GDD 11장) - 100%

- [x] 적 전멸 → AllyWin ✅
- [x] 아군 전멸 → EnemyWin ✅
- [x] 턴 제한 초과 → TurnLimitLoss ✅
- [x] CheckMatchResult 매 이동/반응 후 호출 ✅

---

## 11. 유닛 설계 (GDD 12장) - 0%

- [ ] 구체적 유닛 6종 설계 (공격형/방어형/지원형/유틸형)
- [ ] 각 유닛별 스탯 밸런싱 (ATK+DEF+HP 총합 유사)
- [ ] 스킬 (파동 반응) 구체적 효과 설계
- [ ] 패시브 특성 설계
- [ ] UCNUnitDefinition DataAsset 인스턴스 생성
- [ ] UCNAbilitySet DataAsset 인스턴스 생성
- [ ] GameplayEffect 블루프린트 생성 (GE_Damage, GE_Heal, 스탯 초기화 GE)
- [ ] GameplayAbility 블루프린트 서브클래스 생성

---

## 12. PvE 시스템 (GDD 14장) - 0%

- [ ] 스테이지 데이터 구조
- [ ] 스테이지별 적 유닛 구성표
- [ ] 스테이지별 턴 제한
- [ ] 적 AI 행동 로직
- [ ] 스테이지 보상 시스템
- [ ] 스테이지 해금 조건
- [ ] 난이도 곡선

---

## 13. AI 시스템 - 0%

- [ ] 적 턴 행동 결정 로직
- [ ] 유닛 선택 AI
- [ ] 이동 방향 결정 AI
- [ ] 파동 발사 각도 결정 AI
- [ ] 난이도별 AI 레벨 (초반: 랜덤, 중반: 전략적, 후반: 적응형)

---

## 14. UI/UX - 20%

### 구현 완료
- [x] UCNUW_WaveChessHUD (루트 위젯 컨테이너) ✅
- [x] UCNUW_TurnFlow (턴 정보 텍스트 표시) ✅

### 미구현
- [ ] 유닛 HP 바/스탯 표시
- [ ] 유닛 정보 패널
- [ ] 파동 조준 UI (360도 각도 표시)
- [ ] 파동 궤적 프리뷰
- [ ] 히트 기록 시각화
- [ ] 메커니즘 발동 연출
- [ ] 매치 결과 화면
- [ ] 스테이지 선택 화면
- [ ] 유닛 선택/편성 화면

---

## 15. 비주얼/VFX/애니메이션 - 0%

- [ ] 유닛 3D 모델 및 애니메이션
- [ ] 파동 비주얼 이펙트 (궤적, 반사, 굴절)
- [ ] 데미지 이펙트
- [ ] 힐 이펙트
- [ ] 사망 이펙트
- [ ] 보드 테마/비주얼
- [ ] 카메라 연출 (파동 추적 등)

---

## 블루프린트 에셋 생성 필요 목록

코드에서 `TSubclassOf`, `Blueprintable`, `EditDefaultsOnly`로 참조하는 에셋들:

| 에셋 | 타입 | 용도 | 상태 |
|------|------|------|------|
| BP_Board | ACNBoard 서브클래스 | 보드 메시/머티리얼 설정 | 미생성 |
| BP_Unit_Base | ACNUnit 서브클래스 | 유닛 메시 설정 | 미생성 |
| BP_GameMode | ACNGameMode 서브클래스 | HUDWidgetClass 설정 | 미생성 |
| WBP_WaveChessHUD | UCNUW_WaveChessHUD 서브클래스 | BindWidget 레이아웃 | 미생성 |
| GE_Damage | UGameplayEffect | SetByCaller 데미지 | 미생성 |
| GE_Heal | UGameplayEffect | SetByCaller 힐 | 미생성 |
| GE_InitStats_* | UGameplayEffect | 유닛별 스탯 초기화 | 미생성 |
| DA_AbilitySet_* | UCNAbilitySet | 유닛별 GA/GE/AS 번들 | 미생성 |
| DA_UnitDef_* | UCNUnitDefinition | 유닛별 정의 | 미생성 |
| GA_Passive_* | UCNGA_Passive | 유닛별 패시브 | 미생성 |
| GA_WaveReaction_* | UCNGA_WaveReaction | 유닛별 파동 반응 | 미생성 |

---

## 구현 우선순위 (권장)

### Phase 1: 파동 시스템 (최우선)
게임의 핵심 차별화 요소. 이것 없이는 프로토타입 테스트 불가.
1. 파동 시뮬레이터 (물리 로직)
2. 파동 조준 + 발사 (입력/UI)
3. TurnManager WavePhase 연결
4. 파동 비주얼 (기본)

### Phase 2: 콘텐츠 + 블루프린트
파동 시스템 완성 후 실제 플레이 가능한 프로토타입 구성.
1. GE_Damage/GE_Heal 블루프린트 생성
2. 유닛 6종 기획 + DataAsset 생성
3. GA_WaveReaction/GA_Passive 블루프린트 구현
4. 기본 유닛 메시 (임시라도)

### Phase 3: AI + PvE
플레이어블 프로토타입을 PvE 구조로 확장.
1. 적 AI 기본 행동 로직
2. 스테이지 데이터 구조
3. 스테이지 1~3 설계

### Phase 4: UI/UX + 폴리시
1. 유닛 HP 바, 정보 패널
2. 파동 궤적 프리뷰
3. 매치 결과 화면
4. VFX/카메라 연출