# System: WaveReactionQueue (파동 반응 큐)

> **한줄 요약**: 파동 시뮬레이션의 히트 기록을 수집한 뒤, HitOrder 순으로 정렬하여 GAS HandleGameplayEvent를 동기 발동하는 큐 시스템.

---

## 1. 관련 소스 파일

| 파일 | 경로 |
|------|------|
| CNWaveTypes.h | `Source/CN/WaveChess/Wave/CNWaveTypes.h` |
| UCNWaveReactionQueue.h | `Source/CN/WaveChess/Wave/UCNWaveReactionQueue.h` |
| UCNWaveReactionQueue.cpp | `Source/CN/WaveChess/Wave/UCNWaveReactionQueue.cpp` |

---

## 2. 데이터 구조

### FCNWaveHitEntry (CNWaveTypes.h)

파동이 유닛을 히트한 개별 기록을 나타내는 구조체.

| 필드 | 타입 | 설명 |
|------|------|------|
| `HitUnit` | `TObjectPtr<ACNUnit>` | 히트된 유닛. nullptr이면 EnqueueHit에서 무시됨 |
| `HitOrder` | `int32` | 히트 순서 (0부터 시작). 파동 진행 중 누적되며, ProcessQueue에서 오름차순 정렬 기준으로 사용 |

---

## 3. UCNWaveReactionQueue 상세

`UObject` 기반 클래스. `UCNWaveChessSubsystem`이 소유(Outer)하며, Subsystem의 `Initialize()`에서 `NewObject<UCNWaveReactionQueue>(this)`로 생성된다.

### 3.1 소유/생성 관계

```
UCNWaveChessSubsystem (WorldSubsystem)
  +-- [소유] UCNTurnManager
  +-- [소유] UCNWaveReactionQueue  <-- NewObject로 생성, Outer = Subsystem
```

- Subsystem `Deinitialize()` 시 nullptr 처리로 정리됨
- Subsystem에서 `GetWaveReactionQueue()` 로 외부 접근 가능

### 3.2 SetCurrentTurnFaction

```cpp
void SetCurrentTurnFaction(FGameplayTag InFactionTag);
```

- **용도**: 현재 턴 진영 태그(`TAG_CN_Faction_Ally` 또는 `TAG_CN_Faction_Enemy`) 설정
- **호출 시점**: `ProcessQueue()` 호출 전에 반드시 호출 필요
- 현재 코드에서는 내부 변수 `CurrentTurnFaction`에 저장만 하며, ProcessQueue 로직에서 직접 참조하지는 않음 (향후 확장 포인트)

### 3.3 EnqueueHit

```cpp
void EnqueueHit(const FCNWaveHitEntry& Entry);
```

- **파동 시뮬레이션 측에서 호출**하여 히트 기록을 큐에 등록
- `Entry.HitUnit`이 nullptr이면 Warning 로그 후 무시
- 유효한 엔트리만 내부 `TArray<FCNWaveHitEntry> Queue`에 추가

### 3.4 ProcessQueue 전체 흐름

```cpp
void ProcessQueue();
```

처리 단계:

```
1. HitOrder 기준 오름차순 정렬
   Queue.Sort([](A, B) { return A.HitOrder < B.HitOrder; })

2. 큐 순회 (for each Entry)
   +-- ShouldSkipEntry 체크
   |   +-- HitUnit == nullptr  --> 스킵
   |   +-- HitUnit->IsDead()   --> 스킵 (GDD 16장: 사망 유닛 메커니즘 스킵)
   |
   +-- FGameplayEventData 구성
   |   +-- EventTag = TAG_CN_Event_WaveHit
   |   +-- Target = Entry.HitUnit
   |   +-- EventMagnitude = (float)Entry.HitOrder
   |
   +-- HandleGameplayEvent 동기 호출
       Entry.HitUnit->GetASC()->HandleGameplayEvent(TAG_CN_Event_WaveHit, &Payload)

3. Dead 유닛 일괄 정리
   UCNWaveChessSubsystem::RemoveDeadUnits()
   - ActiveUnits에서 IsDead() 유닛 제거
   - RemoveFromBoard() 호출

4. 큐 비우기
   Queue.Empty()

5. 완료 델리게이트 브로드캐스트
   OnQueueProcessingComplete.Broadcast()
```

