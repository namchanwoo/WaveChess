# System_Camera - ACNCameraPawn 기술 문서

## 시스템 개요

3D 탑다운 카메라 Pawn으로, WASD 팬 이동 / 마우스 휠 줌 / 마우스 자유 회전 / R/T 90도 스냅 회전을 EnhancedInput 기반으로 제공한다.

---

## 소스 파일

| 파일 | 경로 |
|------|------|
| 헤더 | `Source/CN/WaveChess/Core/ACNCameraPawn.h` |
| 구현 | `Source/CN/WaveChess/Core/ACNCameraPawn.cpp` |

---

## 클래스 구조

```
APawn
  +-- ACNCameraPawn (CN_API)

컴포넌트 계층:
  CollisionComp (USphereComponent) -- [Root]
    +-- SpringArm (USpringArmComponent)
          +-- Camera (UCameraComponent)
  MovementComp (UFloatingPawnMovement) -- UpdatedComponent = CollisionComp
```

---

## 컴포넌트 구성

### CollisionComp (USphereComponent) - 루트

| 설정 | 값 |
|------|-----|
| Radius | 10.0f (최소 크기) |
| Collision Profile | NoCollision |
| 역할 | 루트 컴포넌트, FloatingPawnMovement의 UpdatedComponent |

### MovementComp (UFloatingPawnMovement)

| 설정 | 값 |
|------|-----|
| UpdatedComponent | CollisionComp |
| MaxSpeed | CameraMoveSpeed (기본 1200 cm/s, BeginPlay에서 적용) |
| 역할 | WASD 팬 이동을 위한 자유 비행 이동 컴포넌트 |

### SpringArm (USpringArmComponent)

| 설정 | 값 |
|------|-----|
| Attachment | RootComponent |
| TargetArmLength | ZoomDefault (기본 1000.0f) |
| 초기 Rotation | Pitch -60도, Yaw 0도, Roll 0도 |
| bDoCollisionTest | false |
| bEnableCameraLag | true |
| CameraLagSpeed | 10.0f |
| bInheritPitch | false |
| bInheritRoll | false |
| bInheritYaw | true |
| 역할 | 카메라 거리(줌), 각도(회전) 제어의 핵심 컴포넌트 |

### Camera (UCameraComponent)

| 설정 | 값 |
|------|-----|
| Attachment | SpringArm |
| 역할 | 실제 렌더링 뷰 제공 |

---

## 주요 프로퍼티

### Configuration - Input (EditDefaultsOnly, Category: "CN|Input")

| 이름 | 타입 | 용도 |
|------|------|------|
| CameraMappingContext | UInputMappingContext* | 입력 매핑 컨텍스트 (BeginPlay에서 등록) |
| CameraMoveAction | UInputAction* | WASD 팬 이동 (Axis2D) |
| CameraZoomAction | UInputAction* | 마우스 휠 줌 (Axis1D) |
| CameraLookAction | UInputAction* | 마우스 자유 회전 (Axis2D) |
| CameraRotateAction | UInputAction* | R/T 90도 스냅 회전 (Axis1D: R=-1, T=+1) |

### Configuration - Camera (EditAnywhere, Category: "CN|Config")

| 이름 | 타입 | 기본값 | 용도 |
|------|------|--------|------|
| CameraMoveSpeed | float | 1200.0f | WASD 이동 최대 속도 (cm/s) |
| ZoomStep | float | 300.0f | 휠 1틱당 줌 변화 거리 |
| ZoomDefault | float | 1000.0f | 시작 줌 거리 (SpringArm 초기 길이) |
| ZoomMin | float | 300.0f | 최소 줌 거리 |
| ZoomMax | float | 2000.0f | 최대 줌 거리 |
| ZoomInterpSpeed | float | 10.0f | 줌 보간 속도 (FInterpTo) |
| LookSensitivity | float | 1.0f | 마우스 회전 감도 |
| RotateInterpSpeed | float | 8.0f | 90도 스냅 회전 보간 속도 (RInterpTo) |

### Runtime State (private, 비직렬화)

| 이름 | 타입 | 초기값 | 용도 |
|------|------|--------|------|
| TargetArmLength | float | ZoomDefault | 줌 목표 거리 (Tick에서 보간 대상) |
| SnapTargetYaw | float | 0.0f | 스냅 회전 목표 Yaw |
| bIsSnapping | bool | false | 스냅 회전 진행 중 여부 |

---

## 주요 메서드

### 라이프사이클

#### ACNCameraPawn() - 생성자

