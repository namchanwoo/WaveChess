# System_MoveAction - 이동 액션 시스템 기술 문서

**최종 갱신**: 2026-03-28

**대상 코드**: `WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction`, AbilityTask 2종, Passive/WaveReaction GA

---

## 1. 시스템 개요

TurnManager가 유닛 선택 후 GameplayEvent로 활성화하는 이동 GA로, AbilityTask 체인을 통해 **이동 대상 선택 -> 보간 이동 -> 논리 이동(빈칸/공격/교체) -> 방향 선택 -> 패시브 발행 -> TurnManager 통보** 전체 흐름을 단일 GA 인스턴스 내에서 처리한다.

---

## 2. 전체 플로우 다이어그램

```
TurnManager::ConfirmUnitSelection(Unit)
  |
  |  GameplayEvent: TAG_CN_Event_MoveAction
  |  (ASC->HandleGameplayEvent)
  v
UCNGameplayAbility_MoveAction::ActivateAbility
  |
  |  1) 유효 이동 대상 계산 (인접 4방향)
  |  2) 하이라이트 (유닛=Selected, 인접=Movable)
  |  3) WaitBoardInput("WaitMoveTarget") 시작
  |
  v
[대기] 플레이어가 이동 대상 셀 클릭
  |
  |  OnMoveTargetClicked
  |  1) PendingMoveTarget 저장
  |  2) 이동 방향으로 유닛 회전
  |  3) 이전 WaitBoardInput 종료
  |  4) 하이라이트 클리어
  |  5) MoveUnit AbilityTask 시작 (보간 이동)
  |
  v
[보간 이동] EaseInOut 보간, MoveDuration(0.5초)
  |
  |  OnMoveAnimComplete
  |  1) ExecuteLogicalMove (보드 점유, 데미지 등)
  |  2) 방향 선택 하이라이트 (유닛=Selected, 인접=Movable)
  |  3) WaitBoardInput("WaitFacing") 시작
  |
  v
[대기] 플레이어가 방향 셀 클릭
  |
  |  OnFacingClicked
  |  1) 클릭 좌표 -> ECNFacingDir 변환
  |  2) 하이라이트 클리어
  |  3) FinishWithFacing 호출
  |
  v
FinishWithFacing
  |  1) 유닛 방향 설정 (SetFacingDir)
  |  2) FirePostMoveEvents (MoveComplete, KillEnemy)
  |  3) Subsystem->RemoveDeadUnits()
  |  4) K2_EndAbility()
  |  5) TurnManager->OnMoveActionComplete(CachedMoveOutcome)
  |
  v
TurnManager::OnMoveActionComplete
  |  1) TurnState에 MoveOutcome 저장
  |  2) OnMoveExecuted 브로드캐스트
  |  3) 승패 조기 체크
  |  4) 파동 페이즈로 전환
```

---

## 3. UCNGameplayAbility_MoveAction 상세

### 3.1 클래스 설정

| 항목 | 값 |
|------|-----|
| **부모 클래스** | `UCNGameplayAbility` |
| **인스턴싱** | `InstancedPerExecution` |
| **트리거 태그** | `TAG_CN_Event_MoveAction` (`CN.Event.MoveAction`) |
| **트리거 소스** | `GameplayEvent` |
| **헤더** | `WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction.h` |
| **구현** | `WaveChess/GAS/Abilities/UCNGameplayAbility_MoveAction.cpp` |

### 3.2 멤버 변수

| 변수 | 타입 | 용도 |
|------|------|------|
| `MoveDuration` | `float` (0.5f) | 보간 이동 시간 (BP 조정 가능, `EditDefaultsOnly`) |
| `PendingMoveTarget` | `FCNGridCoord` | 선택된 이동 목표 좌표 |
| `OriginalCoord` | `FCNGridCoord` | 이동 전 원래 좌표 (공격 실패 시 복귀용) |
| `CachedMoveOutcome` | `FCNMoveOutcome` | 논리 이동 결과 (FinishWithFacing에서 사용) |
| `ActiveBoardInputTask` | `UCNAbilityTask_WaitBoardInput*` | 현재 활성 보드 입력 태스크 (교체 시 이전 태스크 종료용) |

