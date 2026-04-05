# System: Core Infrastructure

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Core/`

---

## 개요

Wave Chess 게임의 핵심 인프라 계층. GameMode, PlayerController, Camera, HUD, BattleSubsystem, CombatSettings, GameplayTags, MoveTypes를 포함한다.

---

## 1. ACNGameMode

**파일**: `Core/ACNGameMode.h`, `Core/ACNGameMode.cpp`

GameMode 기본 생성자에서 3개의 기본 클래스를 C++ 하드코딩으로 설정한다.

```cpp
ACNGameMode::ACNGameMode()
{
    DefaultPawnClass = ACNCameraPawn::StaticClass();
    PlayerControllerClass = ACNPlayerController::StaticClass();
    HUDClass = ACNHUD::StaticClass();
}
```

### 에디터 설정
- World Settings에서 GameMode Override를 ACNGameMode(또는 BP 서브클래스)로 설정

---

## 2. ACNPlayerController

**파일**: `Core/ACNPlayerController.h`, `Core/ACNPlayerController.cpp`

슬링샷 드래그 입력을 처리하는 PlayerController. 게임 로직(실제 발사)은 `ACNUnit::LaunchSlingshot`에 위임한다.

### 슬링샷 상태 머신

```
ECNSlingshotState::Idle → (좌클릭 Started + 유효 유닛) → Aiming → (좌클릭 Completed) → Idle
                                                        Aiming → (우클릭 Cancel) → Idle
