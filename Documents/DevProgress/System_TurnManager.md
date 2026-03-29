# System_TurnManager - 턴 매니저 기술 문서

**최종 갱신**: 2026-03-28

**소스 파일**:
- `WaveChess/Turn/UCNTurnManager.h/cpp`
- `WaveChess/Turn/CNTurnTypes.h`

**관련 GDD**: 6장 (턴 구조), 11장 (승리/패배 조건)

---

## 1. 시스템 개요

6x3 턴제 전략 게임의 턴 상태머신으로, 페이즈 전환(MovePhase/WavePhase), 진영 교대, 승패 판정, Confirm 패턴 API를 제공한다.

---

## 2. 상태 머신 다이어그램

### 2.1 Phase 전이 (ECNTurnPhase)

```
[None] --- StartMatch() ---> [MovePhase] --- OnMoveActionComplete() ---> [WavePhase]
                                  ^                                          |
                                  |                                   OnReactionQueueComplete()
                                  |                                          |
                                  |                                          v
                                  +<-------- EndTurn() / BeginTurn() ------ (턴 종료)

                              (매치 종료 시)
                              [MovePhase or WavePhase] --- EndMatch() ---> [MatchOver]
```

전이 트리거 요약:
- `None -> MovePhase`: StartMatch() 내부의 BeginTurn()
- `MovePhase -> WavePhase`: OnMoveActionComplete() -> AdvanceThroughWaveStubs()
- `WavePhase -> MovePhase`: OnReactionQueueComplete() -> EndTurn() -> BeginTurn()
- `* -> MatchOver`: CheckMatchResult()가 None이 아닌 값 반환 시

### 2.2 InputStep 전이 (ECNInputStep)

```
턴 시작
  |
  v
[SelectUnit] --- ConfirmUnitSelection() ---> [None] (GA 내부에서 입력 관리)
                                                |
                               GA 내부: SelectMoveTarget -> SelectFacing
                                                |
                                       OnMoveActionComplete()
                                                |
                                                v
                                         [None] (WavePhase)
                                                |
                             (파동 구현 시 WaveAim으로 전이 예정)
                                                |
                                                v
                                    OnReactionQueueComplete()
                                                |
                                                v
                                        BeginTurn() -> [SelectUnit] (다음 턴)
```

핵심 포인트:
- `SelectUnit`은 TurnManager가 직접 관리
- `SelectMoveTarget`, `SelectFacing`은 GA(MoveAction) 내부의 AbilityTask가 관리 (TurnManager의 InputStep과 무관하게 동작)
- `WaveAim`은 미구현 (파동 시스템 구현 시 활성화 예정)

---

## 3. 데이터 구조

### 3.1 ECNTurnPhase

| 값 | 의미 |
|----|------|
| `None` | 매치 시작 전 초기 상태 |
| `MovePhase` | 이동 페이즈 - 유닛 선택, 이동, 방향 지정, 패시브 발동 |
| `WavePhase` | 파동 페이즈 - 파동 스폰, 조준, 시뮬레이션, 반응 해석 |
| `MatchOver` | 매치 종료 (승/패/턴 제한 초과) |

### 3.2 ECNInputStep

| 값 | 의미 | 관리 주체 |
|----|------|-----------|
| `None` | 입력 대기 아님 (GA 활성 중 또는 비활성) | TurnManager |
| `SelectUnit` | 유닛 선택 대기 | TurnManager (HandleBoardCellClicked) |
| `SelectMoveTarget` | 이동 목표 셀 선택 대기 | GA 내부 (AbilityTask) |
| `SelectFacing` | 바라보는 방향 선택 대기 | GA 내부 (AbilityTask) |
| `WaveAim` | 파동 발사 각도 선택 대기 (미구현) | 추후 GA 또는 TurnManager |

### 3.3 ECNMatchResult

| 값 | 의미 | 판정 조건 |
|----|------|-----------|
| `None` | 매치 진행 중 (결과 미확정) | - |
| `AllyWin` | 아군 승리 | 적 유닛 전멸 (EnemyCount == 0) |
| `EnemyWin` | 적 승리 | 아군 유닛 전멸 (AllyCount == 0) |
| `TurnLimitLoss` | 턴 제한 초과 패배 | TurnNumber >= TurnLimit (TurnLimit > 0) |

### 3.4 ECNMoveResult

