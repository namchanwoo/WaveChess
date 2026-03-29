# System_UI - Wave Chess UI 시스템

## 시스템 개요

TurnManager의 턴/페이즈/입력 단계 상태를 실시간 텍스트로 표시하는 디버그 HUD 위젯 시스템.

---

## 위젯 계층 구조

```
ACNHUD (C++ HUD 클래스)
  └─ UCNUW_WaveChessHUD (루트 HUD 위젯, BP 서브클래스 필요)
       └─ WBP_TurnFlow : UCNUW_TurnFlow (턴 플로우 서브 위젯, BP 서브클래스 필요)
            ├─ Txt_TurnInfo     : UTextBlock  (턴 번호 + 진영)
            ├─ Txt_Phase        : UTextBlock  (현재 페이즈)
            ├─ Txt_InputStep    : UTextBlock  (입력 단계 안내)
            └─ Txt_SelectedUnit : UTextBlock  (선택된 유닛 이름)
```

---

## UCNUW_WaveChessHUD

### 파일 위치

- 헤더: `Source/CN/WaveChess/UI/UCNUW_WaveChessHUD.h`
- 소스: `Source/CN/WaveChess/UI/UCNUW_WaveChessHUD.cpp`

### 클래스 선언

```cpp
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_WaveChessHUD : public UUserWidget
```

- `Abstract`: C++ 직접 인스턴스 불가, BP 서브클래스 필수
- `Blueprintable`: BP에서 상속 가능

### BindWidget

| 이름 | 타입 | 설명 |
|------|------|------|
| `WBP_TurnFlow` | `UCNUW_TurnFlow*` | 턴 플로우 서브 위젯. BP에서 배치 필수 |

### Public API

| 메서드 | 시그니처 | 설명 |
|--------|----------|------|
| `BindToTurnManager` | `void BindToTurnManager(UCNTurnManager* InTurnManager)` | TurnManager를 서브 위젯에 전파. `WBP_TurnFlow->BindToTurnManager()` 호출 |

- `BlueprintCallable`, `Category = "CN|UI"`
- ACNHUD에서 위젯 생성 후 호출하는 진입점

### BP에서 설정해야 할 항목

1. `UCNUW_WaveChessHUD`를 상속하는 Widget Blueprint 생성
2. 디자이너에서 `UCNUW_TurnFlow`를 상속한 위젯을 배치하고 이름을 `WBP_TurnFlow`로 설정
3. ACNHUD에서 이 BP 위젯 클래스를 참조하여 CreateWidget + AddToViewport

---

## UCNUW_TurnFlow

### 파일 위치

- 헤더: `Source/CN/WaveChess/UI/UCNUW_TurnFlow.h`
- 소스: `Source/CN/WaveChess/UI/UCNUW_TurnFlow.cpp`

### 클래스 선언

```cpp
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_TurnFlow : public UUserWidget
```

### BindWidget 목록

| 이름 | 타입 | 표시 내용 |
|------|------|-----------|
| `Txt_TurnInfo` | `UTextBlock*` | 턴 번호 + 진영 (예: `Turn 1 [ ALLY ]`) |
| `Txt_Phase` | `UTextBlock*` | 현재 페이즈 (예: `MOVE PHASE`, `WAVE PHASE`) |
| `Txt_InputStep` | `UTextBlock*` | 입력 단계 안내 (예: `>> Select a Unit`) |
| `Txt_SelectedUnit` | `UTextBlock*` | 선택된 유닛 이름 (예: `Unit: BP_Warrior_C_0`) |

### 캐시 참조

| 이름 | 타입 | 설명 |
|------|------|------|
| `CachedTurnManager` | `UCNTurnManager*` | 바인딩된 TurnManager 참조 (UPROPERTY) |

### BindToTurnManager - 델리게이트 바인딩

`BindToTurnManager(UCNTurnManager* InTurnManager)` 호출 시:

1. 기존 `CachedTurnManager`가 있으면 5개 델리게이트 모두 `RemoveDynamic`
2. `CachedTurnManager = InTurnManager` 갱신
3. 새 TurnManager가 유효하면 5개 델리게이트 `AddDynamic`
4. `RefreshAll()` 호출로 즉시 UI 갱신

| TurnManager 델리게이트 | 콜백 메서드 | 델리게이트 타입 |
|------------------------|-------------|-----------------|
| `OnPhaseChanged` | `OnPhaseChanged(ECNTurnPhase, ECNTurnPhase)` | `FCNOnPhaseChanged` |
| `OnInputStepChanged` | `OnInputStepChanged(ECNInputStep)` | `FCNOnInputStepChanged` |
| `OnTurnStarted` | `OnTurnStarted(FGameplayTag, int32)` | `FCNOnTurnStarted` |
| `OnMatchEnded` | `OnMatchEnded(ECNMatchResult)` | `FCNOnMatchEnded` |
| `OnUnitSelectedForTurn` | `OnUnitSelected(ACNUnit*)` | `FCNOnUnitSelectedForTurn` |