```

### 생성자 설정
- `bShowMouseCursor = true`
- `bEnableClickEvents = true`

### 주요 함수

| 함수 | 설명 |
|------|------|
| `BeginPlay()` | IMC_Slingshot 매핑 컨텍스트 등록 (우선순위 1) |
| `SetupInputComponent()` | IA_SlingshotDrag (Started/Triggered/Completed), IA_SlingshotCancel (Started) 바인딩 |
| `PlayerTick(DeltaTime)` | Aiming 중: 유닛 SetFacingDirection(발사 방향) + UpdateTrajectoryPreview() |
| `OnSlingshotStarted()` | 마우스 아래 유닛 히트테스트 (ECC_Pawn), 유효성 검증 (아군+ActionReady+생존+정지) 후 Aiming 진입 |
| `OnSlingshotDragged()` | 빈 함수 (궤적 갱신은 PlayerTick에서 처리) |
| `OnSlingshotReleased()` | 파워 계산 + 게이지 리셋 + LaunchSlingshot 호출 (상세: System_Slingshot.md) |
| `OnSlingshotCanceled()` | 궤적 클리어 + 상태 리셋 |
| `ResetSlingshotState()` | Idle 복귀, SelectedUnit = nullptr |
| `ProjectMouseToXYPlane(OutWorldPos, TargetZ)` | DeprojectMousePositionToWorld → Z=TargetZ 평면 교차점 계산 |
| `UpdateTrajectoryPreview()` | SweepSingleByChannel(ECC_Pawn)로 궤적 시뮬레이션 + DrawDebugLine |
| `ClearTrajectoryPreview()` | 현재 빈 구현 (DrawDebugLine은 1프레임 지속이므로 불필요) |
| `GetWaveChessSubsystem()` | `World->GetSubsystem<UCNBattleSubsystem>()` 캐시 반환 |

### UPROPERTY (Configuration)

| 프로퍼티 | 타입 | 기본값 | 카테고리 | 설명 |
|----------|------|--------|----------|------|
| `IA_SlingshotDrag` | `TObjectPtr<UInputAction>` | nullptr | CN\|Input | 좌클릭 드래그 IA |
| `IA_SlingshotCancel` | `TObjectPtr<UInputAction>` | nullptr | CN\|Input | 우클릭 취소 IA |
| `IMC_Slingshot` | `TObjectPtr<UInputMappingContext>` | nullptr | CN\|Input | 입력 매핑 컨텍스트 |
| `MinDragDistance` | `float` | 100.0f | CN\|Config\|Slingshot | 최소 드래그 거리 (cm), 미만이면 발사 취소 |
| `MaxDragDistance` | `float` | 500.0f | CN\|Config\|Slingshot | 최대 드래그 거리 (cm), 초과 시 클램프 |
| `MaxPreviewBounces` | `int32` | 3 | CN\|Config\|Trajectory | 궤적 미리보기 최대 바운스 횟수 |
| `TrajectoryColor` | `FColor` | (255,200,50,255) | CN\|Config\|Trajectory | 궤적 미리보기 색상 |
| `TrajectoryThickness` | `float` | 3.0f | CN\|Config\|Trajectory | 궤적 미리보기 두께 |

### Runtime State

| 변수 | 타입 | 설명 |
|------|------|------|
| `SlingshotState` | `ECNSlingshotState` | 현재 슬링샷 상태 (Idle/Aiming) |
| `SelectedUnit` | `TObjectPtr<ACNUnit>` | 에이밍 중인 유닛 |
| `DragStartWorldPos` | `FVector` | 드래그 시작 위치 (유닛 위치) |

### 에디터 설정 필수사항
- BP 서브클래스에서 `IA_SlingshotDrag`, `IA_SlingshotCancel`, `IMC_Slingshot`을 할당해야 함
- IMC에 좌클릭(IA_SlingshotDrag)과 우클릭(IA_SlingshotCancel) 매핑 설정 필요

---

## 3. ACNCameraPawn

**파일**: `Core/ACNCameraPawn.h`, `Core/ACNCameraPawn.cpp`

3D 탑다운 카메라 Pawn. FloatingPawnMovement + SpringArm + Camera 조합.

### 컴포넌트 계층
```
CollisionComp (USphereComponent, 루트, Radius 10, NoCollision)
├── SpringArm (USpringArmComponent)
│   ├── 초기 Rotation: (-60, 0, 0)
│   ├── bDoCollisionTest = false
│   ├── bEnableCameraLag = true, CameraLagSpeed = 10
│   ├── bInheritPitch = false, bInheritRoll = false, bInheritYaw = true
│   └── Camera (UCameraComponent)
└── MovementComp (UFloatingPawnMovement)
```

### 입력 시스템

| 입력 | 함수 | 동작 |
|------|------|------|
| WASD | `Input_CameraMove` | SpringArm Yaw 기준 방향으로 팬 이동 |
| 마우스 휠 | `Input_CameraZoom` | TargetArmLength 조절 (보간은 Tick에서) |
| 마우스 드래그 | `Input_CameraLook` | SpringArm Yaw+Pitch 자유 회전 (스냅 중 무시) |
| R/T 키 | `Input_CameraRotate` | 90도 스냅 회전 (R=왼쪽, T=오른쪽) |

### UPROPERTY (Configuration)

| 프로퍼티 | 타입 | 기본값 | 설명 |
|----------|------|--------|------|
| `CameraMappingContext` | `TObjectPtr<UInputMappingContext>` | nullptr | 카메라 IMC |
| `CameraMoveAction` | `TObjectPtr<UInputAction>` | nullptr | WASD IA (Axis2D) |
| `CameraZoomAction` | `TObjectPtr<UInputAction>` | nullptr | 마우스 휠 IA (Axis1D) |
| `CameraLookAction` | `TObjectPtr<UInputAction>` | nullptr | 마우스 Look IA (Axis2D) |
| `CameraRotateAction` | `TObjectPtr<UInputAction>` | nullptr | R/T 스냅 IA (Axis1D) |
| `CameraMoveSpeed` | `float` | 1200.0f | WASD 이동 속도 (cm/s) |
| `ZoomStep` | `float` | 300.0f | 휠 1틱당 줌 변화량 |
| `ZoomDefault` | `float` | 1000.0f | 초기 줌 거리 |
| `ZoomMin` | `float` | 300.0f | 최소 줌 거리 |
| `ZoomMax` | `float` | 2000.0f | 최대 줌 거리 |
| `ZoomInterpSpeed` | `float` | 10.0f | 줌 보간 속도 |
| `LookSensitivity` | `float` | 1.0f | 마우스 회전 감도 |
| `RotateInterpSpeed` | `float` | 8.0f | 90도 스냅 회전 보간 속도 |

### 에디터 설정 필수사항
- BP 서브클래스에서 5개 Input Action + IMC 할당 필요
- IMC 우선순위는 0 (Slingshot IMC보다 낮음)

---

## 4. ACNHUD

**파일**: `Core/ACNHUD.h`, `Core/ACNHUD.cpp`

루트 HUD 위젯을 생성하고 뷰포트에 추가한다.

### 주요 로직
- `BeginPlay()`: `HUDWidgetClass`로 `CreateWidget<UCNUW_WaveChessHUD>` → `AddToViewport(0)`
- `GetHUDWidget()`: 생성된 HUD 위젯 인스턴스 반환

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `HUDWidgetClass` | `TSubclassOf<UCNUW_WaveChessHUD>` | 루트 HUD 위젯 BP 클래스 (에디터에서 할당) |
| `HUDWidget` | `TObjectPtr<UCNUW_WaveChessHUD>` | 생성된 인스턴스 (런타임) |

### 에디터 설정 필수사항
- ACNHUD BP 서브클래스에서 `HUDWidgetClass`에 CNUW_WaveChessHUD 기반 위젯 BP 할당

---

## 5. UCNBattleSubsystem

**파일**: `Core/UCNBattleSubsystem.h`, `Core/UCNBattleSubsystem.cpp`

`UWorldSubsystem` 기반. Wave Chess 전투 규칙의 통합 API. 유닛 스폰/추적/쿼리, 퐁 구체 소유, ATB 유닛 클릭 처리.

### 매치 플로우

```
StartMatch()
  ├── OnMatchStarted.Broadcast()  →  SpawnPoint들이 구독 → SpawnUnit() 호출
  ├── SpawnPongActor()            →  CombatSettings에서 PongActorClass 로드, (0,0,0)에 스폰
  └── PongActor->StartMoving()   →  물리 이동 시작
