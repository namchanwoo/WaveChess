# GameplayCue 발동 방법 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. GameplayEffect에서 자동 발동

### 1.1 GE의 GameplayCues 프로퍼티

소스: `GameplayEffect.h`

```cpp
// UGameplayEffect 클래스 내부
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GameplayCues")
TArray<FGameplayEffectCue> GameplayCues;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GameplayCues")
bool bRequireModifierSuccessToTriggerCues;  // 수정자가 실제로 적용될 때만 큐 발동

UPROPERTY(EditDefaultsOnly, Category = "GameplayCues")
bool bSuppressStackingCues;  // 스택 시 첫 번째 인스턴스에서만 큐 발동
```

### 1.2 FGameplayEffectCue 구조

```cpp
USTRUCT(BlueprintType)
struct FGameplayEffectCue
{
    // 큐 크기의 소스로 사용할 어트리뷰트 (없으면 레벨 사용)
    UPROPERTY(EditDefaultsOnly, Category = GameplayCue)
    FGameplayAttribute MagnitudeAttribute;

    // 이 큐가 지원하는 최소/최대 레벨
    UPROPERTY(EditDefaultsOnly, Category = GameplayCue)
    float MinLevel;
    
    UPROPERTY(EditDefaultsOnly, Category = GameplayCue)
    float MaxLevel;

    // GameplayCue 태그 (복수 가능)
    UPROPERTY(EditDefaultsOnly, Category = GameplayCue, meta = (Categories="GameplayCue"))
    FGameplayTagContainer GameplayCueTags;
};
```

### 1.3 C++ GE에서 큐 설정

```cpp
UMyDamageEffect::UMyDamageEffect()
{
    DurationPolicy = EGameplayEffectDurationType::Instant;
    
    // 큐 추가
    FGameplayEffectCue DamageCue;
    DamageCue.GameplayCueTags.AddTag(
        FGameplayTag::RequestGameplayTag(FName("GameplayCue.Damage.Physical")));
    DamageCue.MinLevel = 1.0f;
    DamageCue.MaxLevel = 10.0f;
    GameplayCues.Add(DamageCue);
}
```

### 1.4 GE Duration 타입별 발동 시점

| Duration 타입 | 적용 시 | 매 주기 | 제거 시 |
|---|---|---|---|
| Instant | Executed | - | - |
| HasDuration | OnActive + WhileActive | Executed (Period 설정 시) | Removed |
| Infinite | OnActive + WhileActive | Executed (Period 설정 시) | Removed |

### 1.5 예측과 복제

GE를 통한 큐는 자동으로 복제된다.
클라이언트 예측 시:
- 예측 키를 가진 GE는 로컬에서 먼저 큐 실행
- 서버에서 복제되면, 이미 예측된 큐는 중복 실행하지 않음
- 예측 실패 시 Removed 이벤트로 롤백

```cpp
// GameplayEffect.cpp 내부
// PostReplicatedAdd에서:
if (InArray.HasPredictedEffectWithPredictedKey(PredictionKey))
{
    ShouldInvokeGameplayCueEvents = false;  // 이미 예측함, 중복 방지
}
```

---

## 2. AbilitySystemComponent에서 직접 발동

소스: `AbilitySystemComponent.h`

### 2.1 Execute (일회성, 복제됨)

```cpp
// EffectContext 기반
void ExecuteGameplayCue(const FGameplayTag GameplayCueTag,
    FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle());

// Parameters 기반
void ExecuteGameplayCue(const FGameplayTag GameplayCueTag,
    const FGameplayCueParameters& GameplayCueParameters);
```

사용 예시:
```cpp
// GameplayAbility 내부에서
FGameplayEffectContextHandle Context = MakeEffectContext(Handle, ActorInfo);
GetAbilitySystemComponentFromActorInfo_Ensured()->ExecuteGameplayCue(
    FGameplayTag::RequestGameplayTag("GameplayCue.Ability.FireBall.Cast"),
    Context);
```

### 2.2 Add/Remove (지속, 복제됨)

