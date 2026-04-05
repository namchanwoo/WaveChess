# System: Unit

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Unit/`

---

## 개요

아레나 위의 전투 유닛 시스템. ACNUnit(Pawn + ASC 소유), UCNUnitDefinition(데이터 에셋), ACNUnitSpawnPoint(레벨 배치용), UCNUnitAnimInstance(애니메이션) 포함.

---

## 1. ACNUnit

**파일**: `Unit/ACNUnit.h`, `Unit/ACNUnit.cpp`

아레나 유닛 Pawn. `IAbilitySystemInterface` 구현체. ASC를 직접 소유하며, GameplayTag로 진영(Ally/Enemy) 구분한다.

### 상속 구조
```
APawn
└── ACNUnit (IAbilitySystemInterface)
```

### 컴포넌트 계층

```
CapsuleBody (UCapsuleComponent, 루트)
├── SceneRoot (USceneComponent) — 비주얼 회전용
│   ├── SkeletalMeshComp (USkeletalMeshComponent)
│   └── StatusWidgetComp (UWidgetComponent)
│       ├── WidgetSpace = Screen
│       ├── DrawAtDesiredSize = true
│       └── RelativeLocation = (0, 0, 120)
└── AbilitySystemComp (UCNAbilitySystemComponent) — 컴포넌트, Attachment 없음
```

### CapsuleBody 물리 설정 (생성자)

| 설정 | 값 | 설명 |
|------|-----|------|
| `InitCapsuleSize` | 34.0f, 88.0f | 기본 캡슐 크기 (BP에서 재설정) |
| `CollisionEnabled` | QueryAndPhysics | 쿼리+물리 모두 활성 |
| `CollisionObjectType` | ECC_Pawn | Pawn 채널 |
| `WorldStatic 응답` | Block | 벽 충돌 |
| `WorldDynamic 응답` | Block | 퐁 구체 충돌 |
| `Pawn 응답` | Block | 유닛 간 충돌 |
| `GameTraceChannel1 응답` | Block | PongTrace 충돌 |
| `SimulatePhysics` | false (초기), true (InitializeAbilities 후) | 초기화 후 상시 활성 |
| `EnableGravity` | false | 중력 없음 |
| `bLockZTranslation` | true | Z축 이동 잠금 |
| `bLockXRotation` | true | X축 회전 잠금 |
| `bLockYRotation` | true | Y축 회전 잠금 |
| `bLockZRotation` | true | Z축 회전 잠금 |
| `bNotifyRigidBodyCollision` | true | 물리 충돌 콜백 활성 |
| `bUseCCD` | true | 고속 이동 시 관통 방지 |

### 초기화 흐름 (InitializeAbilities)

```
InitializeAbilities(FactionTag)
  ├── 1. ApplyPhysicsConfig()            — UnitDef 물리 속성 적용
  ├── 2. ASC->InitAbilityActorInfo(this, this)
  ├── 3. AbilitySet->GiveToAbilitySystem — AttributeSet + GE + GA 부여
  ├── 4. ASC->AddLooseGameplayTag        — 진영 태그 + 유닛 고유 태그
  ├── 5. RegisterGameplayTagEvent(Dead)   — OnDeadTagChanged 구독
  ├── 6. RegisterGameplayTagEvent(ActionReady) — OnActionReadyTagChanged 구독
  ├── 7. CapsuleBody->OnComponentHit.AddDynamic — OnUnitPhysicsHit 바인딩
  ├── 8. CapsuleBody->SetSimulatePhysics(true)  — 물리 상시 활성화
  │      CapsuleBody->SetPhysicsLinearVelocity(Zero) — 초기 속도 0
  └── 9. SetupStatusWidget()             — UCNUW_UnitStatus::InitFromUnit 호출