```

### 주요 함수

| 함수 | 설명 |
|------|------|
| `StartMatch()` | OnMatchStarted 브로드캐스트 + 퐁 스폰/이동 개시 |
| `SpawnUnit(UnitClass, WorldPos, FactionTag)` | 유닛 스폰 → PlaceAtPosition → InitializeAbilities → ActiveUnits 등록 |
| `HandleUnitClickForATB(ClickedUnit)` | 아군+ActionReady+생존+정지 검증 → MoveAction GameplayEvent 발사 |
| `GetUnitsByFaction(FactionTag)` | 진영별 유닛 목록 반환 (Dead 제외) |
| `GetAllUnits()` | 전체 활성 유닛 (CachedRawUnits로 반환) |
| `RemoveDeadUnits()` | Dead 태그 유닛을 RemoveFromArena + ActiveUnits에서 제거 |
| `GetActiveUnitCount()` | Dead 제외 활성 유닛 수 |
| `GetPongActor()` | 퐁 구체 액터 반환 |
| `SpawnPongActor()` | UCNCombatSettings에서 PongActorClass 로드 → 스폰 (이미 존재 시 스킵) |

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `DamageGEClass` | `TSubclassOf<UGameplayEffect>` | 데미지 GE 클래스 (에디터 할당) |
| `HealGEClass` | `TSubclassOf<UGameplayEffect>` | 힐 GE 클래스 (에디터 할당) |
| `PongActor` | `TObjectPtr<ACNPongActor>` | 퐁 구체 (런타임) |
| `ActiveUnits` | `TArray<TObjectPtr<ACNUnit>>` | 활성 유닛 목록 (런타임) |

### 델리게이트
- `FCNOnMatchStarted OnMatchStarted` — 매치 시작 시 브로드캐스트 (SpawnPoint 등이 구독)

---

## 6. UCNCombatSettings

**파일**: `Core/UCNCombatSettings.h`, `Core/UCNCombatSettings.cpp`

`UDeveloperSettings` 기반. Project Settings > Game > Wave Chess에서 설정.

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `PongActorClass` | `TSoftClassPtr<ACNPongActor>` | 퐁 구체 BP 클래스 |

### DefaultGame.ini 설정
```ini
[/Script/CN.CNCombatSettings]
PongActorClass=/Game/CN/CombatSystem/Actors/BP_Pong.BP_Pong_C
```

---

## 7. CNGameplayTags

**파일**: `Core/CNGameplayTags.h`, `Core/CNGameplayTags.cpp`

모든 네이티브 GameplayTag 정의. `CN.` 네임스페이스 하위.

### 진영 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_Faction_Ally` | `CN.Faction.Ally` | 아군 진영 |
| `TAG_CN_Faction_Enemy` | `CN.Faction.Enemy` | 적군 진영 |

### 유닛 상태 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_State_Dead` | `CN.State.Dead` | 사망 (HP 0 이하 시 부여) |
| `TAG_CN_State_Moving` | `CN.State.Moving` | 이동 중 (슬링샷 활성 시 부여, ActionGauge 충전 억제) |
| `TAG_CN_State_WaveReacting` | `CN.State.WaveReacting` | 파동 반응 중 (WaveReaction GA 활성 시 자동 부여/제거) |
| `TAG_CN_State_ActionReady` | `CN.State.ActionReady` | 행동 준비 완료 (ActionGauge 만충 시 부여, 행동 완료 후 제거) |