```cpp
// 지속 큐 추가
void AddGameplayCue(const FGameplayTag GameplayCueTag,
    FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle());
void AddGameplayCue(const FGameplayTag GameplayCueTag,
    const FGameplayCueParameters& GameplayCueParameters);

// 지속 큐 제거
void RemoveGameplayCue(const FGameplayTag GameplayCueTag);

// 모든 독립 큐 제거 (GE 연동 큐는 제외)
void RemoveAllGameplayCues();
```

사용 예시:
```cpp
// 활성화 시 큐 추가
void UMyAbility::ActivateAbility(...)
{
    ASC->AddGameplayCue(CueTag, MakeEffectContext(Handle, ActorInfo));
}

// 종료 시 큐 제거
void UMyAbility::EndAbility(...)
{
    ASC->RemoveGameplayCue(CueTag);
    Super::EndAbility(...);
}
```

### 2.3 Minimal Replication 전용

대규모 네트워크 게임에서 사용:

```cpp
void AddGameplayCue_MinimalReplication(const FGameplayTag GameplayCueTag,
    FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle());
void RemoveGameplayCue_MinimalReplication(const FGameplayTag GameplayCueTag);
```

### 2.4 Invoke (내부/고급)

```cpp
// 외부 소스에서 큐 이벤트 직접 발생
void InvokeGameplayCueEvent(const FGameplayEffectSpecForRPC& Spec,
    EGameplayCueEvent::Type EventType);
void InvokeGameplayCueEvent(const FGameplayTag GameplayCueTag,
    EGameplayCueEvent::Type EventType,
    FGameplayEffectContextHandle EffectContext = FGameplayEffectContextHandle());
void InvokeGameplayCueEvent(const FGameplayTag GameplayCueTag,
    EGameplayCueEvent::Type EventType,
    const FGameplayCueParameters& GameplayCueParameters);
```

### 2.5 활성 상태 확인

```cpp
// 특정 큐가 현재 활성 상태인지 확인 (폴링 방식)
UFUNCTION(BlueprintCallable, Category="GameplayCue", meta=(GameplayTagFilter="GameplayCue"))
bool IsGameplayCueActive(const FGameplayTag GameplayCueTag) const;
```

---

## 3. GameplayCueManager 직접 호출 (비복제)

소스: `GameplayCueManager.h`

ASC를 거치지 않고 직접 호출하면 **복제되지 않는다**.
애니메이션처럼 이미 복제가 보장되는 경로에서 사용한다.

```cpp
// 일회성 실행 (비복제)
UGameplayCueManager::ExecuteGameplayCue_NonReplicated(Target, Tag, Parameters);

// 지속 추가 (비복제) - OnActive + WhileActive 발동
UGameplayCueManager::AddGameplayCue_NonReplicated(Target, Tag, Parameters);

// 지속 제거 (비복제) - Removed 발동
UGameplayCueManager::RemoveGameplayCue_NonReplicated(Target, Tag, Parameters);
```

---

## 4. Blueprint Function Library

소스: `GameplayCueFunctionLibrary.h`

BP에서 쉽게 사용할 수 있는 래퍼 함수:

```cpp
// HitResult에서 큐 파라미터 생성
static FGameplayCueParameters MakeGameplayCueParametersFromHitResult(
    const FHitResult& HitResult);

// 일회성 실행 (ASC 있으면 복제, 없으면 로컬)
// 에디터 표시: "Execute GameplayCue On Actor (Burst)"
static void ExecuteGameplayCueOnActor(AActor* Target,
    const FGameplayTag GameplayCueTag,
    const FGameplayCueParameters& Parameters);

// 지속 추가 (ASC 있으면 복제, 없으면 로컬)
// 에디터 표시: "Add GameplayCue On Actor (Looping)"
static void AddGameplayCueOnActor(AActor* Target,
    const FGameplayTag GameplayCueTag,
    const FGameplayCueParameters& Parameters);

// 지속 제거 (ASC 있으면 복제, 없으면 로컬)
// 에디터 표시: "Remove GameplayCue On Actor (Looping)"
static void RemoveGameplayCueOnActor(AActor* Target,
    const FGameplayTag GameplayCueTag,
    const FGameplayCueParameters& Parameters);
```

