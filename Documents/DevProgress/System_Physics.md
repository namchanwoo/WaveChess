# System: Physics

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Unit/ACNUnit.cpp`, `Source/CN/WaveChess/Wave/ACNPongActor.cpp`, `Source/CN/WaveChess/Board/ACNArena.cpp`

---

## 개요

Chaos Physics 기반 물리 시스템. 유닛(Pawn), 퐁 구체(WorldDynamic), 벽(WorldStatic)의 3자 충돌 시스템으로 구성된다. 모든 물체는 XY 평면으로 제약되며 Z축 이동/회전이 잠금된다.

---

## 1. 충돌 채널 구성

### 오브젝트 타입

| 액터 | CollisionObjectType | 설명 |
|------|---------------------|------|
| ACNUnit (유닛) | `ECC_Pawn` | 유닛 물리 바디 |
| ACNPongActor (퐁) | `ECC_WorldDynamic` | 퐁 구체 |
| ACNArena 벽 | `ECC_WorldStatic` (기본) | 벽 StaticMesh |

> **참고**: `ECC_GameTraceChannel1`은 프로젝트 설정에서 "PongTrace"로 명명된 커스텀 채널. 코드에서 퐁의 오브젝트 타입으로는 사용하지 않지만, 벽의 응답 채널로 사용한다.

### 충돌 응답 매트릭스

#### ACNUnit (CapsuleBody, ECC_Pawn)

| 채널 | 응답 | 설명 |
|------|------|------|
| WorldStatic | **Block** | 벽과 충돌 |
| WorldDynamic | **Block** | 퐁 구체와 충돌 |
| Pawn | **Block** | 유닛 간 충돌 |
| GameTraceChannel1 | **Block** | PongTrace 채널 |
| 그 외 | Ignore | |

#### ACNPongActor (PhysicsBody, ECC_WorldDynamic)

| 채널 | 응답 | 설명 |
|------|------|------|
| WorldStatic | **Block** | 벽에서 반사 |
| WorldDynamic | **Block** | 다른 퐁과 충돌 |
| Pawn | **Block** | 유닛과 충돌 (반사) |
| 그 외 | Ignore | |

#### ACNArena 벽 (StaticMesh, ECC_WorldStatic)

| 채널 | 응답 | 설명 |
|------|------|------|
| WorldDynamic | **Block** | 퐁 구체 반사 |
| Pawn | **Block** | 유닛 반사 |
| GameTraceChannel1 | **Block** | PongTrace 채널 |
| 그 외 | Ignore | |

---

## 2. OneWayInteraction (퐁 → 유닛)

퐁 구체는 유닛에서 반사되지만, 유닛을 밀지 않는 특수 물리 설정을 사용한다.

```cpp
// ACNPongActor::StartMoving()
PhysicsBody->GetBodyInstance()->SetOneWayInteraction(true);
```

### 효과
- 퐁이 유닛에 부딪히면: 퐁은 반사, 유닛은 밀리지 않음
- 유닛이 퐁에 부딪히면: 퐁도 유닛도 자연스럽게 상호작용 (유닛 슬링샷 중 퐁과 충돌)

### 목적
- 퐁 구체가 유닛을 계속 때리면서 돌아다니는 것이 게임 메커니즘의 핵심
- 퐁 히트로 유닛이 밀리면 포지셔닝이 무너지므로, 퐁은 "통과하되 반사만 되는" 동작 필요

---

## 3. Per-Unit 물리 설정 (FCNUnitPhysicsConfig)

### 데이터 구조

```cpp
USTRUCT(BlueprintType)
struct FCNUnitPhysicsConfig
{
    float Mass = 10.0f;                // 질량 (kg)
    float LinearDamping = 2.0f;        // 선형 감쇠
    float Restitution = 0.8f;          // 반발 계수
    float Friction = 0.1f;             // 마찰 계수
    float MaxTravelDistance = 1000.0f;  // 최대 이동 거리 (cm)
    float StopSpeedThreshold = 30.0f;  // 정지 판정 속도 (cm/s)
    float CollisionCooldownTime = 0.1f; // 충돌 쿨다운 (초)
};
```

### ApplyPhysicsConfig (ACNUnit)

```cpp
void ACNUnit::ApplyPhysicsConfig()
```

1. **질량 오버라이드**: `CapsuleBody->BodyInstance.bOverrideMass = true` + `SetMassOverride(Config.Mass)`
2. **선형 감쇠**: `CapsuleBody->SetLinearDamping(Config.LinearDamping)`
3. **각속도 감쇠**: `CapsuleBody->SetAngularDamping(100.0f)` (하드코딩, 회전 최소화)
4. **물리 재질 생성**: `NewObject<UPhysicalMaterial>(this)` — 인스턴스별 고유 재질
   - `Restitution` = Config 값, `RestitutionCombineMode` = **Max**
   - `Friction` = Config 값, `FrictionCombineMode` = **Min**
5. `CapsuleBody->SetPhysMaterialOverride(PhysMat)`

### CombineMode 의미
- **RestitutionCombineMode = Max**: 두 물체 중 더 튕기는 쪽의 반발 계수 적용 → 유닛이 벽/유닛에 잘 튕김
- **FrictionCombineMode = Min**: 두 물체 중 더 매끄러운 쪽의 마찰 적용 → 미끄러짐 유지

---

## 4. 상시 활성 물리

### 설계 결정
유닛 물리 시뮬레이션은 `InitializeAbilities` 이후 **항상 활성** 상태를 유지한다.

```cpp
// InitializeAbilities 마지막 단계
CapsuleBody->SetSimulatePhysics(true);
CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);
```

### 정지 시 처리 (CheckSlingshotStop)

```cpp
// 정지 감지 시 — 물리는 유지, 속도만 0
CapsuleBody->SetPhysicsLinearVelocity(FVector::ZeroVector);
bIsSliding = false;
```

**물리를 끄지 않는 이유**: 다른 유닛이 슬링샷으로 충돌했을 때 자연스럽게 밀리기 위해. `SimulatePhysics=false`면 충돌해도 움직이지 않음.

---

## 5. CCD (Continuous Collision Detection)

### 유닛 (ACNUnit)
```cpp
CapsuleBody->BodyInstance.bUseCCD = true;
```

### 퐁 구체 (ACNPongActor)
```cpp
PhysicsBody->BodyInstance.bUseCCD = true;
```

### 목적
- 고속 이동 시 얇은 벽을 관통하는 "터널링" 방지
- 슬링샷 최대 속도 및 퐁 MaxSpeed에서도 안정적 충돌 보장

---

## 6. 축 제약

### 유닛 (ACNUnit CapsuleBody)

```cpp
CapsuleBody->BodyInstance.bLockZTranslation = true;
CapsuleBody->BodyInstance.bLockXRotation = true;
CapsuleBody->BodyInstance.bLockYRotation = true;
CapsuleBody->BodyInstance.bLockZRotation = true;
CapsuleBody->SetEnableGravity(false);
```

- XY 평면에서만 이동
- 물리에 의한 회전 완전 차단 (비주얼 회전은 SceneRoot에서 코드로 처리)

### 퐁 구체 (ACNPongActor PhysicsBody)

```cpp
PhysicsBody->BodyInstance.DOFMode = EDOFMode::XYPlane;
PhysicsBody->SetEnableGravity(false);
```

- 엔진 내장 DOFMode::XYPlane으로 XY 평면 제약
- 중력 없음

---

## 7. 충돌 쿨다운 시스템

### 문제
물리 엔진이 단일 충돌에 대해 여러 프레임에 걸쳐 `OnComponentHit`을 발사함 → 데미지 다중 적용

### 해결

```cpp
TMap<TWeakObjectPtr<AActor>, double> CollisionCooldownMap;