### NativeDestruct - 언바인딩

```cpp
void NativeDestruct()
{
    BindToTurnManager(nullptr);  // 모든 델리게이트 해제
    Super::NativeDestruct();
}
```

`nullptr`을 전달하면 `BindToTurnManager` 내부에서 기존 바인딩이 전부 `RemoveDynamic`되므로 안전하게 정리됨.

### RefreshAll - UI 갱신 로직

`FCNTurnState`를 `CachedTurnManager->GetTurnState()`로 읽어 4개 텍스트 블록을 동기 갱신.

**분기 흐름:**

1. `CachedTurnManager == nullptr` --> `"[No TurnManager]"` 표시 후 리턴
2. `CurrentPhase == None` (매치 미시작) --> `"[Match Not Started]"`, 나머지 비움
3. `CurrentPhase == MatchOver` --> `"=== MATCH OVER ==="` (노란색), 나머지 비움
4. 일반 상태 --> 4개 텍스트 블록 모두 갱신

### 색상 매핑

#### 팩션별 (Txt_TurnInfo)

| 조건 | 텍스트 | 색상 (LinearColor) |
|------|--------|---------------------|
| 아군 턴 (`IsAllyTurn() == true`) | `Turn N [ ALLY ]` | `(0.2, 0.8, 1.0)` -- 하늘색 |
| 적 턴 (`IsAllyTurn() == false`) | `Turn N [ ENEMY ]` | `(1.0, 0.3, 0.3)` -- 빨간색 |
| 매치 종료 | `=== MATCH OVER ===` | `(1.0, 1.0, 0.2)` -- 노란색 |

#### 페이즈별 (Txt_Phase)

| ECNTurnPhase | 텍스트 | 색상 |
|--------------|--------|------|
| `MovePhase` | `MOVE PHASE` | `(0.3, 1.0, 0.3)` -- 초록색 |
| `WavePhase` | `WAVE PHASE` | `(1.0, 0.6, 0.2)` -- 주황색 |
| 기타 | (비움) | -- |

#### 입력 단계별 (Txt_InputStep)

| ECNInputStep | 텍스트 | 색상 |
|--------------|--------|------|
| `SelectUnit` | `>> Select a Unit` | `(1.0, 1.0, 0.3)` -- 노란색 |
| `SelectMoveTarget` | `>> Select Move Target` | `(0.3, 1.0, 0.3)` -- 초록색 |
| `SelectFacing` | `>> Select Facing Direction` | `(0.2, 1.0, 0.6)` -- 청록색 |
| `WaveAim` | `>> Aim Wave` | `(1.0, 0.6, 0.2)` -- 주황색 |
| `None` | `(processing...)` | `(0.5, 0.5, 0.5)` -- 회색 |

### 각 콜백 동작

| 콜백 | 트리거 | 동작 |
|-------|--------|------|
| `OnPhaseChanged` | TurnManager 페이즈 전환 | `RefreshAll()` |
| `OnInputStepChanged` | TurnManager 입력 단계 전환 | `RefreshAll()` |
| `OnTurnStarted` | 새 턴 시작 | `RefreshAll()` |
| `OnMatchEnded` | 매치 종료 | `RefreshAll()` |
| `OnUnitSelected` | 유닛 선택/해제 | `Txt_SelectedUnit`만 직접 갱신 (Unit 유효하면 이름 표시, nullptr이면 비움) |

**참고:** `OnUnitSelected`만 `RefreshAll()`을 호출하지 않고 `Txt_SelectedUnit` 하나만 갱신한다. 나머지 4개 콜백은 모두 `RefreshAll()`로 전체 갱신.

---

## TurnManager 연동 방식

### 데이터 흐름

```
UCNWaveChessSubsystem
  └─ UCNTurnManager (소유, NewObject 생성)
       ├─ FCNTurnState (런타임 스냅샷)
       └─ 7개 델리게이트 브로드캐스트

ACNHUD
  └─ UCNUW_WaveChessHUD (CreateWidget)
       └─ BindToTurnManager(TurnManager)  <-- Subsystem 또는 GameMode에서 호출
            └─ UCNUW_TurnFlow::BindToTurnManager(TurnManager)
                 └─ 5개 델리게이트 AddDynamic
                 └─ RefreshAll() (초기 상태 즉시 반영)
```