핵심: ASC가 있는 액터에 호출하면 **서버 권한에서 복제**되고, ASC가 없으면 **로컬에서만 실행**된다.

---

## 5. 애니메이션 Notify에서 발동

소스: `AnimNotify_GameplayCue.h`

### 5.1 UAnimNotify_GameplayCue (Burst)

에디터 표시: "GameplayCue (Burst)"

```cpp
// AnimNotify_GameplayCue.h
UCLASS(Meta = (DisplayName = "GameplayCue (Burst)"))
class UAnimNotify_GameplayCue : public UAnimNotify
{
    // 발동할 큐 태그
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayCue,
              meta = (Categories = "GameplayCue"))
    FGameplayCueTag GameplayCue;
};
```

Notify 트리거 시 `ExecuteGameplayCue_NonReplicated()` 호출.
애니메이션은 이미 모든 클라이언트에서 재생되므로 복제가 불필요하다.

### 5.2 UAnimNotify_GameplayCueState (Looping)

에디터 표시: "GameplayCue (Looping)"

```cpp
// AnimNotify_GameplayCue.h
UCLASS(Meta = (DisplayName = "GameplayCue (Looping)"))
class UAnimNotify_GameplayCueState : public UAnimNotifyState
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayCue,
              meta = (Categories = "GameplayCue"))
    FGameplayCueTag GameplayCue;
};
```

- `NotifyBegin`: `AddGameplayCue_NonReplicated()` 호출
- `NotifyEnd`: `RemoveGameplayCue_NonReplicated()` 호출

---

## 6. Sequencer에서 발동

소스: `Sequencer/MovieSceneGameplayCueSections.h`

### 6.1 Trigger Section (일회성)

```cpp
// 특정 프레임에서 큐를 트리거하는 섹션
UCLASS()
class UMovieSceneGameplayCueTriggerSection : public UMovieSceneHookSection
{
    FMovieSceneGameplayCueChannel Channel;  // 키프레임 채널
};
```

### 6.2 Duration Section (지속)

```cpp
// 구간 동안 큐를 유지하는 섹션
UCLASS()
class UMovieSceneGameplayCueSection : public UMovieSceneHookSection
{
    FMovieSceneGameplayCueKey Cue;  // 큐 데이터

    // Begin: OnActive + WhileActive
    // Update: (매 프레임 업데이트)
    // End: Removed
};
```

### 6.3 Sequencer 큐 키 데이터

```cpp
struct FMovieSceneGameplayCueKey
{
    FGameplayCueTag Cue;                    // 큐 태그
    FVector Location;                       // 위치 (바인딩 기준 상대)
    FVector Normal;                         // 법선
    FName AttachSocketName;                 // 소켓 이름
    float NormalizedMagnitude;              // 정규화된 크기 (0-1)
    FMovieSceneObjectBindingID Instigator;  // 시퀀서 바인딩: Instigator
    FMovieSceneObjectBindingID EffectCauser; // 시퀀서 바인딩: EffectCauser
    const UPhysicalMaterial* PhysicalMaterial;
    int32 GameplayEffectLevel;
    int32 AbilityLevel;
    bool bAttachToBinding;                  // 바인딩 오브젝트에 Attach
};
```

---

## 7. 발동 방법 선택 가이드

| 상황 | 방법 | 복제 |
|---|---|---|
| GE가 이미 있음 | GE의 GameplayCues 프로퍼티 | 자동 (GE 복제) |
| Ability에서 직접 (일회성) | ASC->ExecuteGameplayCue() | 자동 (RPC) |
| Ability에서 직접 (지속) | ASC->AddGameplayCue() / RemoveGameplayCue() | 자동 (복제) |
| ASC 없는 액터 | UGameplayCueFunctionLibrary 사용 | 로컬 전용 |
| 애니메이션 중 | AnimNotify_GameplayCue | 불필요 (모든 클라이언트에서 Anim 재생) |
| 시퀀서/시네마틱 | MovieSceneGameplayCueSection | 시퀀서 복제에 의존 |
| 커스텀 로직 (비복제) | UGameplayCueManager::*_NonReplicated | 로컬 전용 |