| 값 | 의미 |
|----|------|
| `Invalid` | 이동 불가 (기본값) |
| `MoveToEmpty` | 빈 셀로 이동 성공 |
| `AttackKill` | 적 공격 -> 처치 -> 해당 셀 차지 |
| `AttackSurvive` | 적 공격 -> 적 생존 -> 이동 실패 (제자리) |
| `SwapAlly` | 아군과 위치 교체 |

### 3.5 FCNMoveOutcome

이동 실행 결과를 담는 구조체. GA_MoveAction이 생성하여 TurnManager에 전달한다.

| 필드 | 타입 | 역할 |
|------|------|------|
| `Result` | ECNMoveResult | 이동 결과 유형 |
| `MovedUnit` | ACNUnit* | 이동을 수행한 유닛 |
| `TargetUnit` | ACNUnit* | 공격/스왕 대상 유닛 (빈 칸 이동 시 nullptr) |
| `DamageDealt` | float | 적용된 데미지 (공격 시) |
| `bKilledTarget` | bool | 대상 처치 여부 |

### 3.6 FCNTurnState

전체 턴 런타임 스냅샷. TurnManager가 UPROPERTY로 보유하며, GetTurnState()로 외부 읽기 전용 접근을 제공한다.

| 필드 | 타입 | 역할 |
|------|------|------|
| `CurrentFaction` | FGameplayTag | 현재 턴 진영 (TAG_CN_Faction_Ally 또는 TAG_CN_Faction_Enemy) |
| `CurrentPhase` | ECNTurnPhase | 현재 페이즈 |
| `CurrentInputStep` | ECNInputStep | 현재 입력 단계 |
| `TurnNumber` | int32 | 턴 번호 (1부터, 양측 합산 카운트) |
| `TurnLimit` | int32 | 턴 제한 (0 = 무제한) |
| `SelectedUnit` | ACNUnit* | 이번 턴 선택된 유닛 |
| `MoveOutcome` | FCNMoveOutcome | 이번 턴 이동 결과 |

`ResetForNewTurn(NewTurnNumber, NewFaction)` 호출 시 TurnNumber/CurrentFaction 갱신, Phase를 MovePhase로, InputStep을 SelectUnit으로, SelectedUnit/MoveOutcome을 초기화한다.

---

## 4. UCNTurnManager 상세

### 4.1 소유/생성 관계

```
UCNWaveChessSubsystem (GameInstanceSubsystem)
  |
  |-- NewObject<UCNTurnManager>(this)  --> UCNTurnManager
  |-- NewObject<UCNWaveReactionQueue>(this) --> UCNWaveReactionQueue
  |
  +-- WaveReactionQueue->OnQueueProcessingComplete
        .AddDynamic(TurnManager, &OnReactionQueueComplete)
```

- UCNWaveChessSubsystem이 Initialize()에서 TurnManager와 WaveReactionQueue를 NewObject로 생성
- Subsystem이 WaveReactionQueue의 완료 델리게이트를 TurnManager에 바인딩
- TurnManager::Initialize()에서 Subsystem의 OnBoardCellClicked에 구독

### 4.2 StartMatch -> BeginTurn 흐름

```
StartMatch(InTurnLimit)
  |-- TurnState 초기화 (TurnNumber=0, Phase=None, InputStep=None)
  |-- OnMatchStarted.Broadcast()
  +-- BeginTurn()
        |-- TurnNumber 1, Faction = Ally (첫 턴 아군 선공)
        |-- TurnState.ResetForNewTurn(1, Ally)
        |-- SetPhase(MovePhase) -> OnPhaseChanged.Broadcast(None, MovePhase)
        |-- SetInputStep(SelectUnit) -> OnInputStepChanged.Broadcast(SelectUnit)
        +-- OnTurnStarted.Broadcast(Ally, 1)
```

### 4.3 BeginTurn: 팩션 교대, 상태 초기화, 이벤트 발송

- 턴 번호 +1
- 진영 결정: 첫 턴은 Ally, 이후는 GetOpponentFaction() (현재 진영의 반대)
- `TurnState.ResetForNewTurn()` 호출 -> SelectedUnit/MoveOutcome 클리어
- `SetPhase(MovePhase)` -> 페이즈 델리게이트
- `SetInputStep(SelectUnit)` -> 입력 단계 델리게이트
- `OnTurnStarted.Broadcast(Faction, TurnNumber)`

### 4.4 ConfirmUnitSelection: 유닛 검증 -> GA 활성화

