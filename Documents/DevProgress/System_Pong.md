# System: Pong

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Wave/ACNPongActor.h`, `Source/CN/WaveChess/Wave/ACNPongActor.cpp`

---

## 개요

퐁 구체. Chaos Physics 기반 영구 이동체. 벽과 유닛 사이를 반사하며 끊임없이 이동한다. 유닛과 충돌하면 WaveHit GameplayEvent를 트리거하여 유닛의 스킬(WaveReaction GA)을 자동 발동시킨다.

---

## ACNPongActor

### 상속
```
AActor
└── ACNPongActor
```

### 컴포넌트 계층

```
PhysicsBody (USphereComponent, 루트)
├── Radius: 15.0f
├── CollisionObjectType: ECC_WorldDynamic
├── SimulatePhysics: false (StartMoving에서 true)
├── Gravity: false
├── CCD: true
├── DOFMode: XYPlane
├── NotifyRigidBodyCollision: true
│
└── SphereMesh (UStaticMeshComponent)
    ├── Collision: NoCollision
    ├── Visibility: false (StartMoving에서 true)
    └── Mesh: /Engine/BasicShapes/Sphere (ConstructorHelpers)
```

### PhysicsBody 충돌 설정

| 채널 | 응답 | 설명 |
|------|------|------|
| WorldStatic | **Block** | 벽에서 반사 |
| WorldDynamic | **Block** | 다른 퐁과 충돌 |
| Pawn | **Block** | 유닛과 충돌 (반사) |
| 그 외 | Ignore | |

### Tick 설정
- `bCanEverTick = true`
- `bStartWithTickEnabled = false` — `StartMoving()`에서 활성화

---

## StartMoving

```cpp
void ACNPongActor::StartMoving()
```

### 실행 순서

1. `SetSimulatePhysics(true)` — 물리 활성화
2. `SetOneWayInteraction(true)` — 유닛을 밀지 않으면서 반사
3. 랜덤 방향 생성 (축 정렬 방지, 최소 컴포넌트 0.2 보장)
4. `SetPhysicsLinearVelocity(Dir * MinSpeed)` — 초기 속도 적용
5. `SphereMesh->SetVisibility(true)` — 비주얼 활성
6. `OnComponentHit.AddDynamic(OnPhysicsHit)` — 충돌 콜백 바인딩
7. `bActive = true`, `SetActorTickEnabled(true)` — Tick 활성

### 축 정렬 방지

```cpp
const float MinComp = 0.2f;
if (FMath::Abs(Dir.X) < MinComp) Dir.X = (Dir.X >= 0.0f ? MinComp : -MinComp);
if (FMath::Abs(Dir.Y) < MinComp) Dir.Y = (Dir.Y >= 0.0f ? MinComp : -MinComp);
```

X 또는 Y 방향이 너무 작으면 벽 사이를 수직/수평으로만 왕복하게 되므로, 최소 각도를 보장한다.

---

## 속도 관리

### EnforceSpeedLimits (매 Tick)

```cpp
void ACNPongActor::EnforceSpeedLimits()
```

| 상황 | 처리 |
|------|------|
| 속도 ~ 0 (거의 정지) | 랜덤 방향으로 MinSpeed 복구 |
| 속도 < MinSpeed | 방향 유지, 속도를 MinSpeed로 올림 |
| MinSpeed <= 속도 <= MaxSpeed | 변경 없음 |
| 속도 > MaxSpeed | 방향 유지, 속도를 MaxSpeed로 내림 |

> **Z축 제거**: 매 Tick `Velocity.Z = 0.0f` 적용 (XYPlane DOF 보조)

### 절대 정지하지 않는 메커니즘
- LinearDamping이 적용되어 자연 감속되지만, Tick에서 MinSpeed 미만이면 복구
- 물리 엔진이 Sleep 상태로 전환해도 속도를 강제 재설정

---

## OnPhysicsHit

```cpp
void ACNPongActor::OnPhysicsHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
                                UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
```

### 모든 충돌에 대해:

1. **속도 부스트** (방향 유지, 속도만 증가)
   ```cpp
   BoostedSpeed = Min(CurrentSpeed + SpeedBoostPerBounce, MaxSpeed);
   SetPhysicsLinearVelocity(Direction * BoostedSpeed);
   ```

### 유닛 히트 시 추가 처리:

2. **PongHitCount 증가**: `HitUnit->IncrementPongHitCount()`
3. **WaveHit GameplayEvent 발사**:
   ```cpp
   FGameplayEventData Payload;
   Payload.EventTag = TAG_CN_Event_WaveHit;
   Payload.Instigator = this;   // 퐁 구체
   Payload.Target = HitUnit;    // 피격 유닛
   HitASC->HandleGameplayEvent(TAG_CN_Event_WaveHit, &Payload);
   ```
4. WaveReaction GA가 이 이벤트로 **자동 활성화**

---

## Configuration

| 프로퍼티 | 타입 | 기본값 | 카테고리 | 설명 |
|----------|------|--------|----------|------|
| `MinSpeed` | `float` | 500.0f | CN\|Config\|Speed | 최소 속도 (절대 이하 불가) |
| `MaxSpeed` | `float` | 1000.0f | CN\|Config\|Speed | 최대 속도 |
| `SpeedBoostPerBounce` | `float` | 80.0f | CN\|Config\|Speed | 충돌당 속도 증가량 |

### 속도 동작 시나리오

```
시작: 500 cm/s (MinSpeed)
  ↓ 벽 충돌 → 580
  ↓ 유닛 충돌 → 660
  ↓ 벽 충돌 → 740
  ↓ 유닛 충돌 → 820
  ↓ 벽 충돌 → 900
  ↓ 유닛 충돌 → 980
  ↓ 벽 충돌 → 1000 (MaxSpeed, 클램프)
  ↓ 자연 감속 (LinearDamping)
  ↓ 500 미만 → MinSpeed 복구 (EnforceSpeedLimits)
```

---

## Runtime State

| 변수 | 타입 | 설명 |
|------|------|------|
| `bActive` | `bool` | 활성 상태 (이동 중) |

---

## OneWayInteraction 상세

```cpp
PhysicsBody->GetBodyInstance()->SetOneWayInteraction(true);
```

### 효과
- 퐁 → 유닛 충돌: 퐁은 **반사**, 유닛은 **밀리지 않음**
- 유닛 → 퐁 충돌: 양쪽 모두 정상 상호작용 (유닛 슬링샷이 퐁을 밀 수 있음)

### 게임플레이 의미
- 퐁은 유닛의 포지셔닝을 방해하지 않음 (전략적 배치 유지)
- 퐁 히트는 "파동" 역할 — 스킬만 트리거하고 물리적 이동 영향 없음

---

## 스폰 흐름

```
UCNBattleSubsystem::StartMatch()
  → SpawnPongActor()
    → UCNCombatSettings::Get()->PongActorClass 로드
    → World->SpawnActor<ACNPongActor>(PongClass, Zero, Zero)
  → PongActor->StartMoving()
```

### 에디터 설정
1. **Project Settings > Game > Wave Chess**: PongActorClass에 BP_Pong 할당
2. **BP_Pong** (ACNPongActor BP 서브클래스):
   - PhysicsBody Radius 조절
   - SphereMesh에 원하는 메시/머티리얼 설정
   - MinSpeed, MaxSpeed, SpeedBoostPerBounce 튜닝
3. DefaultGame.ini에 자동 저장:
   ```ini
   [/Script/CN.CNCombatSettings]
   PongActorClass=/Game/CN/CombatSystem/Actors/BP_Pong.BP_Pong_C
   ```