### 3.3 ActivateAbility

1. `GetOwnerUnit()`, `GetBoard()` 유효성 검사 (실패 시 `K2_EndAbility`)
2. Subsystem에서 `DamageGEClass`, `HealGEClass` 참조 복사 (미설정 시에만)
3. `OriginalCoord` 저장 (공격 실패 시 복귀 기준점)
4. 유효 이동 대상 계산: `Board->GetAdjacentCoords(Mover->GetGridCoord())` -- 인접 4방향
5. 하이라이트 설정:
   - 유닛 셀 = `ECNHighlightType::Selected`
   - 인접 셀 = `ECNHighlightType::Movable`
6. `WaitBoardInput("WaitMoveTarget", ValidTargets)` 생성 + 델리게이트 바인딩 + 활성화

### 3.4 이동 대상 선택 콜백

#### OnMoveTargetClicked(Coord)
1. `PendingMoveTarget = Coord` 저장
2. 이동 방향으로 유닛 회전 (`CoordToFacingDir` -> `SetFacingDir`)
3. `ActiveBoardInputTask->EndTask()` (이전 입력 태스크 종료)
4. 하이라이트 전체 클리어
5. `UCNAbilityTask_MoveUnit::MoveUnit()` 생성 -> `OnMoveFinished` 바인딩 -> 활성화

#### OnMoveTargetHovered(Coord)
- 호버된 셀을 `ECNHighlightType::Selected`로 변경 (이동 프리뷰)

#### OnMoveTargetUnhovered(Coord)
- 호버 이탈 셀을 `ECNHighlightType::Movable`로 복원

### 3.5 이동 애니메이션 완료 콜백

#### OnMoveAnimComplete()
1. `ExecuteLogicalMove(PendingMoveTarget)` 호출 (보드 점유 갱신, 데미지 등)
2. 유닛의 **실제 현재 좌표** 기준 인접 셀 계산 (공격 실패 시 원래 위치에 있으므로)
3. 방향 선택 하이라이트: 유닛=Selected, 인접=Movable
4. `WaitBoardInput("WaitFacing", FacingOptions)` 생성 -> 델리게이트 바인딩 -> 활성화

### 3.6 논리 이동 실행 (ExecuteLogicalMove)

`ClassifyMove()`로 이동 유형을 판별한 뒤 분기 실행:

#### ClassifyMove(Mover, TargetCoord, Board) -> ECNMoveResult

| 조건 | 결과 |
|------|------|
| 유효하지 않은 좌표 | `Invalid` |
| 대상 셀 비어있음 (`!Occupant`) | `MoveToEmpty` |
| 점유자가 ACNUnit이 아님 | `Invalid` |
| 점유자가 같은 진영 | `SwapAlly` |
| 점유자가 적 진영 | `AttackKill` (초기값, 실제 Kill/Survive는 ExecuteAttackMove에서 결정) |
#### ExecuteMoveToEmpty(Mover, TargetCoord)
- `Mover->MoveToCoord(TargetCoord)` 호출 (점유 갱신 포함)
- 결과: `ECNMoveResult::MoveToEmpty`

#### ExecuteAttackMove(Mover, Defender, TargetCoord)
1. 양측 `UCNUnitAttributeSet` 획득
2. 데미지 계산: `CalculateDamage(ATK, DEF)` (ATK - DEF, 최소 1)
3. `ApplyDamageToTarget(Defender, Damage)` (SetByCaller GE 적용)
4. **Kill 분기** (`Defender->IsDead()`):
   - `Defender->RemoveFromBoard()` (보드에서 제거)
   - `Mover->MoveToCoord(TargetCoord)` (적 자리 차지)
   - 결과: `AttackKill`, `bKilledTarget = true`