컴포넌트 생성 및 기본 설정. PrimaryActorTick 활성화. SpringArm 초기 회전 Pitch=-60도 설정.

#### BeginPlay()

1. SpringArm->TargetArmLength과 TargetArmLength을 ZoomDefault로 초기화
2. MovementComp->MaxSpeed에 CameraMoveSpeed 적용
3. PlayerController에서 EnhancedInputLocalPlayerSubsystem 획득
4. CameraMappingContext를 Priority 0으로 등록
5. CameraMappingContext가 nullptr이면 Warning 로그 출력

#### Tick(float DeltaTime)

매 프레임 2가지 보간 처리:

1. **줌 보간**: `FMath::FInterpTo(현재 ArmLength, TargetArmLength, DeltaTime, ZoomInterpSpeed)`
2. **스냅 회전 보간** (bIsSnapping == true일 때만):
   - `FMath::RInterpTo(현재 Rotation, 목표 Rotation, DeltaTime, RotateInterpSpeed)`
   - 목표 Yaw와의 차이가 0.5도 미만이면 정확히 목표값으로 스냅 후 bIsSnapping = false

### 입력 처리

#### SetupPlayerInputComponent(UInputComponent*)

EnhancedInputComponent로 CastChecked 후 4개 액션 바인딩. 각 Action이 nullptr이 아닐 때만 바인딩.

#### Input_CameraMove(const FInputActionValue&)

- 입력: FVector2D (WASD)
- SpringArm의 월드 Yaw 기준으로 Forward/Right 벡터를 계산하여 AddMovementInput 호출
- 카메라가 회전해도 이동 방향이 카메라 시점 기준으로 유지됨

#### Input_CameraZoom(const FInputActionValue&)

- 입력: float (마우스 휠)
- `TargetArmLength = Clamp(TargetArmLength - Axis * ZoomStep, ZoomMin, ZoomMax)`
- 실제 줌 변경은 Tick의 FInterpTo에서 부드럽게 처리

#### Input_CameraLook(const FInputActionValue&)

- 입력: FVector2D (마우스 델타)
- bIsSnapping == true이면 입력 무시 (스냅 회전 중 충돌 방지)
- SpringArm의 RelativeRotation을 직접 수정
  - Yaw: 제한 없이 자유 회전
  - Pitch: -89도 ~ -10도로 클램프 (완전 수직 ~ 거의 수평)

#### Input_CameraRotate(const FInputActionValue&)

- 입력: float (R=-1, T=+1)
- 현재 Yaw에서 가장 가까운 다음/이전 90도 단위로 SnapTargetYaw 계산
  - 양수(T): CeilToInt32(CurrentYaw / 90 + 0.01) * 90 (오른쪽)
  - 음수(R): FloorToInt32(CurrentYaw / 90 - 0.01) * 90 (왼쪽)
- NormalizeAxis로 -180~180 범위 정규화
- bIsSnapping = true로 설정 후 Tick에서 보간 진행

---

## 입력 시스템 연결 (EnhancedInput)

### 바인딩 테이블

| InputAction | TriggerEvent | 핸들러 함수 | 입력 타입 |
|-------------|-------------|------------|----------|
| CameraMoveAction | Triggered | Input_CameraMove | Axis2D (FVector2D) |
| CameraZoomAction | Triggered | Input_CameraZoom | Axis1D (float) |
| CameraLookAction | Triggered | Input_CameraLook | Axis2D (FVector2D) |
| CameraRotateAction | Started | Input_CameraRotate | Axis1D (float) |

- CameraRotateAction만 `Started` 이벤트 사용 (1회성 트리거, 키를 누르는 순간 한 번만 발동)
- 나머지는 `Triggered` (키를 누르고 있는 동안 매 프레임 발동)

### 매핑 컨텍스트 등록

BeginPlay에서 `UEnhancedInputLocalPlayerSubsystem::AddMappingContext(CameraMappingContext, 0)` 호출. Priority 0.

---

## 설정 가능한 파라미터 (BP 에디터에서 조절 가능)

### EditDefaultsOnly (블루프린트 CDO에서만 수정)

- CameraMappingContext
- CameraMoveAction, CameraZoomAction, CameraLookAction, CameraRotateAction

### EditAnywhere (인스턴스별 수정 가능)

- CameraMoveSpeed, ZoomStep, ZoomDefault, ZoomMin, ZoomMax
- ZoomInterpSpeed, LookSensitivity, RotateInterpSpeed

### VisibleAnywhere (읽기 전용, 디버그 확인용)

