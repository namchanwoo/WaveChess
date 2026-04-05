# GameplayCue Notify 타입 상세 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. 타입 비교 총괄표

| 클래스 | 기반 | 인스턴스 | Latent 지원 | 용도 | 에디터 표시명 |
|---|---|---|---|---|---|
| `UGameplayCueNotify_Static` | UObject | No | No | 범용 비인스턴스 처리 | (직접 사용 드묾) |
| `UGameplayCueNotify_Burst` | UObject | No | No | 일회성 이펙트 | GCN Burst |
| `UGameplayCueNotify_HitImpact` | UObject | No | No | (Deprecated) 히트 이펙트 | GCN Hit Impact (Deprecated) |
| `AGameplayCueNotify_Actor` | AActor | Yes | Yes | 범용 인스턴스 처리 | (직접 사용 드묾) |
| `AGameplayCueNotify_BurstLatent` | AActor | Yes | Yes | 일회성 + Timeline/Delay | GCN Burst Latent |
| `AGameplayCueNotify_Looping` | AActor | Yes | Yes | 지속 루핑 이펙트 | GCN Looping |

---

## 2. UGameplayCueNotify_Static (비인스턴스 기반 베이스)

소스: `GameplayCueNotify_Static.h`

CDO(Class Default Object)에서 직접 호출된다. 인스턴스를 생성하지 않으므로 상태를 유지할 수 없다.

### 핵심 가상 함수

```cpp
// 이 Notify가 특정 이벤트 타입을 처리하는지 확인
virtual bool HandlesEvent(EGameplayCueEvent::Type EventType) const;

// 이벤트 디스패처 (내부적으로 아래 4개 함수를 호출)
virtual void HandleGameplayCue(AActor* MyTarget, EGameplayCueEvent::Type EventType,
                               const FGameplayCueParameters& Parameters);

// C++ 오버라이드 가능 이벤트 (BlueprintNativeEvent)
virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const;
virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const;
virtual bool WhileActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const;
virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const;

// BP 전용 범용 이벤트 (BlueprintImplementableEvent)
void K2_HandleGameplayCue(AActor* MyTarget, EGameplayCueEvent::Type EventType,
                          const FGameplayCueParameters& Parameters) const;
```

### 핵심 프로퍼티

```cpp
FGameplayTag GameplayCueTag;    // 이 Notify가 반응할 태그
FName GameplayCueName;          // AssetRegistry 검색용 미러 프로퍼티
bool IsOverride;                // true면 부모 태그의 핸들러를 호출하지 않음
```

### 주의사항

- `const` 메서드: OnExecute, OnActive, WhileActive, OnRemove 모두 `const`이다
- 상태 유지 불가: 멤버 변수를 수정할 수 없다 (CDO에서 호출되므로)
- Latent Action 불가: Timeline, Delay 등을 사용할 수 없다

---

## 3. UGameplayCueNotify_Burst (일회성 이펙트)

소스: `GameplayCueNotify_Burst.h`

UGameplayCueNotify_Static의 서브클래스. 에디터에서 "GCN Burst"로 표시된다.
**Executed 이벤트만 처리**하며, 데이터 드리븐 방식으로 이펙트를 설정한다.

### 클래스 구조

```cpp
class UGameplayCueNotify_Burst : public UGameplayCueNotify_Static
{
    // 기본 스폰 조건 (모든 이펙트에 적용)
    FGameplayCueNotify_SpawnCondition DefaultSpawnCondition;

    // 기본 배치 규칙
    FGameplayCueNotify_PlacementInfo DefaultPlacementInfo;

    // Burst 시 스폰할 이펙트 목록
    FGameplayCueNotify_BurstEffects BurstEffects;
};
```

### 이벤트 흐름

```
OnExecute_Implementation() 호출
  -> SpawnContext 생성
  -> DefaultSpawnCondition.ShouldSpawn() 체크
  -> BurstEffects.ExecuteEffects() 호출
     -> 파티클, 사운드, 카메라 쉐이크, 렌즈 이펙트, 포스 피드백, 디칼 스폰
  -> OnBurst() BlueprintImplementableEvent 호출 (SpawnResults 전달)
```

### C++ 오버라이드

```cpp
// OnExecute_Implementation을 오버라이드하여 커스텀 로직 추가 가능
virtual bool OnExecute_Implementation(AActor* Target,
                                      const FGameplayCueParameters& Parameters) const override;

// OnBurst는 BlueprintImplementableEvent -> C++에서 _Implementation 오버라이드 불가!
// BP에서만 오버라이드 가능
```

### 사용 시나리오

- 피격 이펙트 (파티클 + 사운드)
- 투사체 폭발
- 힐 이펙트
- 아이템 획득 이펙트

---

