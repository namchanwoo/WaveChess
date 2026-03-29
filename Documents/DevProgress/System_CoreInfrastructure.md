# System: Core Infrastructure (코어 인프라)

> **한줄 요약**: Wave Chess 전투 시스템의 기반 클래스들 -- GameMode, PlayerController, HUD, WorldSubsystem, GameplayTags를 포함하며, 입력 라우팅부터 유닛 관리까지 전체 게임 루프의 뼈대를 구성한다.

---

## 1. 관련 소스 파일

| 파일 | 경로 |
|------|------|
| ACNGameMode.h/cpp | `Source/CN/WaveChess/Core/ACNGameMode.h/.cpp` |
| ACNPlayerController.h/cpp | `Source/CN/WaveChess/Core/ACNPlayerController.h/.cpp` |
| ACNHUD.h/cpp | `Source/CN/WaveChess/Core/ACNHUD.h/.cpp` |
| UCNWaveChessSubsystem.h/cpp | `Source/CN/WaveChess/Core/UCNWaveChessSubsystem.h/.cpp` |
| CNGameplayTags.h/cpp | `Source/CN/WaveChess/Core/CNGameplayTags.h/.cpp` |

---

## 2. 전체 아키텍처 (클래스 간 소유/참조 관계)

```
ACNGameMode
  |-- [설정] DefaultPawnClass = ACNCameraPawn
  |-- [설정] PlayerControllerClass = ACNPlayerController
  |-- [설정] HUDClass = ACNHUD

ACNPlayerController (입력 포워더)
  |-- [참조] UCNWaveChessSubsystem (GetWorld()->GetSubsystem)
  |-- [참조] ACNBoard (Subsystem->GetBoard())
  |-- [브로드캐스트] Subsystem->OnBoardCellClicked/Hovered/Unhovered
  |-- [소유] IA_Click (UInputAction)
  |-- [소유] IMC_Click (UInputMappingContext)

ACNHUD
  |-- [생성] UCNUW_WaveChessHUD 위젯
  |-- [참조] UCNWaveChessSubsystem (GetWorld()->GetSubsystem)
  |-- [바인딩] HUDWidget->BindToTurnManager(TurnManager)

UCNWaveChessSubsystem (WorldSubsystem, 통합 API)
  |-- [소유] UCNTurnManager (NewObject, Outer=this)
  |-- [소유] UCNWaveReactionQueue (NewObject, Outer=this)
  |-- [캐시] ACNBoard (CachedBoard, SetBoard로 설정)
  |-- [관리] TArray<ACNUnit*> ActiveUnits
  |-- [설정] DamageGEClass, HealGEClass (에디터 할당)
  |-- [델리게이트] OnBoardCellClicked, OnBoardCellHovered, OnBoardCellUnhovered
  |-- [바인딩] WaveReactionQueue->OnQueueProcessingComplete --> TurnManager::OnReactionQueueComplete
```

---

## 3. ACNGameMode

`AGameModeBase`를 상속하는 최소한의 GameMode. 생성자에서 디폴트 클래스만 설정.

### 디폴트 클래스 목록

| 속성 | 클래스 |
|------|--------|
| `DefaultPawnClass` | `ACNCameraPawn` |
| `PlayerControllerClass` | `ACNPlayerController` |
| `HUDClass` | `ACNHUD` |

---

## 4. ACNPlayerController 상세

마우스 입력을 보드 좌표로 변환하여 Subsystem에 브로드캐스트하는 **얇은 입력 포워더**. 게임 로직은 TurnManager/GA에서 처리.

### 4.1 기본 설정 (생성자)

```cpp
bShowMouseCursor = true;
bEnableClickEvents = true;
```

### 4.2 EnhancedInput 바인딩

**에디터에서 할당하는 UPROPERTY:**

| 속성 | 타입 | 설명 |
|------|------|------|
| `IA_Click` | `UInputAction*` | 클릭 입력 액션 |
| `IMC_Click` | `UInputMappingContext*` | 클릭 입력 매핑 컨텍스트 |

**BeginPlay 흐름:**

