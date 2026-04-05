# System: UI

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/UI/`

---

## 개요

Wave Chess의 UI 시스템. ACNHUD가 루트 HUD 위젯을 생성하고, 각 유닛은 머리 위에 상태 위젯을 표시한다.

---

## 1. UCNUW_WaveChessHUD

**파일**: `UI/UCNUW_WaveChessHUD.h`, `UI/UCNUW_WaveChessHUD.cpp`

루트 HUD 위젯. Abstract + Blueprintable. ACNHUD에서 생성되어 뷰포트에 추가된다.

### 클래스 정보
```cpp
UCLASS(Abstract, Blueprintable)
class UCNUW_WaveChessHUD : public UUserWidget
```

### Public API

| 함수 | 설명 |
|------|------|
| `BindToPongActor(ACNPongActor*)` | PongActor 바인딩 (속도 표시용) |

### NativeTick

매 프레임:
```cpp
if (Text_PongSpeed && CachedPongActor)
{
    const float Speed = CachedPongActor->GetCurrentSpeed();
    Text_PongSpeed->SetText(FText::FromString(FString::Printf(TEXT("Speed: %.0f"), Speed)));
}
```

### BindWidget

| 위젯 | 타입 | 바인딩 | 설명 |
|------|------|--------|------|
| `Text_PongSpeed` | `UTextBlock` | Optional | 퐁 구체 속도 텍스트 |

### Cached References

| 변수 | 타입 | 설명 |
|------|------|------|
| `CachedPongActor` | `TObjectPtr<ACNPongActor>` | 퐁 액터 참조 |

### 에디터 설정
1. UCNUW_WaveChessHUD를 부모로 하는 Widget BP 생성
2. (선택) `Text_PongSpeed` 이름의 TextBlock 위젯 배치
3. ACNHUD BP 서브클래스의 `HUDWidgetClass`에 할당
4. 게임 시작 후 `BindToPongActor`를 외부에서 호출 (현재 자동 호출 코드 없음 — 수동 바인딩 필요)

---

## 2. UCNUW_UnitStatus

**파일**: `UI/UCNUW_UnitStatus.h`, `UI/UCNUW_UnitStatus.cpp`

유닛 머리 위 상태 위젯. HP 바 + ActionGauge 바 + 퐁 히트 카운트를 표시한다.

### 클래스 정보
```cpp
UCLASS(Abstract, Blueprintable)
class UCNUW_UnitStatus : public UUserWidget
```

### Public API

| 함수 | 설명 |
|------|------|
| `InitFromUnit(ACNUnit*)` | 유닛 바인딩 — ASC 어트리뷰트 변화 구독 + 초기값 설정 |
| `SetHitCount(int32)` | 퐁 히트 카운트 텍스트 갱신 |

### InitFromUnit 흐름

```
1. OwnerUnit = InUnit (WeakPtr)
2. ASC 어트리뷰트 변화 구독:
   ├── HP → OnHPChanged
   ├── MaxHP → OnMaxHPChanged
   ├── ActionGauge → OnActionGaugeChanged
   └── MaxActionGauge → OnMaxActionGaugeChanged
3. 초기값 세팅:
   ├── CachedHP = AttrSet->GetHP()
   ├── CachedMaxHP = AttrSet->GetMaxHP()
   ├── UpdateHPBar()
   ├── CachedActionGauge = AttrSet->GetActionGauge()
   ├── CachedMaxActionGauge = AttrSet->GetMaxActionGauge()
   └── UpdateActionGaugeBar()