```
ConfirmUnitSelection(Unit)
  |-- [검증 1] InputStep == SelectUnit 인지 확인
  |-- [검증 2] Unit != nullptr && !IsDead()
  |-- [검증 3] 현재 턴 진영과 유닛 진영 일치 확인
  |-- TurnState.SelectedUnit = Unit
  |-- OnUnitSelectedForTurn.Broadcast(Unit)
  |-- SetInputStep(None)  // GA가 이후 입력 관리
  +-- ASC->HandleGameplayEvent(TAG_CN_Event_MoveAction, &EventData)
        |
        +-- UCNGA_MoveAction 활성화
```

검증 실패 시:
- ASC nullptr이면 InputStep을 SelectUnit으로 복원 (재선택 허용)
- 그 외 실패는 false 반환 후 InputStep 유지

### 4.5 OnMoveActionComplete: 매치 결과 체크 -> WavePhase 전이

```
OnMoveActionComplete(Outcome)  <-- GA_MoveAction이 직접 호출 (동기)
  |-- TurnState.MoveOutcome = Outcome
  |-- OnMoveExecuted.Broadcast(Outcome)
  |-- CheckMatchResult()
  |     |-- AllyWin/EnemyWin/TurnLimitLoss -> EndMatch(Result) -> return
  |     +-- None -> 계속 진행
  +-- AdvanceThroughWaveStubs()
```

이동 후 패시브로 인한 전멸이 가능하므로, WavePhase 전이 전에 조기 승패 체크를 수행한다.

### 4.6 AdvanceThroughWaveStubs: 현재 스텀 동작

파동 시스템 미구현 상태에서의 WavePhase 자동 통과 처리:

```
AdvanceThroughWaveStubs()
  |-- SetPhase(WavePhase)
  |-- SetInputStep(None)
  +-- Queue = Subsystem->GetWaveReactionQueue()
        |-- Queue != nullptr:
        |     |-- Queue->SetCurrentTurnFaction(CurrentFaction)
        |     +-- Queue->ProcessQueue()
        +-- Queue == nullptr:
              +-- EndTurn()
```

빈 반응 큐에 대해 ProcessQueue()를 호출하면 즉시 OnQueueProcessingComplete -> OnReactionQueueComplete() -> EndTurn()으로 이어진다.

### 4.7 OnReactionQueueComplete: WaveReactionQueue 콜백 -> EndTurn

```
OnReactionQueueComplete()  <-- WaveReactionQueue::OnQueueProcessingComplete에 바인딩
  +-- EndTurn()
```

Subsystem이 Initialize()에서 AddDynamic으로 연결, Deinitialize()에서 RemoveDynamic으로 해제.

### 4.8 EndTurn -> BeginTurn (팩션 교대)

```
EndTurn()
  |-- CheckMatchResult()
  |     |-- AllyWin/EnemyWin/TurnLimitLoss -> EndMatch(Result) -> return
  |     +-- None -> 계속 진행
  +-- BeginTurn()
```

### 4.9 CheckMatchResult 로직

```
CheckMatchResult() const -> ECNMatchResult
  |-- EnemyCount == 0  -> AllyWin
  |-- AllyCount == 0   -> EnemyWin
  |-- TurnLimit > 0 && TurnNumber >= TurnLimit -> TurnLimitLoss
  +-- else -> None
```

판정 우선순위: AllyWin > EnemyWin > TurnLimitLoss

체크 시점:
1. OnMoveActionComplete() - 이동 후 (패시브로 인한 전멸 대응)
2. EndTurn() - 턴 종료 시 (반응 해석 후 전멸 대응)

### 4.10 HandleBoardCellClicked

Subsystem의 OnBoardCellClicked를 구독하여 SelectUnit 단계에서만 동작한다.

```
HandleBoardCellClicked(Coord)
  |-- InputStep != SelectUnit -> return
  |-- Board->GetOccupant(Coord) -> ACNUnit* Unit
  +-- Unit != nullptr -> ConfirmUnitSelection(Unit)
```

### 4.11 GetValidMoveTargets

Board->GetAdjacentCoords()로 인접 4방향 좌표를 모두 반환한다 (빈 셀, 적 유닛, 아군 유닛 모두 이동 가능 대상).

---

## 5. 델리게이트 목록