- CollisionComp, MovementComp, SpringArm, Camera

---

## 의존성

| 클래스/모듈 | 관계 |
|------------|------|
| APawn | 부모 클래스 |
| USphereComponent | 루트 컴포넌트 (충돌 없음, 이동 기반) |
| UFloatingPawnMovement | 자유 비행 이동 (DefaultPawn 패턴) |
| USpringArmComponent | 카메라 암 (줌/회전/Lag 처리) |
| UCameraComponent | 렌더링 뷰 |
| UInputAction / UInputMappingContext | EnhancedInput 에셋 (BP에서 할당) |
| UEnhancedInputComponent | 입력 바인딩 |
| UEnhancedInputLocalPlayerSubsystem | 매핑 컨텍스트 등록 |
| APlayerController | 컨트롤러 (입력 서브시스템 접근) |
| GLSMacroses.h | GLS_LOG 매크로 (Warning 로그 출력) |

---

## 구현 세부사항

### 줌 보간 로직

```
[Input_CameraZoom]
  TargetArmLength = Clamp(TargetArmLength - WheelAxis * ZoomStep, ZoomMin, ZoomMax)

[Tick - 매 프레임]
  SpringArm->TargetArmLength = FInterpTo(현재값, TargetArmLength, DeltaTime, ZoomInterpSpeed)
```

- 입력 시 목표값만 갱신하고, Tick에서 FInterpTo로 부드럽게 보간
- ZoomInterpSpeed = 10.0f이므로 약 0.1~0.2초에 걸쳐 도달
- SpringArm의 bEnableCameraLag = true, CameraLagSpeed = 10.0f가 추가적인 부드러움 제공

### 스냅 회전 보간 로직

```
[Input_CameraRotate]
  SnapTargetYaw = 가장 가까운 다음/이전 90도 값
  bIsSnapping = true

[Tick - bIsSnapping == true일 때]
  NewRot = RInterpTo(현재 Rotation, Target Rotation, DeltaTime, RotateInterpSpeed)
  |NewRot.Yaw - SnapTargetYaw| < 0.5도 -> 정확히 스냅 후 bIsSnapping = false
```

- 0.01f 오프셋으로 경계값 문제 방지 (현재 Yaw가 정확히 90도 배수일 때 제자리 스냅 방지)
- FRotator::NormalizeAxis로 각도 래핑 안전 처리 (-180~180)
- Pitch는 보간 시 현재값 유지 (Current.Pitch), Yaw만 스냅

### 마우스 Look과 스냅 회전 간의 충돌 방지

- bIsSnapping == true인 동안 Input_CameraLook은 early return
- 스냅이 완료된 후에야 마우스 자유 회전이 다시 가능해짐

### 이동 방향의 카메라 기준 보정

- Input_CameraMove에서 SpringArm의 월드 Yaw를 기준으로 Forward/Right 벡터를 계산
- 카메라를 회전시켜도 WASD 이동이 현재 보고 있는 방향 기준으로 동작

### SpringArm 상속 설정

| 속성 | 값 | 효과 |
|------|-----|------|
| bInheritPitch | false | 루트 컴포넌트의 Pitch 변경이 카메라에 전파되지 않음 |
| bInheritRoll | false | 루트 컴포넌트의 Roll 변경이 카메라에 전파되지 않음 |
| bInheritYaw | true | 루트 컴포넌트의 Yaw 변경이 카메라에 전파됨 |

---

## GDD와의 매핑

| GDD 요구사항 | 구현 상태 | 구현 방식 |
|-------------|----------|----------|
| 3D 탑다운 시점 | 충족 | SpringArm Pitch -60도 기본 설정 |
| 자유 회전 | 충족 | Input_CameraLook: 마우스로 Yaw/Pitch 자유 회전 |
| 줌 가능 | 충족 | Input_CameraZoom: 마우스 휠로 300~2000 범위 줌 (부드러운 보간) |

GDD에서는 카메라에 대한 상세 요구사항이 "3D 탑다운, 자유 회전/줌 가능"으로만 명시되어 있으며, 현재 구현은 이를 모두 충족한다. 추가로 GDD에 명시되지 않은 R/T 90도 스냅 회전 기능이 편의 기능으로 구현되어 있다.

---

## 로그 카테고리

```cpp
DEFINE_LOG_CATEGORY_STATIC(LogCNCamera, Log, All);
```

- CameraMappingContext가 nullptr일 때 Warning 로그 출력
- Tick/Input 핸들러에서는 로그 없음 (고빈도 호출 영역)