```
1. IA_Click, IMC_Click 유효성 체크 (둘 다 있어야 진행)
2. EnhancedInputLocalPlayerSubsystem에 IMC_Click 등록 (Priority=1)
3. EnhancedInputComponent에 IA_Click 바인딩
   --> ETriggerEvent::Started --> OnLeftClickTriggered()
```

### 4.3 OnLeftClickTriggered (클릭 처리)

```
마우스 클릭 발생
  --> GetBoardCoordUnderCursor(Coord)
    --> 성공 시: Subsystem->OnBoardCellClicked.Broadcast(Coord)
    --> 실패 시: 아무 동작 없음
```

### 4.4 UpdateHover (매 틱 호버 갱신)

`PlayerTick(DeltaTime)` 에서 매 틱 호출.

```
매 틱
  --> GetBoardCoordUnderCursor(CurrentCoord)
  |
  +-- 보드 위 히트 성공:
  |   +-- 새로운 셀 진입 (좌표 변경 또는 첫 호버):
  |   |   +-- 이전 셀이 있으면: OnBoardCellUnhovered.Broadcast(LastHoveredCoord)
  |   |   +-- 새 셀: OnBoardCellHovered.Broadcast(CurrentCoord)
  |   |   +-- LastHoveredCoord = CurrentCoord, bIsHovering = true
  |   +-- 같은 셀: 아무 동작 없음
  |
  +-- 보드 밖:
      +-- 이전에 호버 중이었으면: OnBoardCellUnhovered.Broadcast(LastHoveredCoord)
      +-- LastHoveredCoord = (-1,-1), bIsHovering = false
```

### 4.5 GetBoardCoordUnderCursor (레이캐스트 -> 보드 좌표 변환)

```cpp
bool GetBoardCoordUnderCursor(FCNGridCoord& OutCoord) const;
```

```
1. GetHitResultUnderCursor(ECC_Visibility, false, HitResult)
   --> 실패 시 return false
2. Subsystem->GetBoard() 로 보드 획득
   --> nullptr이면 return false
3. Board->WorldToGrid(HitResult.ImpactPoint) 로 월드 좌표 -> 그리드 좌표 변환
4. Board->IsValidCoord(OutCoord) 유효성 체크
   --> 유효하면 return true, 아니면 return false
```

### 4.6 브로드캐스트 이벤트 (Subsystem 델리게이트)

| 이벤트 | 발생 조건 | 파라미터 |
|--------|----------|----------|
| `OnBoardCellClicked` | 보드 위 유효 좌표 클릭 시 | `FCNGridCoord` |
| `OnBoardCellHovered` | 새로운 보드 셀에 마우스 진입 시 | `FCNGridCoord` |
| `OnBoardCellUnhovered` | 보드 셀에서 마우스 이탈 시 | `FCNGridCoord` |

---

## 5. ACNHUD

HUD 위젯 생성 및 TurnManager 바인딩을 담당.

### 설정

| 속성 | 타입 | 설명 |
|------|------|------|
| `HUDWidgetClass` | `TSubclassOf<UCNUW_WaveChessHUD>` | 루트 HUD 위젯 BP 클래스 (에디터에서 할당) |

### BeginPlay 흐름

```
1. HUDWidgetClass 유효성 체크 (미설정 시 Warning 로그 + 생략)
2. GetOwningPlayerController()로 PC 획득
3. CreateWidget<UCNUW_WaveChessHUD>(PC, HUDWidgetClass)
4. HUDWidget->AddToViewport(0)
5. Subsystem에서 TurnManager 획득
6. HUDWidget->BindToTurnManager(TurnManager)
```

### 런타임 상태

| 변수 | 타입 | 설명 |
|------|------|------|
| `HUDWidget` | `TObjectPtr<UCNUW_WaveChessHUD>` | 생성된 HUD 위젯 인스턴스 |

---

## 6. CNGameplayTags

모든 네이티브 GameplayTag를 `CN.` 네임스페이스 하위에 선언/정의.

### 전체 태그 목록

#### 진영 (Faction)

| 태그 | 변수명 | 용도 |
|------|--------|------|
| `CN.Faction.Ally` | `TAG_CN_Faction_Ally` | 아군 진영 식별. SpawnUnit 시 FacingDir 결정, GetUnitsByFaction 필터 |
| `CN.Faction.Enemy` | `TAG_CN_Faction_Enemy` | 적군 진영 식별. SpawnUnit 시 FacingDir 결정, GetUnitsByFaction 필터 |