4. SetHitCount(0)
```

### ASC Callback 흐름

```
OnHPChanged → CachedHP 갱신 → UpdateHPBar()
OnMaxHPChanged → CachedMaxHP 갱신 → UpdateHPBar()
OnActionGaugeChanged → CachedActionGauge 갱신 → UpdateActionGaugeBar()
OnMaxActionGaugeChanged → CachedMaxActionGauge 갱신 → UpdateActionGaugeBar()
```

### UpdateHPBar

```cpp
float Percent = Clamp(CachedHP / CachedMaxHP, 0, 1);
HPBar->SetPercent(Percent);
Text_HP->SetText("45 / 100" 형식);
```

### UpdateActionGaugeBar

```cpp
float Percent = Clamp(CachedActionGauge / CachedMaxActionGauge, 0, 1);
ActionGaugeBar->SetPercent(Percent);
```

### NativeDestruct

위젯 파괴 시 ASC 델리게이트 안전 해제:
```cpp
ASC->GetGameplayAttributeValueChangeDelegate(HP).RemoveAll(this);
ASC->GetGameplayAttributeValueChangeDelegate(MaxHP).RemoveAll(this);
ASC->GetGameplayAttributeValueChangeDelegate(ActionGauge).RemoveAll(this);
ASC->GetGameplayAttributeValueChangeDelegate(MaxActionGauge).RemoveAll(this);
```

### BindWidget (필수)

| 위젯 | 타입 | 바인딩 | 설명 |
|------|------|--------|------|
| `HPBar` | `UProgressBar` | **Required** | HP 진행 바 |
| `Text_HP` | `UTextBlock` | **Required** | HP 텍스트 ("45 / 100") |
| `Text_HitCount` | `UTextBlock` | **Required** | 퐁 히트 카운트 텍스트 |
| `ActionGaugeBar` | `UProgressBar` | **Required** | ActionGauge 진행 바 |

> **주의**: 4개 모두 Required BindWidget. BP에서 정확한 이름으로 위젯을 배치하지 않으면 컴파일 에러.

### Runtime State

| 변수 | 타입 | 기본값 | 설명 |
|------|------|--------|------|
| `OwnerUnit` | `TWeakObjectPtr<ACNUnit>` | null | 바인딩된 유닛 |
| `CachedHP` | `float` | 0.0f | 캐싱된 HP |
| `CachedMaxHP` | `float` | 1.0f | 캐싱된 MaxHP |
| `CachedActionGauge` | `float` | 0.0f | 캐싱된 ActionGauge |
| `CachedMaxActionGauge` | `float` | 100.0f | 캐싱된 MaxActionGauge |

---

## 3. StatusWidgetComp (ACNUnit 내)

ACNUnit의 WidgetComponent 설정:

| 설정 | 값 | 설명 |
|------|-----|------|
| Attachment | SceneRoot (비주얼 루트) 하위 | 유닛과 함께 회전 |
| RelativeLocation | (0, 0, 120) | 유닛 머리 위 120cm |
| WidgetSpace | **Screen** | 항상 카메라를 향함 |
| DrawAtDesiredSize | **true** | 위젯 원본 크기 유지 |

### 위젯 클래스 설정
- StatusWidgetComp의 Widget Class는 **BP에서 설정**
- UCNUW_UnitStatus 기반 Widget BP를 할당
- `InitFromUnit`은 `ACNUnit::SetupStatusWidget()`에서 자동 호출

### SetupStatusWidget 호출 시점
```cpp
void ACNUnit::SetupStatusWidget()
{
    UCNUW_UnitStatus* StatusWidget = Cast<UCNUW_UnitStatus>(StatusWidgetComp->GetWidget());
    if (StatusWidget) StatusWidget->InitFromUnit(this);
}
```
- `InitializeAbilities` 마지막 단계에서 호출
- ASC가 완전히 준비된 후이므로 Attribute 구독 안전

---

## 에디터 설정 체크리스트

### UCNUW_WaveChessHUD
1. Widget BP 생성 (부모: UCNUW_WaveChessHUD)
2. (선택) Text_PongSpeed TextBlock 배치
3. ACNHUD BP의 HUDWidgetClass에 할당

### UCNUW_UnitStatus
1. Widget BP 생성 (부모: UCNUW_UnitStatus)
2. **필수 위젯 4개** 정확한 이름으로 배치:
   - `HPBar` (ProgressBar)
   - `Text_HP` (TextBlock)
   - `Text_HitCount` (TextBlock)
   - `ActionGaugeBar` (ProgressBar)
3. ACNUnit BP의 StatusWidgetComp → Widget Class에 할당

### 연결 구조 다이어그램

```
ACNHUD
└── HUDWidgetClass → UCNUW_WaveChessHUD BP
    └── Text_PongSpeed (선택)

ACNUnit BP
└── StatusWidgetComp (UWidgetComponent)
    └── Widget Class → UCNUW_UnitStatus BP
        ├── HPBar (필수)
        ├── Text_HP (필수)
        ├── Text_HitCount (필수)
        └── ActionGaugeBar (필수)
```

---

## 알려진 이슈 / TODO

1. **BindToPongActor 자동 호출 미구현**: UCNUW_WaveChessHUD의 `BindToPongActor`를 외부에서 수동으로 호출해야 퐁 속도가 표시됨. StartMatch 이후 자동 바인딩 로직 필요.
2. **유닛 이름 표시 없음**: 현재 HP/HitCount/ActionGauge만 표시. 유닛 이름이나 진영 색상 표시 미구현.
3. **사망 시 위젯 숨김 미구현**: 유닛 사망 후 StatusWidget이 계속 표시될 수 있음. Dead 태그 시 위젯 숨김 처리 필요.