| 델리게이트 | 시그니처 | 발생 시점 |
|-----------|----------|-----------|
| `OnMatchStarted` | `void()` | StartMatch() 호출 시 |
| `OnMatchEnded` | `void(ECNMatchResult Result)` | EndMatch() 호출 시 |
| `OnTurnStarted` | `void(FGameplayTag Faction, int32 TurnNumber)` | BeginTurn() 완료 시 |
| `OnPhaseChanged` | `void(ECNTurnPhase OldPhase, ECNTurnPhase NewPhase)` | SetPhase() 호출 시 |
| `OnInputStepChanged` | `void(ECNInputStep NewStep)` | SetInputStep() 호출 시 |
| `OnUnitSelectedForTurn` | `void(ACNUnit* Unit)` | ConfirmUnitSelection() 성공 시 |
| `OnMoveExecuted` | `void(FCNMoveOutcome Outcome)` | OnMoveActionComplete() 호출 시 |

모두 DYNAMIC_MULTICAST_DELEGATE이며 BlueprintAssignable이다.

---

## 6. TurnManager <-> MoveAction GA 연동 흐름

```
[TurnManager]                         [GA_MoveAction]
     |                                       |
     | ConfirmUnitSelection(Unit)            |
     |   SetInputStep(None)                  |
     |   ASC->HandleGameplayEvent(           |
     |     TAG_CN_Event_MoveAction)          |
     | ------------------------------------> |
     |                                       | ActivateAbility()
     |                                       |   AbilityTask: WaitBoardInput
     |                                       |   AbilityTask: MoveUnit
     |                                       |   AbilityTask: WaitBoardInput (방향)
     |                                       |   FCNMoveOutcome 생성
     |                                       |
     | <------------------------------------ |
     | OnMoveActionComplete(Outcome)         | EndAbility()
     |   OnMoveExecuted.Broadcast()          |
     |   CheckMatchResult()                  |
     |   AdvanceThroughWaveStubs()           |
```

핵심:
- TurnManager -> GA: `HandleGameplayEvent`로 GA 활성화 (이벤트 트리거)
- GA -> TurnManager: `OnMoveActionComplete()` 직접 호출 (동기)
- GA 활성 중 InputStep은 None (TurnManager는 보드 클릭 무시)
- GA 내부에서 SelectMoveTarget/SelectFacing을 AbilityTask로 독립 관리

---

## 7. TurnManager <-> WaveReactionQueue 연동 흐름

```
[TurnManager]                    [WaveReactionQueue]         [Subsystem]
     |                                  |                        |
     | AdvanceThroughWaveStubs()        |                        |
     |   SetPhase(WavePhase)            |                        |
     |   Queue->SetCurrentTurnFaction() |                        |
     |   Queue->ProcessQueue()          |                        |
     | -------------------------------->|                        |
     |                                  | HitOrder 정렬          |
     |                                  | 각 엔트리 순회:        |
     |                                  |   IsDead -> 스킵       |
     |                                  |   ASC->HandleGameplay  |
     |                                  |     Event(WaveHit)     |
     |                                  | Dead 유닛 정리         |
     |                                  |                        |
     |                                  | OnQueueProcessing      |
     |                                  |   Complete.Broadcast() |
     | <--------------------------------|                        |
     | OnReactionQueueComplete()        |                        |
     |   EndTurn()                      |                        |
```

핵심:
- Subsystem이 Initialize()에서 `OnQueueProcessingComplete.AddDynamic(TurnManager, &OnReactionQueueComplete)` 바인딩
- TurnManager는 WaveReactionQueue를 직접 소유하지 않음 (Subsystem을 통해 접근)
- 현재 스텀 상태에서는 빈 큐이므로 ProcessQueue() -> 즉시 Complete -> EndTurn()

---

## 8. GDD 6장과의 매핑

| GDD 6장 항목 | 구현 상태 | 코드 위치 |
|-------------|-----------|-----------|
| 6.1 턴 교대: 아군 선공, 완전 교대 | 구현 완료 | BeginTurn() |
| 6.2 (1) 유닛 1개 이동 | 구현 완료 | ConfirmUnitSelection() -> GA_MoveAction |
| 6.2 (2) 바라보는 방향 지정 | 구현 완료 | GA_MoveAction 내부 FinishWithFacing |
| 6.2 (3) 파동 발사 1번 | **미구현** (스텀) | AdvanceThroughWaveStubs() |
| 6.3 (1) 유닛 선택 | 구현 완료 | HandleBoardCellClicked -> ConfirmUnitSelection |
| 6.3 (2) 이동 방향 선택 | 구현 완료 | GA_MoveAction AbilityTask |
| 6.3 (3) 바라보는 방향 지정 | 구현 완료 | GA_MoveAction AbilityTask |
| 6.3 (4) 패시브 발동 | 구현 완료 (인프라) | GA_MoveAction::FirePostMoveEvents |
| 6.3 (5) 파동 스폰 | **미구현** | - |
| 6.3 (6) 파동 발사 각도 지정 | **미구현** | ConfirmWaveFire() 스텀만 존재 |
| 6.3 (7) 파동 이동 및 히트 기록 | **미구현** | - |
| 6.3 (8) 파동 소멸 | **미구현** | - |
| 6.3 (9) 반응 해석 순차 발동 | 인프라 완료 | WaveReactionQueue::ProcessQueue() |
| 6.3 (10) 턴 종료 -> 상대 턴 | 구현 완료 | EndTurn() -> BeginTurn() |