#### 유닛 상태 (State)

| 태그 | 변수명 | 용도 |
|------|--------|------|
| `CN.State.Dead` | `TAG_CN_State_Dead` | 사망 상태. HP 0 이하 시 부여. IsDead() 판정 기준, ShouldSkipEntry/RemoveDeadUnits에서 사용 |

#### 이벤트 트리거 (Event)

| 태그 | 변수명 | 용도 |
|------|--------|------|
| `CN.Event.WaveHit` | `TAG_CN_Event_WaveHit` | 파동 히트 이벤트. WaveReactionQueue에서 HandleGameplayEvent로 발송, 스킬 GA 트리거 |
| `CN.Event.MoveComplete` | `TAG_CN_Event_MoveComplete` | 이동 완료 이벤트. 패시브 GA 트리거 |
| `CN.Event.KillEnemy` | `TAG_CN_Event_KillEnemy` | 적 처치 이벤트. 패시브 GA 트리거 |
| `CN.Event.MoveAction` | `TAG_CN_Event_MoveAction` | 이동 실행 이벤트. UCNGA_MoveAction 활성화 트리거 |

#### SetByCaller 데이터 (Data)

| 태그 | 변수명 | 용도 |
|------|--------|------|
| `CN.Data.Damage` | `TAG_CN_Data_Damage` | GE_Damage에서 SetByCaller로 데미지 수치 전달 |
| `CN.Data.Heal` | `TAG_CN_Data_Heal` | GE_Heal에서 SetByCaller로 힐 수치 전달 |

---

## 7. UCNWaveChessSubsystem 상세

`UWorldSubsystem` 기반. Wave Chess 전투 규칙의 **통합 API** 역할.

### 7.1 WorldSubsystem 생명주기

#### Initialize

```
1. UCNTurnManager 생성 (NewObject, Outer=this)
2. TurnManager->Initialize(this) 호출
3. UCNWaveReactionQueue 생성 (NewObject, Outer=this)
4. WaveReactionQueue->OnQueueProcessingComplete
     --> TurnManager::OnReactionQueueComplete 바인딩
```

#### Deinitialize

```
1. WaveReactionQueue->OnQueueProcessingComplete
     --> TurnManager::OnReactionQueueComplete 해제
2. TurnManager = nullptr
3. WaveReactionQueue = nullptr
```

### 7.2 소유 객체

| 객체 | 타입 | 접근자 |
|------|------|--------|
| TurnManager | `UCNTurnManager*` | `GetTurnManager()` |
| WaveReactionQueue | `UCNWaveReactionQueue*` | `GetWaveReactionQueue()` |

### 7.3 보드 참조

| 함수 | 설명 |
|------|------|
| `SetBoard(ACNBoard*)` | CachedBoard에 보드 참조 저장 |
| `GetBoard()` | CachedBoard 반환 |

- 외부(레벨 BP 또는 GameMode)에서 보드 액터 스폰 후 `SetBoard()` 호출 필요
- PlayerController의 GetBoardCoordUnderCursor가 이 참조를 사용

### 7.4 유닛 관리

#### SpawnUnit

```cpp
ACNUnit* SpawnUnit(TSubclassOf<ACNUnit> UnitClass, const FCNGridCoord& Coord, FGameplayTag FactionTag);
```

```
1. UnitClass/CachedBoard/World 유효성 체크 (실패 시 Error 로그 + nullptr 반환)
2. World->SpawnActor<ACNUnit>(UnitClass, SpawnParams)
   - SpawnCollisionHandling = AlwaysSpawn
3. FacingDir 자동 결정:
   - TAG_CN_Faction_Ally --> ECNFacingDir::Up
   - 그 외 (Enemy)      --> ECNFacingDir::Down
4. NewUnit->PlaceOnBoard(CachedBoard, Coord, Facing)
5. NewUnit->InitializeAbilities(FactionTag) -- GAS 초기화
6. ActiveUnits.Add(NewUnit)
7. Display 로그 (유닛명, 좌표, 진영)
```