### 상태 읽기 방식

- `CachedTurnManager->GetTurnState()` 로 `FCNTurnState` 구조체 참조
- `FCNTurnState` 멤버: `CurrentFaction`, `CurrentPhase`, `CurrentInputStep`, `TurnNumber`, `SelectedUnit`
- `CachedTurnManager->IsAllyTurn()` 으로 아군 턴 여부 판단

### 구독하는 TurnManager 델리게이트 (5/7개 사용)

| 사용함 | 델리게이트 | 용도 |
|:------:|-----------|------|
| O | `OnPhaseChanged` | 페이즈 텍스트 갱신 |
| O | `OnInputStepChanged` | 입력 단계 텍스트 갱신 |
| O | `OnTurnStarted` | 턴 번호/진영 갱신 |
| O | `OnMatchEnded` | 매치 종료 표시 |
| O | `OnUnitSelectedForTurn` | 선택 유닛 이름 표시 |
| X | `OnMatchStarted` | 미사용 (RefreshAll이 None 상태 처리) |
| X | `OnMoveExecuted` | 미사용 (이동 결과는 별도 UI 필요) |

---

## 네이밍 컨벤션

| 접두사 | 대상 | 예시 |
|--------|------|------|
| `CNUW_` | UUserWidget C++ 클래스 | `UCNUW_WaveChessHUD`, `UCNUW_TurnFlow` |
| `WBP_` | BindWidget 서브 위젯 변수명 | `WBP_TurnFlow` |
| `Txt_` | UTextBlock BindWidget 변수명 | `Txt_TurnInfo`, `Txt_Phase` |

- C++ 클래스 파일명에도 `U` 접두사 포함: `UCNUW_WaveChessHUD.h`
- BP 위젯 서브클래스 이름 권장: `WBP_WaveChessHUD`, `WBP_TurnFlow`

---

## 미구현 UI 목록

현재 TurnFlow 텍스트 HUD만 구현됨. 아래는 향후 필요한 UI 요소:

| UI 요소 | 설명 | 우선순위 |
|---------|------|----------|
| HP 바 | 유닛 머리 위 체력 바 (WorldSpace 또는 WidgetComponent) | 높음 |
| 유닛 정보 패널 | 선택 유닛의 스탯/어빌리티 상세 정보 | 높음 |
| 파동 조준 UI | WaveAim 단계에서 발사 각도/범위 시각화 | 중간 (WavePhase 구현 후) |
| 이동 범위 표시 | 선택 유닛의 유효 이동 셀 하이라이트 (보드 시각화) | 높음 |
| 이동 결과 표시 | 공격/스왑/처치 결과 팝업 또는 로그 | 중간 |
| 턴 타이머 | 턴 제한 시간 표시 (있을 경우) | 낮음 |
| 매치 결과 화면 | 승/패/턴 제한 초과 결과 전체 화면 | 중간 |
| 미니맵 | 보드 전체 상황 축소 표시 | 낮음 |

---

## BP에서 설정해야 할 위젯 구조

### 1단계: TurnFlow 위젯 BP 생성

1. `UCNUW_TurnFlow`를 부모로 Widget Blueprint 생성 (예: `WBP_TurnFlow`)
2. 디자이너에서 4개 `UTextBlock` 배치:
   - `Txt_TurnInfo` -- 턴 번호 + 진영 표시용
   - `Txt_Phase` -- 페이즈 표시용
   - `Txt_InputStep` -- 입력 단계 안내용
   - `Txt_SelectedUnit` -- 선택 유닛 이름용
3. 이름이 정확히 일치해야 `BindWidget`이 동작함

### 2단계: HUD 위젯 BP 생성

1. `UCNUW_WaveChessHUD`를 부모로 Widget Blueprint 생성 (예: `WBP_WaveChessHUD`)
2. 디자이너에서 1단계의 `WBP_TurnFlow` 위젯을 배치
3. 이름을 `WBP_TurnFlow`로 설정

### 3단계: HUD에서 위젯 생성

1. `ACNHUD` (또는 GameMode/PlayerController)에서 `WBP_WaveChessHUD` 클래스를 `CreateWidget`
2. `AddToViewport()`
3. `BindToTurnManager(TurnManager)` 호출

---

## 의존성 요약

| 이 클래스가 | 의존하는 대상 |
|------------|---------------|
| `UCNUW_WaveChessHUD` | `UCNUW_TurnFlow`, `UCNTurnManager` |
| `UCNUW_TurnFlow` | `UCNTurnManager`, `CNTurnTypes.h` (enum/struct), `ACNUnit`, `UTextBlock` |