5. **Survive 분기**:
   - Mover의 논리 위치는 OriginalCoord에 유지
   - `ExecuteLogicalMove`에서 시각 위치도 `Board->GridToWorld(OriginalCoord)`로 복귀
   - 결과: `AttackSurvive`, `bKilledTarget = false`

#### ExecuteSwapMove(Mover, SwapTarget, TargetCoord)
1. `Board->ClearOccupant(MoverCoord)` -- Mover 점유 해제
2. `Board->ClearOccupant(TargetCoord)` -- SwapTarget 점유 해제
3. `Mover->RelocateToCoord(TargetCoord)` -- Mover 재배치
4. `SwapTarget->RelocateToCoord(MoverCoord)` -- SwapTarget 재배치
5. `Board->SetOccupant(TargetCoord, Mover)` -- Mover 새 점유 등록
6. `Board->SetOccupant(MoverCoord, SwapTarget)` -- SwapTarget 새 점유 등록
7. 결과: `SwapAlly`

> 순서가 중요: 양측 Unoccupy -> 양측 Relocate -> 양측 Re-occupy (충돌 방지)

### 3.7 방향 선택 페이즈

#### OnFacingClicked(Coord)
1. `CoordToFacingDir(Coord, Mover->GetGridCoord(), Facing)` -- 유닛 현재 좌표 기준 방향 계산
2. 변환 실패 시 무시 (return)
3. 하이라이트 클리어
4. `FinishWithFacing(Facing)` 호출

#### OnFacingHovered(Coord)
- 호버된 셀을 `Selected`로 변경

#### OnFacingUnhovered(Coord)
- 유닛 자신의 셀이 아닌 경우 `Movable`로 복원

#### CoordToFacingDir(ClickedCoord, TargetCoord, OutDir)
- DeltaRow/DeltaCol 계산으로 4방향 매핑:
  - `(-1, 0)` = Up, `(+1, 0)` = Down, `(0, -1)` = Left, `(0, +1)` = Right
- `(0, 0)` (자기 셀 클릭) = 현재 방향 유지
- 그 외 = false 반환 (무시)

### 3.8 FinishWithFacing(Facing)

1. `Mover->SetFacingDir(Facing)` -- 최종 방향 설정
2. `FirePostMoveEvents(Mover, CachedMoveOutcome)` -- 패시브 이벤트 발행
3. `Subsystem->RemoveDeadUnits()` -- Dead 상태 유닛 정리
4. `K2_EndAbility()` -- GA 종료
5. `TurnMgr->OnMoveActionComplete(CachedMoveOutcome)` -- TurnManager에 결과 전달

> K2_EndAbility가 OnMoveActionComplete **이전에** 호출됨 -- GA가 먼저 정리된 후 턴 전환 진행

### 3.9 FirePostMoveEvents(Mover, Outcome)

| 이벤트 | 태그 | 조건 | Payload |
|--------|------|------|---------|
| 이동 완료 | `TAG_CN_Event_MoveComplete` | 항상 | Instigator=Mover, Target=Mover |
| 적 처치 | `TAG_CN_Event_KillEnemy` | `Outcome.bKilledTarget == true` | Instigator=Mover, Target=Defender |

두 이벤트 모두 Mover의 ASC를 통해 `HandleGameplayEvent`로 발행되며, 해당 유닛에 부여된 Passive GA를 트리거한다.

### 3.10 ActiveBoardInputTask 관리

- 이동 대상 선택 태스크와 방향 선택 태스크를 **순차적으로** 사용
- `OnMoveTargetClicked`에서 이전 태스크를 `EndTask()`로 명시적 종료 후 nullptr 할당
- 이후 `OnMoveAnimComplete`에서 새 태스크 생성
- 동시에 2개의 입력 태스크가 활성화되는 상황 방지
---

## 4. AbilityTask 상세

### 4.1 UCNAbilityTask_WaitBoardInput

| 항목 | 값 |
|------|-----|
| **헤더** | `WaveChess/GAS/Tasks/UCNAbilityTask_WaitBoardInput.h` |
| **구현** | `WaveChess/GAS/Tasks/UCNAbilityTask_WaitBoardInput.cpp` |
| **부모** | `UAbilityTask` |

