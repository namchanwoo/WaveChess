# System: Arena

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/Board/ACNArena.h`, `Source/CN/WaveChess/Board/ACNArena.cpp`

---

## 개요

전투가 벌어지는 직사각형 아레나. 4면 벽 + 바닥으로 구성된다. 벽은 유닛과 퐁 구체를 반사시키고, 바닥은 비주얼 전용이다.

---

## ACNArena

### 상속
```
AActor
└── ACNArena
```

### 컴포넌트 계층

```
SceneRoot (USceneComponent, 루트)
├── WallTop (UStaticMeshComponent)
├── WallBottom (UStaticMeshComponent)
├── WallLeft (UStaticMeshComponent)
├── WallRight (UStaticMeshComponent)
└── Floor (UStaticMeshComponent)
```

### Tick
- `bCanEverTick = false` — 정적 오브젝트

---

## 벽 충돌 설정

4개 벽 모두 동일한 충돌 설정 적용 (람다 `CreateWall`로 생성):

| 설정 | 값 | 설명 |
|------|-----|------|
| CollisionEnabled | QueryAndPhysics | 물리 충돌 활성 |
| 기본 응답 | **Ignore All** | 모든 채널 기본 무시 |
| WorldDynamic | **Block** | 퐁 구체 (ECC_WorldDynamic) 반사 |
| Pawn | **Block** | 유닛 (ECC_Pawn) 반사 |
| GameTraceChannel1 | **Block** | PongTrace 채널 |

> **참고**: 벽의 CollisionObjectType은 설정하지 않음 → UE 기본 WorldStatic 사용.

### 충돌 흐름

```
퐁 구체 (WorldDynamic) → 벽 (WorldStatic + Block WorldDynamic) = 반사
유닛 (Pawn) → 벽 (WorldStatic + Block Pawn) = 반사
궤적 프리뷰 (SweepByChannel ECC_Pawn) → 벽 (Block Pawn) = 히트
```

---

## 바닥 설정

| 설정 | 값 | 설명 |
|------|-----|------|
| CollisionEnabled | **NoCollision** | 비주얼 전용 |

---

## UPROPERTY

| 프로퍼티 | 접근 | 타입 | 설명 |
|----------|------|------|------|
| `WallTop` | VisibleAnywhere | `TObjectPtr<UStaticMeshComponent>` | 상단 벽 |
| `WallBottom` | VisibleAnywhere | `TObjectPtr<UStaticMeshComponent>` | 하단 벽 |
| `WallLeft` | VisibleAnywhere | `TObjectPtr<UStaticMeshComponent>` | 좌측 벽 |
| `WallRight` | VisibleAnywhere | `TObjectPtr<UStaticMeshComponent>` | 우측 벽 |
| `Floor` | VisibleAnywhere | `TObjectPtr<UStaticMeshComponent>` | 바닥 |

---

## 에디터 설정

### 벽 배치
1. 레벨에 ACNArena (또는 BP 서브클래스) 배치
2. 각 벽 컴포넌트에 StaticMesh 할당 (Cube 기본 메시 등)
3. 벽 위치/크기를 아레나 크기에 맞게 조절:
   - WallTop: 아레나 상단 경계
   - WallBottom: 아레나 하단 경계
   - WallLeft: 아레나 좌측 경계
   - WallRight: 아레나 우측 경계
4. Floor에 바닥 메시 할당 + 크기 조절

### 주의사항
- 벽 메시의 두께가 충분해야 CCD에서도 관통 방지
- 벽 메시에 별도 Physics Material을 설정하여 Restitution 튜닝 가능
  - 벽 Restitution이 높으면 유닛이 더 많이 튕김
  - RestitutionCombineMode가 유닛 측에서 Max이므로, 벽/유닛 중 높은 값 적용

### 아레나 크기
- 코드에서 아레나 크기를 하드코딩하지 않음
- 에디터에서 벽 컴포넌트의 위치/스케일로 자유롭게 조절
- 퐁 스폰 위치는 (0,0,0)이므로 아레나 중앙이 원점에 오도록 배치 권장
