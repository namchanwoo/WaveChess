# System: Slingshot

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Core/ACNPlayerController.cpp`, `Source/CN/WaveChess/Unit/ACNUnit.cpp`

---

## 개요

유닛을 마우스 드래그로 "당겨서 쏘는" 슬링샷 입력 시스템. 앵그리버드 스타일의 당기기 → 반대 방향 발사 메커니즘. PlayerController가 입력을 처리하고, 실제 물리 발사는 ACNUnit에 위임한다.

---

## 전체 플로우

```
[1] 좌클릭 Started (OnSlingshotStarted)
    ├── 마우스 아래 히트 테스트 (ECC_Pawn)
    ├── 유효성 검증: 아군 + ActionReady + 생존 + 정지
    └── 통과 시 → Aiming 상태 진입, SelectedUnit 설정

[2] 좌클릭 Triggered (매 프레임, PlayerTick에서 처리)
    ├── 마우스 위치 → XY 평면 월드 좌표
    ├── 드래그 방향 반대(=발사 방향)로 유닛 즉시 회전 (SetFacingDirection)
    └── UpdateTrajectoryPreview() — 궤적 미리보기

[3] 좌클릭 Completed (OnSlingshotReleased)
    ├── 마우스 최종 위치 → 월드 좌표
    ├── 파워 계산 (하단 상세)
    ├── ActionGauge 리셋 (Override 0, ActionReady 태그 제거)
    ├── ACNUnit::LaunchSlingshot(Direction, Velocity)
    └── 상태 리셋 → Idle

[4] 우클릭 (OnSlingshotCanceled)
    └── 궤적 클리어 + 상태 리셋 → Idle
```

---

## 유효성 검증 조건

`OnSlingshotStarted`에서 유닛 클릭 시 검증:

| 조건 | 체크 방법 |
|------|----------|
| 아군 | `ClickedUnit->IsAlly()` |
| ActionReady | `ASC->HasMatchingGameplayTag(TAG_CN_State_ActionReady)` |
| 생존 | `!ClickedUnit->IsDead()` |
| 정지 | `!ClickedUnit->IsSliding()` |
| 현재 Idle | `SlingshotState == ECNSlingshotState::Idle` |

하나라도 실패하면 Aiming 진입하지 않음.

---

## 파워 계산 (OnSlingshotReleased)

### 입력 → 출력 변환 과정

```
1. DragVector = MouseWorldPos - DragStartWorldPos (유닛→마우스 방향)
2. DragDistance = DragVector.Size2D()
3. LaunchDir = -DragVector.GetSafeNormal2D() (드래그 반대 방향 = 발사 방향)

4. UnitMaxDistance = UnitDef->PhysicsConfig.MaxTravelDistance
   UnitDamping    = UnitDef->PhysicsConfig.LinearDamping

5. ClampedDrag = Min(DragDistance, MaxDragDistance)
6. PowerAlpha = (ClampedDrag - MinDragDistance) / (MaxDragDistance - MinDragDistance)
7. DesiredDistance = Lerp(0, UnitMaxDistance, Clamp(PowerAlpha, 0, 1))