**핵심 특성**:
- **동기 실행**: HandleGameplayEvent는 동기 호출이므로 히트 순서가 보장됨
- **사망 전파**: 앞선 히트에서 유닛이 사망하면, 뒤의 히트에서 ShouldSkipEntry가 true를 반환하여 자동 스킵
- **일괄 정리**: 개별 히트마다가 아닌, 전체 큐 처리 완료 후 한 번에 Dead 유닛 정리

### 3.5 ClearQueue

```cpp
void ClearQueue();
```

- `Queue.Empty()` + `CurrentTurnFaction` 초기화
- 큐를 처리하지 않고 폐기할 때 사용

### 3.6 GetQueueSize

```cpp
int32 GetQueueSize() const;
```

- 현재 큐에 적재된 엔트리 수 반환 (`Queue.Num()`)

### 3.7 OnQueueProcessingComplete 델리게이트

```cpp
UPROPERTY(BlueprintAssignable)
FCNOnQueueProcessingComplete OnQueueProcessingComplete;
```

- `DECLARE_DYNAMIC_MULTICAST_DELEGATE` (파라미터 없음)
- `ProcessQueue()` 완료 시 브로드캐스트
- BP에서도 바인딩 가능 (BlueprintAssignable)

---

## 4. TurnManager와의 연동

### 바인딩 설정 (Subsystem::Initialize)

```cpp
WaveReactionQueue->OnQueueProcessingComplete.AddDynamic(
    TurnManager, &UCNTurnManager::OnReactionQueueComplete);
```

### 흐름

```
[파동 시뮬레이션 완료]
  --> WaveReactionQueue::ProcessQueue()
    --> 히트 순서대로 HandleGameplayEvent 발동
    --> Dead 유닛 정리
    --> OnQueueProcessingComplete.Broadcast()
      --> UCNTurnManager::OnReactionQueueComplete()
        --> 턴 종료 처리 (EndTurn)
```

### 해제 (Subsystem::Deinitialize)

```cpp
WaveReactionQueue->OnQueueProcessingComplete.RemoveDynamic(
    TurnManager, &UCNTurnManager::OnReactionQueueComplete);
```

---

## 5. GDD 매핑

### GDD 10장: 순차 발동

- **기획**: 파동이 히트한 순서대로 스킬이 순차적으로 발동되어야 함
- **구현**: `HitOrder` 기준 정렬 후 동기 `HandleGameplayEvent` 호출로 순서 보장

### GDD 16장: 사망 유닛 스킵

- **기획**: 이미 사망한 유닛의 남은 메커니즘(스킬 발동 등)은 스킵해야 함
- **구현**: `ShouldSkipEntry()` 에서 `IsDead()` 체크, true이면 해당 엔트리 건너뜀

---

## 6. 파동 시스템 연동 방법

파동 시뮬레이션 구현체가 이 클래스에 히트 기록을 전달하는 방법:

### 단계별 흐름

```
1. Subsystem에서 WaveReactionQueue 획득
   UCNWaveReactionQueue* Queue = Subsystem->GetWaveReactionQueue();

2. 현재 턴 진영 설정
   Queue->SetCurrentTurnFaction(CurrentFactionTag);

3. 파동 시뮬레이션 실행 중 히트 발생 시마다 EnqueueHit 호출
   FCNWaveHitEntry Entry;
   Entry.HitUnit = HitTargetUnit;     // 히트된 ACNUnit
   Entry.HitOrder = HitSequenceIndex; // 0부터 시작하는 히트 순서
   Queue->EnqueueHit(Entry);

4. 파동 시뮬레이션 완전 종료 후 ProcessQueue 호출
   Queue->ProcessQueue();
   // 이후 OnQueueProcessingComplete 델리게이트가 자동으로
   // TurnManager::OnReactionQueueComplete를 호출하여 턴 종료
```

### 주의사항

- **EnqueueHit는 파동 진행 중 호출**, ProcessQueue는 파동 완전 소멸 후 1회 호출
- HitOrder는 파동 시뮬에서 부여하는 값이며, 동일 파동이 여러 유닛을 순차적으로 히트할 때 0, 1, 2, ... 로 증가
- ProcessQueue 내부에서 정렬하므로 EnqueueHit 호출 순서는 중요하지 않음
- ProcessQueue 호출 시 내부적으로 큐가 비워지므로, 다음 턴에서는 새로 EnqueueHit부터 시작

---

## 7. 로그 카테고리

- `LogCNWaveQueue` (static, cpp 내부 정의)
- 주요 로그:
  - 큐 처리 시작 + 엔트리 수
  - 사망 유닛 스킵
  - 이벤트 발송 (유닛명 + HitOrder)
  - 큐 처리 완료