### 이벤트 트리거 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_Event_WaveHit` | `CN.Event.WaveHit` | 퐁 구체 히트 → WaveReaction GA 자동 트리거 |
| `TAG_CN_Event_MoveComplete` | `CN.Event.MoveComplete` | 이동 완료 → 패시브 GA 트리거 |
| `TAG_CN_Event_KillEnemy` | `CN.Event.KillEnemy` | 적 처치 → 패시브 GA 트리거 |
| `TAG_CN_Event_MoveAction` | `CN.Event.MoveAction` | 이동 실행 → UCNGA_MoveAction 활성화 (HandleUnitClickForATB) |
| `TAG_CN_Event_AttackHit` | `CN.Event.AttackHit` | 공격 판정 → AnimNotify에서 발사, WaitGameplayEvent로 수신 |

### 어빌리티 식별 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_Ability_MoveAction` | `CN.Ability.MoveAction` | MoveAction GA AssetTag / BlockAbilitiesWithTag 매칭 |
| `TAG_CN_Ability_WaveReaction` | `CN.Ability.WaveReaction` | WaveReaction GA AssetTag / BlockAbilitiesWithTag 매칭 |

### SetByCaller 데이터 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_Data_Damage` | `CN.Data.Damage` | GE_Damage에서 데미지 수치 주입 |
| `TAG_CN_Data_Heal` | `CN.Data.Heal` | GE_Heal에서 힐 수치 주입 |

### GameplayCue 태그

| 변수명 | 태그 | 용도 |
|--------|------|------|
| `TAG_CN_GC_Tempest_AOE` | `GameplayCue.CN.Ability.Tempest.AOE` | 템페스트 AOE 범위 이펙트 (바닥 원형 나이아가라) |
| `TAG_CN_GC_Tempest_Hit` | `GameplayCue.CN.Ability.Tempest.Hit` | 템페스트 적중 이펙트 + 카메라 셰이크 |

---

## 8. CNMoveTypes

**파일**: `Core/CNMoveTypes.h`

이동 관련 열거형과 구조체 정의. (레거시 그리드 시스템 잔여물이지만 일부 타입은 여전히 사용 가능)

### ECNMoveResult (열거형)

| 값 | 설명 |
|----|------|
| `Invalid` | 이동 불가 |
| `MoveToEmpty` | 빈 셀 이동 |
| `AttackKill` | 적 공격 → 처치 |
| `AttackSurvive` | 적 공격 → 생존, 이동 실패 |
| `SwapAlly` | 아군 위치 교체 |

### FCNMoveOutcome (구조체)

| 필드 | 타입 | 설명 |
|------|------|------|
| `Result` | `ECNMoveResult` | 이동 결과 유형 |
| `MovedUnit` | `TObjectPtr<ACNUnit>` | 이동한 유닛 |
| `TargetUnit` | `TObjectPtr<ACNUnit>` | 공격/스왑 대상 |
| `DamageDealt` | `float` | 적용된 데미지 |
| `bKilledTarget` | `bool` | 대상 처치 여부 |

### ECNFacingDir (열거형, CNUnitTypes.h)

| 값 | 설명 |
|----|------|
| `Up` | 상 → 가로벽 생성 |
| `Down` | 하 → 가로벽 생성 |
| `Left` | 좌 → 세로벽 생성 |
| `Right` | 우 → 세로벽 생성 |

> **참고**: ECNFacingDir은 이전 그리드 기반 파동 시스템의 잔여물. 현재 물리 기반 시스템에서는 직접 사용되지 않음.

---

## 시스템 초기화 순서

```
1. ACNGameMode 생성 → DefaultPawnClass, PlayerControllerClass, HUDClass 설정
2. UCNBattleSubsystem::Initialize() (WorldSubsystem 자동 생성)
3. ACNCameraPawn 생성 → BeginPlay에서 CameraMappingContext 등록 (우선순위 0)
4. ACNPlayerController 생성 → BeginPlay에서 IMC_Slingshot 등록 (우선순위 1)
5. ACNHUD::BeginPlay() → HUDWidget 생성 + AddToViewport
6. ACNUnitSpawnPoint::BeginPlay() → OnMatchStarted 구독
7. [외부 트리거] UCNBattleSubsystem::StartMatch() 호출
   → SpawnPoint들이 유닛 스폰 + 퐁 이동 시작
```