## 4. AGameplayCueNotify_Actor (인스턴스 기반 베이스)

소스: `GameplayCueNotify_Actor.h`

월드에 스폰되는 AActor 기반 Notify. 상태 유지, Tick, Timeline 등 모든 Actor 기능 사용 가능.

### 핵심 가상 함수

```cpp
// C++ 오버라이드 가능 이벤트 (BlueprintNativeEvent)
virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters);
virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters);
virtual bool WhileActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters);
virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters);

// 재활용 관련
virtual bool Recycle();           // 풀에 반환 시 상태 초기화. false 반환하면 재활용 거부
virtual void ReuseAfterRecycle(); // 풀에서 꺼내 재사용할 때 호출

// 종료 관련
virtual void GameplayCueFinishedCallback();  // GC 종료 시 호출
virtual bool GameplayCuePendingRemove();     // 제거 대기 중인지 확인
virtual void K2_EndGameplayCue();            // BP에서 수동 종료 호출
```

### 핵심 프로퍼티

```cpp
// 정리 옵션
bool bAutoDestroyOnRemove;           // OnRemove 후 자동 종료(재활용)
float AutoDestroyDelay;             // 자동 종료까지 대기 시간
bool WarnIfTimelineIsStillRunning;   // 정리 시 Timeline 경고
bool WarnIfLatentActionIsStillRunning; // 정리 시 Latent Action 경고

// 태그 및 동작
FGameplayTag GameplayCueTag;         // 이 Notify가 반응할 태그
bool IsOverride;                     // 부모 태그 핸들러 억제 여부
bool bAutoAttachToOwner;             // 타겟 액터에 자동 Attach

// 인스턴싱 옵션
bool bUniqueInstancePerInstigator;   // Instigator별 별도 인스턴스
bool bUniqueInstancePerSourceObject; // SourceObject별 별도 인스턴스
bool bAllowMultipleOnActiveEvents;   // 동일 인스턴스에 다중 OnActive 허용
bool bAllowMultipleWhileActiveEvents; // 동일 인스턴스에 다중 WhileActive 허용

// 풀링
int32 NumPreallocatedInstances;      // 사전 할당할 인스턴스 수

// 추적용 (5.3+)
TWeakObjectPtr<AActor> CueInstigator;          // Instigator 추적
TWeakObjectPtr<const UObject> CueSourceObject; // SourceObject 추적
```

### 중요: BP 함수 이름 변경 (UE 5.7)

소스에서 `DisplayName`과 `ScriptName` 메타가 변경되었다:

```cpp
// OnActive -> 에디터에서 "On Burst"로 표시
UFUNCTION(..., DisplayName="On Burst", meta=(ScriptName="OnBurst;OnActive"))
bool OnActive(...);

// WhileActive -> 에디터에서 "On Become Relevant"로 표시
UFUNCTION(..., DisplayName="On Become Relevant", meta=(ScriptName="OnBecomeRelevant;WhileActive"))
bool WhileActive(...);

// OnRemove -> 에디터에서 "On Cease Relevant"로 표시
UFUNCTION(..., DisplayName="On Cease Relevant", meta=(ScriptName="OnCeaseRelevant;OnRemove"))
bool OnRemove(...);
```

---

## 5. AGameplayCueNotify_BurstLatent (일회성 + Latent)

소스: `GameplayCueNotify_BurstLatent.h`

AGameplayCueNotify_Actor의 서브클래스. 에디터에서 "GCN Burst Latent"로 표시.
Burst처럼 일회성이지만, Actor이므로 **Timeline/Delay 등 Latent Action을 사용**할 수 있다.

### 클래스 구조

```cpp
class AGameplayCueNotify_BurstLatent : public AGameplayCueNotify_Actor
{
    FGameplayCueNotify_SpawnCondition DefaultSpawnCondition;
    FGameplayCueNotify_PlacementInfo DefaultPlacementInfo;
    FGameplayCueNotify_BurstEffects BurstEffects;

    // Burst로 스폰된 결과물 (BP에서 접근 가능)
    UPROPERTY(BlueprintReadOnly)
    FGameplayCueNotify_SpawnResult BurstSpawnResults;
};
```

### 이벤트 흐름

```
OnExecute_Implementation() 호출
  -> SpawnContext 생성
  -> BurstEffects.ExecuteEffects() 호출
  -> OnBurst() BlueprintImplementableEvent 호출
  -> (Actor가 살아있으므로 Timeline/Delay 사용 가능)
  -> K2_EndGameplayCue() 호출하여 종료 (수동)
```

### Recycle 오버라이드

```cpp
virtual bool Recycle() override;
// BurstSpawnResults를 Reset하고 상태 초기화
// 반드시 Super::Recycle() 호출 (DestroyActor 금지!)
```