---

## 9. WavePhase 구현 시 수정이 필요한 부분

### 9.1 AdvanceThroughWaveStubs() 교체

현재 이 함수가 WavePhase를 자동 통과시키고 있다. 파동 시스템 구현 시 실제 파동 로직으로 교체해야 한다.

**예상 변경 방향**:
```
OnMoveActionComplete()
  -> SetPhase(WavePhase)
  -> 파동 스폰 (보드 외곽 벽 위 랜덤 위치)
  -> SetInputStep(WaveAim)
  -> ConfirmWaveFire()
  -> 파동 시뮬레이션 실행
  -> WaveReactionQueue->EnqueueHit()
  -> WaveReactionQueue->ProcessQueue()
  -> OnReactionQueueComplete() -> EndTurn()
```

### 9.2 ConfirmWaveFire() 구현

현재 InputStep == WaveAim 체크만 존재하는 스텀이다. 파동 발사 후 시뮬레이션 트리거 로직 필요.

### 9.3 ECNInputStep::WaveAim 활성화

현재 WaveAim으로 전이하는 코드가 없다. 파동 스폰 후 SetInputStep(WaveAim) 호출 필요.

### 9.4 OnMoveActionComplete()에서 분기 변경

`AdvanceThroughWaveStubs()` 호출을 실제 파동 페이즈 시작 함수로 교체. 조기 승패 체크(CheckMatchResult)는 유지.

### 9.5 WaveReactionQueue 히트 기록 연결

파동 시뮬레이션이 `EnqueueHit()`로 큐에 데이터 전달하는 파이프라인 필요. 큐->EndTurn 경로는 이미 동작.

### 9.6 AI 턴 파동 발사

적 턴에서 AI가 파동 발사 각도를 결정하는 로직 필요. ConfirmWaveFire()를 AI에서도 호출 가능하도록 설계.

### 9.7 수정 불필요 부분

다음은 파동 시스템 구현 시에도 변경 불필요:
- BeginTurn() / EndTurn() 흐름
- CheckMatchResult() 로직
- OnReactionQueueComplete() -> EndTurn() 경로
- 델리게이트 시그니처
- FCNTurnState 구조 (MoveOutcome은 이동 전용, 파동 결과는 별도 구조체 필요)
- ConfirmUnitSelection() 및 MoveAction GA 연동

---

## 10. 전체 턴 흐름 요약 (1턴 라이프사이클)

```
StartMatch(TurnLimit)
  +-- BeginTurn()  [턴 1, Ally]
        |
        v
  [Phase: MovePhase, InputStep: SelectUnit]
        |
        | (보드 클릭 -> HandleBoardCellClicked)
        v
  ConfirmUnitSelection(Unit)
        | - 유닛 검증
        | - OnUnitSelectedForTurn.Broadcast
        | - SetInputStep(None)
        | - ASC->HandleGameplayEvent(MoveAction)
        v
  [GA_MoveAction 활성]
        | - 이동 목표 선택 (AbilityTask)
        | - 이동 애니메이션 (AbilityTask)
        | - 논리적 이동 처리
        | - 방향 선택 (AbilityTask)
        | - 패시브 이벤트 발송
        | - FCNMoveOutcome 생성
        v
  OnMoveActionComplete(Outcome)
        | - OnMoveExecuted.Broadcast
        | - CheckMatchResult() -> 전멸 시 EndMatch()
        v
  AdvanceThroughWaveStubs()  [Phase: WavePhase]
        | - (현재: 빈 큐 ProcessQueue -> 즉시 완료)
        | - (추후: 파동 스폰 -> 조준 -> 발사 -> 시뮬 -> 반응)
        v
  OnReactionQueueComplete()
        v
  EndTurn()
        | - CheckMatchResult() -> 전멸 시 EndMatch()
        v
  BeginTurn()  [턴 2, Enemy]
        | - GetOpponentFaction() -> Enemy
        | - ResetForNewTurn()
        +-- ... (반복)
```