bool ACNUnit::IsCollisionOnCooldown(AActor* OtherActor) const
{
    if (const double* LastTime = CollisionCooldownMap.Find(OtherActor))
    {
        const float Cooldown = UnitDef ? UnitDef->PhysicsConfig.CollisionCooldownTime : 0.1f;
        return (GetWorld()->GetTimeSeconds() - *LastTime) < Cooldown;
    }
    return false;
}
```

- 동일 액터와의 마지막 충돌 시간을 기록
- `CollisionCooldownTime` (기본 0.1초) 내 재충돌은 무시
- 슬링샷 정지 시 `CollisionCooldownMap.Reset()` 클리어

---

## 8. 충돌 데미지 적용 (유닛-유닛)

### OnUnitPhysicsHit 흐름

```
유닛 A가 유닛 B와 물리 충돌
├── A의 OnUnitPhysicsHit 호출
│   ├── 쿨다운 체크
│   ├── DamageToB = Max(1, A.ATK - B.DEF)
│   ├── ApplyCollisionDamage(B, DamageToB)
│   └── AttackHit GameplayEvent 발사 (A→B)
└── B의 OnUnitPhysicsHit 호출
    ├── 쿨다운 체크
    ├── DamageToA = Max(1, B.ATK - A.DEF)
    ├── ApplyCollisionDamage(A, DamageToA)
    └── AttackHit GameplayEvent 발사 (B→A)
```

> **양방향 데미지**: 각 유닛의 OnHit 콜백이 독립적으로 호출되므로, 양쪽 모두 데미지를 받는다.

### ApplyCollisionDamage

```cpp
void ACNUnit::ApplyCollisionDamage(ACNUnit* Target, float DamageAmount)
```

- GA 컨텍스트 없이 직접 GE 적용
- `UCNGameplayEffect_Damage::StaticClass()` 사용
- `SetSetByCallerMagnitude(TAG_CN_Data_Damage, DamageAmount)`
- `ApplyGameplayEffectSpecToTarget` (Source ASC → Target ASC)

---

## 9. 물리 설정 튜닝 가이드

### 유닛 타입별 추천값

| 유닛 타입 | Mass | Damping | Restitution | Friction | MaxDist | StopThreshold |
|-----------|------|---------|-------------|----------|---------|---------------|
| 경량 돌격 | 5.0 | 1.5 | 0.9 | 0.05 | 1500 | 20 |
| 표준 전사 | 10.0 | 2.0 | 0.8 | 0.1 | 1000 | 30 |
| 중장갑 탱크 | 30.0 | 3.0 | 0.5 | 0.2 | 600 | 40 |

### Mass의 효과
- Mass는 **슬링샷 발사 거리에 영향을 주지 않음** (bVelChange=true)
- Mass는 **유닛 간 충돌 시 밀려나는 정도**에만 영향
  - 무거운 유닛은 가벼운 유닛에게 부딪혀도 덜 밀림
  - 가벼운 유닛은 무거운 유닛에게 부딪히면 크게 밀림