#### GetUnitsByFaction

```cpp
TArray<ACNUnit*> GetUnitsByFaction(FGameplayTag FactionTag) const;
```

- ActiveUnits에서 Dead가 아니고, FactionTag가 일치하는 유닛만 필터링 반환
- `MatchesTagExact` 사용 (하위 태그 불일치)

#### GetAllUnits

```cpp
const TArray<ACNUnit*>& GetAllUnits() const;
```

- `TObjectPtr` -> raw pointer 변환을 위해 `CachedRawUnits` 사용
- nullptr이 아닌 유닛만 포함 (Dead 포함)

#### RemoveDeadUnits

```cpp
void RemoveDeadUnits();
```

- 역순 순회로 `IsDead()` 유닛 제거
- `Unit->RemoveFromBoard()` 호출 후 ActiveUnits에서 제거
- WaveReactionQueue::ProcessQueue() 내부에서 호출됨

#### GetActiveUnitCount

```cpp
int32 GetActiveUnitCount() const;
```

- Dead가 아닌 유효 유닛 수 반환

### 7.5 입력 브로드캐스트 릴레이

| 델리게이트 | 타입 | 시그니처 |
|-----------|------|----------|
| `OnBoardCellClicked` | `FCNBoardCellBroadcast` | `DECLARE_MULTICAST_DELEGATE_OneParam(const FCNGridCoord&)` |
| `OnBoardCellHovered` | `FCNBoardCellBroadcast` | 동일 |
| `OnBoardCellUnhovered` | `FCNBoardCellBroadcast` | 동일 |

- **발신자**: ACNPlayerController (OnLeftClickTriggered, UpdateHover)
- **수신자**: AbilityTask, TurnManager 등 게임 로직 클래스

### 7.6 GE 참조

| 속성 | 타입 | 설명 |
|------|------|------|
| `DamageGEClass` | `TSubclassOf<UGameplayEffect>` | 데미지 GE 클래스 (에디터/BP에서 GE_Damage 할당) |
| `HealGEClass` | `TSubclassOf<UGameplayEffect>` | 힐 GE 클래스 (에디터/BP에서 GE_Heal 할당) |

- `EditDefaultsOnly` + `BlueprintReadOnly`
- GA에서 Subsystem을 통해 GE 클래스를 획득하여 ApplyGameplayEffect에 사용

---

## 8. 입력 라우팅 전체 흐름

마우스 클릭부터 GA 실행까지의 전체 데이터 흐름:

```
[마우스 클릭]
  |
  v
ACNPlayerController::OnLeftClickTriggered()
  |-- GetBoardCoordUnderCursor(Coord)
  |     |-- GetHitResultUnderCursor(ECC_Visibility)
  |     |-- Board->WorldToGrid(ImpactPoint)
  |     |-- Board->IsValidCoord(Coord)
  |
  |-- (유효한 좌표일 때)
  v
UCNWaveChessSubsystem::OnBoardCellClicked.Broadcast(Coord)
  |
  +-------+-------------------+
  |       |                   |
  v       v                   v
AbilityTask   TurnManager   기타 수신자
  |
  v
GA (GameplayAbility) 로직 실행
  |-- 이동, 스킬 선택 등
```

**호버도 동일한 경로:**

```
[매 틱 마우스 위치]
  |
  v
ACNPlayerController::UpdateHover()
  |-- GetBoardCoordUnderCursor(CurrentCoord)
  |-- 좌표 변경 감지
  v
UCNWaveChessSubsystem::OnBoardCellHovered.Broadcast(NewCoord)
UCNWaveChessSubsystem::OnBoardCellUnhovered.Broadcast(OldCoord)
  |
  v
AbilityTask에서 수신 --> 하이라이트, 미리보기 등 UI 업데이트
```

---

## 9. 로그 카테고리

| 카테고리 | 파일 | 주요 로그 |
|----------|------|----------|
| `LogCNWaveChess` | UCNWaveChessSubsystem.cpp | Initialize 완료, SpawnUnit 성공/실패, Dead 유닛 제거 |
| `LogCNHUD` | ACNHUD.cpp | HUDWidgetClass 미설정 Warning |