#### 팩토리
```cpp
static UCNAbilityTask_WaitBoardInput* WaitBoardInput(
    UGameplayAbility* OwningAbility,
    FName TaskInstanceName,
    const TArray<FCNGridCoord>& InValidCoords);
```
- `InValidCoords`: 유효 좌표 필터. 비어있으면 모든 좌표 통과.

#### 동작 원리
1. **Activate**: `UCNWaveChessSubsystem`의 3개 브로드캐스트 구독
   - `OnBoardCellClicked` -> `HandleBoardCellClicked`
   - `OnBoardCellHovered` -> `HandleBoardCellHovered`
   - `OnBoardCellUnhovered` -> `HandleBoardCellUnhovered`
2. **이벤트 수신**: `IsCoordValid(Coord)` 필터링 후 통과 시 GA로 브로드캐스트
   - `ShouldBroadcastAbilityTaskDelegates()` 체크 포함
3. **OnDestroy**: 3개 핸들 모두 `Remove()` 정리

#### 출력 델리게이트

| 델리게이트 | 파라미터 | 용도 |
|------------|----------|------|
| `OnCellClicked` | `FCNGridCoord` | 유효 셀 클릭 |
| `OnCellHovered` | `FCNGridCoord` | 유효 셀 호버 진입 |
| `OnCellUnhovered` | `FCNGridCoord` | 유효 셀 호버 이탈 |

#### IsCoordValid 로직
- `ValidCoords`가 비어있으면 항상 `true`
- 비어있지 않으면 `ValidCoords.Contains(Coord)`로 체크

### 4.2 UCNAbilityTask_MoveUnit

| 항목 | 값 |
|------|-----|
| **헤더** | `WaveChess/GAS/Tasks/UCNAbilityTask_MoveUnit.h` |
| **구현** | `WaveChess/GAS/Tasks/UCNAbilityTask_MoveUnit.cpp` |
| **부모** | `UAbilityTask` |
| **Tick** | `bTickingTask = true` |

#### 팩토리
```cpp
static UCNAbilityTask_MoveUnit* MoveUnit(
    UGameplayAbility* OwningAbility,
    FName TaskInstanceName,
    ACNUnit* InUnit,
    FVector InTargetLocation,
    float InDuration = 1.0f);
```
- `Duration`은 `FMath::Max(0.01f, InDuration)`으로 최소값 보장

#### 보간 로직 (TickTask)
1. `ElapsedTime += DeltaTime`
2. `Alpha = Clamp(ElapsedTime / Duration, 0, 1)`
3. `EasedAlpha = FMath::InterpEaseInOut(0, 1, Alpha, 2.0)` -- 2차 EaseInOut
4. `NewLocation = Lerp(StartLocation, TargetLocation, EasedAlpha)`
5. `Alpha >= 1.0f` 도달 시:
   - 최종 위치 정확히 스냅
   - `OnMoveFinished.Broadcast()`
   - `EndTask()`

#### bIsMoving 관리
- `Activate()`: `MovingUnit->SetIsMoving(true)`
- `OnDestroy()`: `MovingUnit->SetIsMoving(false)`
- GA가 도중 취소되어도 OnDestroy에서 반드시 해제
---

## 5. UCNGA_Passive

| 항목 | 값 |
|------|-----|
| **헤더** | `WaveChess/GAS/Abilities/UCNGA_Passive.h` |
| **구현** | `WaveChess/GAS/Abilities/UCNGA_Passive.cpp` |
| **부모** | `UCNGameplayAbility` |
| **클래스 속성** | `Abstract`, `Blueprintable` |
| **인스턴싱** | `InstancedPerExecution` |

### 트리거 설정
- C++에서는 트리거를 **설정하지 않음** -- BP 서브클래스에서 AbilityTrigger 설정
- 예상 사용 태그:
  - 이동 완료 패시브: `CN.Event.MoveComplete`
  - 적 처치 패시브: `CN.Event.KillEnemy`