### 사용 시나리오

- 시간에 걸쳐 변화하는 일회성 이펙트 (페이드 인/아웃)
- 애니메이션이 있는 이펙트 (Timeline)
- 딜레이 후 처리가 필요한 이펙트

---

## 6. AGameplayCueNotify_Looping (루핑 이펙트)

소스: `GameplayCueNotify_Looping.h`, `GameplayCueNotify_Looping.cpp`

AGameplayCueNotify_Actor의 서브클래스. 에디터에서 "GCN Looping"으로 표시.
**Duration/Infinite GE와 함께 사용**하여 지속적인 효과를 표현한다.

### 클래스 구조

```cpp
class AGameplayCueNotify_Looping : public AGameplayCueNotify_Actor
{
    FGameplayCueNotify_SpawnCondition DefaultSpawnCondition;
    FGameplayCueNotify_PlacementInfo DefaultPlacementInfo;

    // 4단계 이펙트 시스템
    FGameplayCueNotify_BurstEffects ApplicationEffects;      // OnActive 시 일회성
    FGameplayCueNotify_LoopingEffects LoopingEffects;        // WhileActive 시 루핑
    FGameplayCueNotify_BurstEffects RecurringEffects;        // OnExecute 시 (주기적)
    FGameplayCueNotify_BurstEffects RemovalEffects;          // OnRemove 시 일회성

    // 각 단계의 스폰 결과
    FGameplayCueNotify_SpawnResult ApplicationSpawnResults;
    FGameplayCueNotify_SpawnResult LoopingSpawnResults;
    FGameplayCueNotify_SpawnResult RecurringSpawnResults;
    FGameplayCueNotify_SpawnResult RemovalSpawnResults;
};
```

### 4단계 이벤트 흐름

```
1. OnActive -> ApplicationEffects.ExecuteEffects()
                -> OnApplication() BP 이벤트
                [일회성 시작 이펙트: 파티클 버스트, 사운드 등]

2. WhileActive -> LoopingEffects.StartEffects()
                  -> OnLoopingStart() BP 이벤트
                  [지속 이펙트: 루핑 파티클, 루핑 사운드 등]

3. OnExecute -> RecurringEffects.ExecuteEffects()
                -> OnRecurring() BP 이벤트
                [주기적 이펙트: DOT 틱마다 발동하는 이펙트]

4. OnRemove -> RemoveLoopingEffects() (루핑 이펙트 정지)
               -> RemovalEffects.ExecuteEffects()
               -> OnRemoval() BP 이벤트
               [제거 이펙트: 종료 파티클, 사운드 등]
```

### 기본값 (생성자)

```cpp
AGameplayCueNotify_Looping::AGameplayCueNotify_Looping()
{
    PrimaryActorTick.bStartWithTickEnabled = false;
    bAutoDestroyOnRemove = true;
    bAllowMultipleWhileActiveEvents = false;
    NumPreallocatedInstances = 3;
    DefaultPlacementInfo.AttachPolicy = EGameplayCueNotify_AttachPolicy::AttachToTarget;
}
```

### 사용 시나리오

- 불 디버프 (시작 플래시 + 루핑 불꽃 + DOT 틱 이펙트 + 꺼지는 이펙트)
- 버프 오라 (루핑 파티클 + 루핑 사운드)
- 보호막 (활성화 이펙트 + 지속 쉴드 + 파괴 이펙트)

---

## 7. UGameplayCueNotify_HitImpact (Deprecated)

소스: `GameplayCueNotify_HitImpact.h`

```cpp
// 에디터 메타 표시: "GCN Hit Impact (Deprecated)"
// ShortTooltip: "This class is deprecated. Use UFortGameplayCueNotify_Burst (GCN Burst) instead."

UPROPERTY()
TObjectPtr<USoundBase> Sound;

UPROPERTY()
TObjectPtr<UParticleSystem> ParticleSystem;  // Cascade 전용 (Niagara 미지원)
```

단순히 Sound + ParticleSystem 프로퍼티만 가진 레거시 클래스.
**UGameplayCueNotify_Burst를 대신 사용**하라.

---

## 8. 타입 선택 가이드

```
일회성 이펙트인가?
  ├── Yes: Latent Action(Timeline/Delay) 필요한가?
  │     ├── Yes -> AGameplayCueNotify_BurstLatent
  │     └── No  -> UGameplayCueNotify_Burst
  └── No (지속 이펙트):
        └── AGameplayCueNotify_Looping

커스텀 로직이 복잡해서 기본 클래스가 필요한가?
  ├── 인스턴스 필요 -> AGameplayCueNotify_Actor 직접 상속
  └── 인스턴스 불필요 -> UGameplayCueNotify_Static 직접 상속
```