```

### 슬링샷 (LaunchSlingshot)

```cpp
void LaunchSlingshot(FVector Direction, float Power)
```

1. `bIsSliding` 중이면 무시
2. `bIsSliding = true`
3. `SetSimulatePhysics(true)` + 속도 초기화
4. `AddImpulse(Direction * Power, bVelChange=true)` — 질량 무관 속도 직접 적용
5. `CN.State.Moving` 태그 추가 (ActionGauge 충전 억제)
6. `CheckSlingshotStop` 타이머 시작 (50ms 주기, 200ms 지연)

### 정지 감지 (CheckSlingshotStop)

- 50ms 주기 타이머로 실행
- 현재 속도가 `StopSpeedThreshold` 이상이면: 이동 방향으로 SceneRoot 부드러운 회전 (`FMath::RInterpTo`, Rate=15.0)
- 현재 속도가 `StopSpeedThreshold` 미만이면:
  1. 속도 0으로 설정 (물리 시뮬레이션은 유지)
  2. `bIsSliding = false`
  3. `CN.State.Moving` 태그 제거
  4. 타이머 정지
  5. 충돌 쿨다운 맵 클리어
  6. `OnSlingshotStopped` 델리게이트 브로드캐스트

### 충돌 시스템 (OnUnitPhysicsHit)

- OtherActor가 ACNUnit이고 쌍방 생존 시:
  1. 충돌 쿨다운 체크 (`CollisionCooldownTime` 기반)
  2. ATK - DEF (최소 1) 데미지 계산
  3. `ApplyCollisionDamage` → GE_Damage SetByCaller 적용
  4. `CN.Event.AttackHit` GameplayEvent 발사

### SetFacingDirection

```cpp
void SetFacingDirection(const FVector& Direction)
```
- SceneRoot(비주얼 루트)의 월드 Yaw를 Direction 방향으로 즉시 설정
- CapsuleBody(물리 루트)는 회전하지 않음 (bLockZRotation=true)

### 주요 쿼리 함수

| 함수 | 로직 |
|------|------|
| `IsDead()` | ASC에 `CN.State.Dead` 태그 존재 여부 |
| `IsAlly()` | ASC에 `CN.Faction.Ally` 태그 존재 여부 |
| `IsEnemy()` | ASC에 `CN.Faction.Enemy` 태그 존재 여부 |
| `IsSliding()` | `bIsSliding` 반환 |
| `GetCollisionRadius()` | CapsuleBody->GetScaledCapsuleRadius() |
| `GetAttributeSet()` | ASC->GetSet<UCNUnitAttributeSet>() |

### 사망 처리 (OnDeadTagChanged)

- `CN.State.Dead` 태그 카운트가 0 초과 시 → `OnUnitDeath.Broadcast(this)`
- 실제 `Destroy`는 `RemoveDeadUnits()`에서 처리

### Pong Hit Tracking

| 함수 | 설명 |
|------|------|
| `IncrementPongHitCount()` | `++PongHitCount` + StatusWidget 갱신 |
| `ResetPongHitCount()` | `PongHitCount = 0` + StatusWidget 갱신 |

### UPROPERTY

| 프로퍼티 | 접근 | 타입 | 설명 |
|----------|------|------|------|
| `UnitDef` | EditDefaultsOnly | `TObjectPtr<UCNUnitDefinition>` | 유닛 정의 에셋 (BP에서 할당) |
| `CapsuleBody` | VisibleAnywhere | `TObjectPtr<UCapsuleComponent>` | 물리 캡슐 (루트) |
| `SceneRoot` | VisibleAnywhere | `TObjectPtr<USceneComponent>` | 비주얼 루트 |
| `SkeletalMeshComp` | VisibleAnywhere | `TObjectPtr<USkeletalMeshComponent>` | 스켈레탈 메시 |
| `StatusWidgetComp` | VisibleAnywhere | `TObjectPtr<UWidgetComponent>` | 상태 위젯 |
| `AbilitySystemComp` | VisibleAnywhere | `TObjectPtr<UCNAbilitySystemComponent>` | ASC |
| `bIsSliding` | VisibleAnywhere Debug | `bool` | 슬라이딩 중 여부 |
| `PongHitCount` | VisibleAnywhere Debug | `int32` | 퐁 히트 카운트 |

### 델리게이트

| 델리게이트 | 시그니처 | 설명 |
|------------|----------|------|
| `OnUnitDeath` | `FCNOnUnitDeath(ACNUnit* DeadUnit)` | 유닛 사망 시 |
| `OnSlingshotStopped` | `FCNOnSlingshotStopped(ACNUnit* Unit)` | 슬링샷 정지 시 |

---

## 2. UCNUnitDefinition

**파일**: `Unit/UCNUnitDefinition.h`, `Unit/UCNUnitDefinition.cpp`

유닛 정의 데이터 에셋. GDD 유닛 테이블의 1행 = 1 에셋.

### PrimaryAssetId
```cpp
FPrimaryAssetId("CNUnit", UnitID)
```

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `UnitID` | `FName` | 유닛 고유 ID |
| `UnitName` | `FText` | 유닛 표시 이름 |
| `AbilitySet` | `TObjectPtr<UCNAbilitySet>` | GAS 묶음 (스탯 GE + GA + AttributeSet) |
| `UnitTags` | `FGameplayTagContainer` | 유닛 고유 태그 |
| `PhysicsConfig` | `FCNUnitPhysicsConfig` | 유닛 물리 속성 |

### FCNUnitPhysicsConfig (구조체)

| 필드 | 타입 | 기본값 | 범위 | 설명 |
|------|------|--------|------|------|
| `Mass` | `float` | 10.0f | 0.1~ | 무게(kg). 1=깃털, 10=보통, 50+=바위 |
| `LinearDamping` | `float` | 2.0f | 0.0~10.0 | 감속. 0.5=미끄러움, 2=보통, 5=뻑뻑 |
| `Restitution` | `float` | 0.8f | 0.0~1.0 | 튕김. 0=찰흙, 0.5=반, 1.0=고무공 |
| `Friction` | `float` | 0.1f | 0.0~1.0 | 표면 끈적임. 0=매끈, 1.0=접착 |
| `MaxTravelDistance` | `float` | 1000.0f | 100.0~ | 최대 이동거리(cm). 500=근접, 2000+=장거리 |
| `StopSpeedThreshold` | `float` | 30.0f | 1.0~ | 정지 판정 속도(cm/s) |
| `CollisionCooldownTime` | `float` | 0.1f | 0.01~ | 충돌 쿨다운(초) |

---

## 3. ACNUnitSpawnPoint

**파일**: `Unit/ACNUnitSpawnPoint.h`, `Unit/ACNUnitSpawnPoint.cpp`

레벨에 배치하는 유닛 스폰 위치 마커. 임시 배치 시스템.

### 동작 흐름
1. `BeginPlay()`: `UCNBattleSubsystem::OnMatchStarted` 구독
2. `OnMatchStarted()`: `SpawnUnit(UnitClass, GetActorLocation(), FactionTag)` 호출
3. 스폰 완료 후 `Destroy()` (자기 자신 제거)

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `UnitClass` | `TSubclassOf<ACNUnit>` | 스폰할 유닛 클래스 |
| `FactionTag` | `FGameplayTag` | 진영 (CN.Faction 하위만 선택 가능, meta Categories) |

### 에디터 설정
- 레벨에 ACNUnitSpawnPoint(또는 BP 서브클래스) 배치
- UnitClass와 FactionTag 설정
- `bIsSpatiallyLoaded = false` (에디터 전용 데이터)

---

## 4. CNUnitTypes

**파일**: `Unit/CNUnitTypes.h`

유닛 관련 열거형 정의.

### ECNFacingDir

| 값 | 설명 |
|----|------|
| `Up` | 상 → 가로벽 생성 |
| `Down` | 하 → 가로벽 생성 |
| `Left` | 좌 → 세로벽 생성 |
| `Right` | 우 → 세로벽 생성 |

> **참고**: 이전 그리드 기반 파동 시스템의 잔여물. ACNUnit.h에서 include하지만 직접 사용하지는 않음.

---

## 5. UCNUnitAnimInstance

**파일**: `Unit/UCNUnitAnimInstance.h`, `Unit/UCNUnitAnimInstance.cpp`

유닛 공통 AnimInstance. 유닛의 슬라이딩 상태를 AnimBP에서 읽을 수 있도록 동기화한다.

### 동작
- `NativeInitializeAnimation()`: `TryGetPawnOwner()` → `ACNUnit` 캐시
- `NativeUpdateAnimation()`: `bIsSliding = OwnerUnit->IsSliding()` 매 프레임 갱신

### Animation Properties (BlueprintReadOnly)

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `bIsSliding` | `bool` | 슬라이딩 중 여부 (AnimBP에서 Idle/Walk 전환에 사용) |

### 에디터 설정
- AnimBP에서 Parent Class를 UCNUnitAnimInstance로 설정
- State Machine에서 `bIsSliding` 변수로 Idle/Run 전환

---

## 유닛 라이프사이클 요약

```
1. ACNUnitSpawnPoint 레벨에 배치 (UnitClass + FactionTag 설정)
2. StartMatch() → OnMatchStarted 브로드캐스트
3. SpawnPoint::OnMatchStarted() → BattleSubsystem::SpawnUnit()
4. SpawnUnit():
   a. SpawnActor<ACNUnit>(UnitClass)
   b. PlaceAtPosition(WorldPosition)
   c. InitializeAbilities(FactionTag)
      - ApplyPhysicsConfig (UnitDef → CapsuleBody)
      - ASC 초기화 + AbilitySet 부여
      - 태그 부여 + 이벤트 구독
      - 물리 상시 활성화
      - StatusWidget 초기화
   d. ActiveUnits에 등록
5. SpawnPoint 자기 자신 Destroy
6. [게임플레이] 슬링샷 / 퐁 히트 / 전투
7. HP <= 0 → Dead 태그 부여 → OnUnitDeath 브로드캐스트
8. RemoveDeadUnits() → RemoveFromArena() + ActiveUnits 제거
```