### BP 확장 포인트
- `ActivateAbility`를 BP에서 오버라이드하여 구체적 패시브 효과 구현
- 부모의 `GetOwnerUnit()`, `GetBoard()`, `CalculateDamage()`, `ApplyDamageToTarget()`, `ApplyHealToTarget()` 등 헬퍼 사용 가능

---

## 6. UCNGA_WaveReaction

| 항목 | 값 |
|------|-----|
| **헤더** | `WaveChess/GAS/Abilities/UCNGA_WaveReaction.h` |
| **구현** | `WaveChess/GAS/Abilities/UCNGA_WaveReaction.cpp` |
| **부모** | `UCNGameplayAbility` |
| **클래스 속성** | `Abstract`, `Blueprintable` |
| **인스턴싱** | `InstancedPerExecution` |

### 트리거 설정
- C++에서 설정:
  - 태그: `TAG_CN_Event_WaveHit` (`CN.Event.WaveHit`)
  - 소스: `GameplayEvent`
- `InstancedPerExecution`: 동일 유닛이 여러 번 파동 히트를 받아도 각각 독립 인스턴스로 발동

### BP 확장 포인트
- `ActivateAbility`를 BP에서 오버라이드하여 구체적 파동 반응 스킬 구현

---

## 7. GDD 7장 (이동 규칙)과 코드 매핑

### 7.1 기본 이동 (GDD 7.1)

| GDD 규칙 | 코드 대응 |
|-----------|-----------|
| 상하좌우 1칸 | `Board->GetAdjacentCoords()` -- ActivateAbility에서 인접 4방향만 ValidTargets로 제공 |
| 자신의 유닛 중 1개 | TurnManager가 `ConfirmUnitSelection()`에서 진영 체크 후 GA 활성화 |
| 턴당 1회 (필수) | GA 완료 후 `TurnMgr->OnMoveActionComplete()`로 턴 진행, 재호출 불가 |
| 이동 후 방향 별도 지정 | `OnMoveAnimComplete`에서 `WaitBoardInput("WaitFacing")`으로 별도 방향 선택 |

### 7.2 빈 칸으로 이동 (GDD 7.2)

| GDD 규칙 | 코드 대응 |
|-----------|-----------|
| 비어있으면 이동 완료 | `ClassifyMove` -> `MoveToEmpty` -> `ExecuteMoveToEmpty()` |
| 보드 밖 이동 불가 | `GetAdjacentCoords()`가 보드 내 좌표만 반환, `WaitBoardInput`이 필터링 |

코드 위치: `ExecuteMoveToEmpty()` (MoveAction.cpp:344-353)

### 7.3 적군이 있는 칸으로 이동 (GDD 7.3)

| GDD 규칙 | 코드 대응 |
|-----------|-----------|
| ATK - DEF = 피해량 (최소 1) | `CalculateDamage(ATK, DEF)` (UCNGameplayAbility 베이스) |
| 적 HP 차감 | `ApplyDamageToTarget(Defender, Damage)` (SetByCaller GE) |
| 적 HP <= 0 -> 사망, 보드에서 제거 | `Defender->IsDead()` -> `RemoveFromBoard()` + `Mover->MoveToCoord(TargetCoord)` |
| 적 생존 -> 아군 제자리 유지 | `AttackSurvive` 분기 -> `SetActorLocation(GridToWorld(OriginalCoord))` |
| 적 처치 시 패시브 발동 | `FirePostMoveEvents` -> `TAG_CN_Event_KillEnemy` 이벤트 발행 |

코드 위치: `ExecuteAttackMove()` (MoveAction.cpp:355-391)

### 7.4 아군이 있는 칸으로 이동 (GDD 7.4)