8. LaunchVelocity = DesiredDistance * Max(UnitDamping, 0.1)
```

### 핵심 공식

```
속도 = 이동거리 * 감쇠계수
```

물리 엔진에서 `LinearDamping`으로 감속하므로, `거리 = 속도 / 감쇠`가 성립. 역으로 원하는 거리에서 필요한 속도를 구하면 `속도 = 거리 * 감쇠`.

### 수치 예시

| 드래그 거리 | MinDrag=100, MaxDrag=500 | MaxTravelDistance=1000, Damping=2.0 |
|-------------|--------------------------|-------------------------------------|
| 100cm (최소) | PowerAlpha = 0.0 | DesiredDist = 0, Velocity = 0 → 발사 안됨 |
| 300cm | PowerAlpha = 0.5 | DesiredDist = 500, Velocity = 1000 |
| 500cm (최대) | PowerAlpha = 1.0 | DesiredDist = 1000, Velocity = 2000 |
| 600cm (초과) | 500으로 클램프 | 위와 동일 |

---

## 궤적 미리보기 (UpdateTrajectoryPreview)

### 알고리즘

1. 마우스 위치에서 발사 방향/파워 계산 (Released와 동일 로직)
2. 유닛 캡슐 반지름으로 `SweepSingleByChannel(ECC_Pawn)` 구체 스윕
3. 히트 시:
   - 히트 포인트까지 `DrawDebugLine` (TrajectoryColor, TrajectoryThickness)
   - 유닛 히트 → 빨간 구체, 벽 히트 → 흰 구체
   - 반사 벡터 계산: `FMath::GetReflectionVector(Dir, ImpactNormal)`
   - 남은 거리 차감 + 에너지 손실 (x0.7)
4. 미히트 시: 잔여 거리까지 라인 (두께 절반)
5. 최대 `MaxPreviewBounces`회 반복
6. 보조선: 유닛 → 마우스 방향 회색 가이드라인

### 드래그 가이드라인
```cpp
DrawDebugLine(World, DragStartWorldPos, MouseWorldPos, FColor(150,150,150,128), false, -1.0f, 0, 1.0f);
```

### 제한사항
- `DrawDebugLine`은 1프레임 지속이므로 별도 클리어 불필요
- `ClearTrajectoryPreview()`는 현재 빈 구현 (향후 Niagara/Spline 전환 시 여기서 정리)

---

## 유닛 방향 회전

### 드래그 중 (PlayerTick)
```cpp
const FVector LaunchDir = -DragVector.GetSafeNormal2D();
SelectedUnit->SetFacingDirection(LaunchDir);
```
- SceneRoot(비주얼)만 회전, CapsuleBody(물리)는 회전 잠금
- 즉시 회전 (보간 없음)

### 비행 중 (CheckSlingshotStop, 50ms 주기)
```cpp
const FRotator SmoothRot = FMath::RInterpTo(CurrentRot, TargetRot, 0.05f, 15.0f);
SceneRoot->SetWorldRotation(FRotator(0.0f, SmoothRot.Yaw, 0.0f));
```
- 이동 방향으로 부드러운 회전 (RInterpTo, DeltaTime=0.05, InterpSpeed=15.0)
- 속도가 StopSpeedThreshold 이상일 때만 회전

---

## ActionGauge 리셋 (발사 시)

`OnSlingshotReleased`에서 발사 직전:

```cpp
ASC->ApplyModToAttribute(UCNUnitAttributeSet::GetActionGaugeAttribute(), EGameplayModOp::Override, 0.0f);
ASC->RemoveLooseGameplayTag(TAG_CN_State_ActionReady);
```

1. ActionGauge를 0으로 초기화
2. ActionReady 태그 제거
3. 이후 `LaunchSlingshot`에서 `CN.State.Moving` 태그 추가 → ActionGaugeCharge GE 억제

---

## Configuration 요약

### PlayerController 측

| 프로퍼티 | 기본값 | 용도 |
|----------|--------|------|
| `MinDragDistance` | 100.0f cm | 이 미만이면 발사 취소 |
| `MaxDragDistance` | 500.0f cm | 이 이상이면 최대 파워 (클램프) |
| `MaxPreviewBounces` | 3 | 궤적 바운스 최대 횟수 |
| `TrajectoryColor` | (255,200,50,255) 금색 | 궤적 선 색상 |
| `TrajectoryThickness` | 3.0f | 궤적 선 두께 |

### UnitDef 측 (파워 영향)

| 프로퍼티 | 기본값 | 용도 |
|----------|--------|------|
| `MaxTravelDistance` | 1000.0f cm | 유닛별 최대 이동 거리 |
| `LinearDamping` | 2.0f | 속도→거리 변환 계수 |
| `StopSpeedThreshold` | 30.0f cm/s | 정지 판정 기준 |

---

## 물리 발사 (ACNUnit::LaunchSlingshot)

```cpp
void ACNUnit::LaunchSlingshot(FVector Direction, float Power)
```

1. 이미 슬라이딩 중이면 무시
2. `bIsSliding = true`
3. `SetSimulatePhysics(true)` (이미 true지만 안전)
4. `SetPhysicsLinearVelocity(Zero)` — 기존 속도 리셋
5. `AddImpulse(Direction * Power, bVelChange=true)` — **질량 무관** 속도 직접 적용
6. `CN.State.Moving` 태그 추가
7. `CheckSlingshotStop` 타이머 시작 (Period=50ms, FirstDelay=200ms)

> **bVelChange=true 중요**: Impulse가 아닌 속도 변화로 처리되므로, 유닛 질량(Mass)에 관계없이 동일한 속도가 적용된다. 무거운 유닛이 느리게 가는 것이 아닌, 모든 유닛이 드래그 파워에 비례한 거리를 이동한다.

---

## 에디터/BP 설정 체크리스트

1. ACNPlayerController BP에서:
   - `IA_SlingshotDrag` (좌클릭 Hold) 할당
   - `IA_SlingshotCancel` (우클릭 Pressed) 할당
   - `IMC_Slingshot` (위 두 IA를 포함하는 매핑 컨텍스트) 할당
2. UCNUnitDefinition 데이터 에셋에서:
   - `PhysicsConfig.MaxTravelDistance` — 유닛별 최대 사거리
   - `PhysicsConfig.LinearDamping` — 감속/속도 변환 계수
3. ACNUnit BP에서:
   - `UnitDef` 할당
   - CapsuleBody 크기 설정 (궤적 SweepSphere 반지름에 영향)