| GDD 규칙 | 코드 대응 |
|-----------|-----------|
| 두 유닛 위치 교체 | `ExecuteSwapMove()` -- ClearOccupant x2 -> RelocateToCoord x2 -> SetOccupant x2 |
| 교체된 아군 방향 유지 | SwapTarget에 대해 `SetFacingDir` 호출 없음 |
| 이동한 유닛만 방향 재지정 | Mover만 방향 선택 페이즈 진입 (`WaitFacing`) |

코드 위치: `ExecuteSwapMove()` (MoveAction.cpp:393-413)
---

## 8. 상태 전이 흐름 (TurnManager InputStep 연동)

```
[TurnManager]                          [MoveAction GA]
     |
     |  ECNInputStep::SelectUnit
     |  (플레이어가 유닛 클릭)
     |
     v
ConfirmUnitSelection(Unit)
     |  SetInputStep(None)
     |  GameplayEvent -> MoveAction
     |                                      |
     |                                 ActivateAbility
     |                                      |
     |                                 [WaitMoveTarget]
     |                                      |
     |                           (내부적으로 입력 관리)
     |                           InputStep은 None 유지
     |                                      |
     |                              OnMoveTargetClicked
     |                                      |
     |                              [MoveUnit 보간]
     |                                      |
     |                             OnMoveAnimComplete
     |                                      |
     |                           ExecuteLogicalMove
     |                                      |
     |                              [WaitFacing]
     |                                      |
     |                             OnFacingClicked
     |                                      |
     |                             FinishWithFacing
     |                                      |
     |                              K2_EndAbility
     |                                      |
     v                                      |
OnMoveActionComplete(Outcome) <-------------+
     |
     |  TurnState.MoveOutcome = Outcome
     |  OnMoveExecuted.Broadcast(Outcome)
     |  CheckMatchResult()
     |
     v
AdvanceThroughWaveStubs()
     |
     v
  [다음 턴 or 매치 종료]
```

**핵심 설계 결정**: TurnManager는 `InputStep::None`으로 설정한 뒤 GA에 입력 관리를 완전히 위임한다. GA는 AbilityTask 체인(`WaitBoardInput` x2, `MoveUnit` x1)으로 비동기 입력을 처리하고, 완료 시 동기적으로 `OnMoveActionComplete()`을 직접 호출하여 턴 진행을 재개한다.

---

## 9. 의존 관계 요약

### 이 시스템이 사용하는 외부 클래스

| 클래스 | 용도 |
|--------|------|
| `UCNGameplayAbility` | 베이스 GA (유닛/보드 접근 헬퍼, 데미지/힐 유틸) |
| `ACNUnit` | 이동 주체, `MoveToCoord`, `RelocateToCoord`, `RemoveFromBoard`, `SetFacingDir`, `IsDead`, `IsAlly` |
| `ACNBoard` | 보드 점유 관리, `GetAdjacentCoords`, `ClearOccupant`, `SetOccupant`, `GridToWorld`, 하이라이트 |
| `UCNUnitAttributeSet` | ATK/DEF 스탯 읽기 |
| `UCNWaveChessSubsystem` | DamageGE/HealGE 참조, `RemoveDeadUnits()`, 입력 브로드캐스트 제공 |
| `UCNTurnManager` | `OnMoveActionComplete()` 호출로 턴 진행 통보 |
| `CNGameplayTags` | `TAG_CN_Event_MoveAction`, `TAG_CN_Event_MoveComplete`, `TAG_CN_Event_KillEnemy`, `TAG_CN_Event_WaveHit` |

### 이 시스템이 발행하는 GameplayEvent

| 태그 | 발행 시점 | 트리거 대상 |
|------|-----------|-------------|
| `CN.Event.MoveComplete` | FinishWithFacing 내 | UCNGA_Passive 서브클래스 (이동 완료 패시브) |
| `CN.Event.KillEnemy` | FinishWithFacing 내, 적 처치 시 | UCNGA_Passive 서브클래스 (적 처치 패시브) |

### 이 시스템을 트리거하는 GameplayEvent

| 태그 | 발행자 | 시점 |
|------|--------|------|
| `CN.Event.MoveAction` | UCNTurnManager | ConfirmUnitSelection 시 |
