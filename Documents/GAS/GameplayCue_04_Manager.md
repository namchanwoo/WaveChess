# UGameplayCueManager 내부 구조 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. 개요

소스: `GameplayCueManager.h`, `GameplayCueManager.cpp`

UGameplayCueManager는 UDataAsset을 상속한 **싱글톤 매니저**로, 다음을 담당한다:
- GameplayCue 이벤트 디스패치 (Suppression -> Translation -> Routing)
- Notify 에셋 로딩 (ObjectLibrary)
- Actor 기반 Notify의 인스턴스 관리 (풀링/재활용)
- 디버그 및 모니터링

접근 방법:
```cpp
UGameplayCueManager* GCM = UAbilitySystemGlobals::Get().GetGameplayCueManager();
```

---

## 2. 이벤트 디스패치

### 2.1 Invoke 계열 (ASC -> Manager)

GameplayEffect에서 발동된 큐는 ASC를 통해 Manager로 전달된다:

```cpp
// GE Spec에서 큐 정보 추출하여 실행 (Instant GE)
void InvokeGameplayCueExecuted_FromSpec(UAbilitySystemComponent* OwningComponent,
    const FGameplayEffectSpec& Spec, FPredictionKey PredictionKey);

// 단일 태그로 실행
void InvokeGameplayCueExecuted(UAbilitySystemComponent* OwningComponent,
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayEffectContextHandle EffectContext);

// 파라미터 포함 실행
void InvokeGameplayCueExecuted_WithParams(UAbilitySystemComponent* OwningComponent,
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayCueParameters GameplayCueParameters);

// Duration/Infinite GE의 Added+WhileActive (Spec에서)
void InvokeGameplayCueAddedAndWhileActive_FromSpec(UAbilitySystemComponent* OwningComponent,
    const FGameplayEffectSpec& Spec, FPredictionKey PredictionKey);
```

### 2.2 Handle 계열 (Manager -> Notify)

```cpp
// 메인 진입점 (다중 태그)
virtual void HandleGameplayCues(AActor* TargetActor,
    const FGameplayTagContainer& GameplayCueTags,
    EGameplayCueEvent::Type EventType,
    const FGameplayCueParameters& Parameters,
    EGameplayCueExecutionOptions Options = Default);

// 메인 진입점 (단일 태그)
virtual void HandleGameplayCue(AActor* TargetActor,
    FGameplayTag GameplayCueTag,
    EGameplayCueEvent::Type EventType,
    const FGameplayCueParameters& Parameters,
    EGameplayCueExecutionOptions Options = Default);
```

### 2.3 NonReplicated 계열 (로컬 전용)

애니메이션 등 이미 복제되는 경로에서 사용:

```cpp
static void AddGameplayCue_NonReplicated(AActor* Target,
    const FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);
// 내부: AddLooseGameplayTag + HandleGameplayCue(OnActive) + HandleGameplayCue(WhileActive)

static void RemoveGameplayCue_NonReplicated(AActor* Target,
    const FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);
// 내부: RemoveLooseGameplayTag + HandleGameplayCue(Removed)

static void ExecuteGameplayCue_NonReplicated(AActor* Target,
    const FGameplayTag GameplayCueTag, const FGameplayCueParameters& Parameters);
// 내부: HandleGameplayCue(Executed)
```

---

## 3. 실행 옵션 (EGameplayCueExecutionOptions)

```cpp
enum class EGameplayCueExecutionOptions : int32
{
    Default           = 0,          // 모든 체크 수행
    IgnoreInterfaces  = 0x00000001, // IGameplayCueInterface 체크 건너뛰기
    IgnoreNotifies    = 0x00000002, // Notify 스폰 건너뛰기
    IgnoreTranslation = 0x00000004, // 태그 변환 건너뛰기
    IgnoreSuppression = 0x00000008, // 억제 체크 무시 (항상 스폰)
    IgnoreDebug       = 0x00000010, // 디버그 시각화 건너뛰기
};
ENUM_CLASS_FLAGS(EGameplayCueExecutionOptions);
```

---

## 4. 억제 (Suppression) 시스템

### 4.1 글로벌 억제

```cpp
bool UGameplayCueManager::ShouldSuppressGameplayCues(AActor* TargetActor)
{
    // 1. DisableGameplayCues CVar이 켜져있으면 억제
    // 2. TargetActor가 null이면 억제
    // 3. Dedicated Server이고 GameplayCueRunOnDedicatedServer==0 이면 억제
    return true/false;
}
```

### 4.2 ASC 레벨 억제

```cpp
// AbilitySystemComponent.h
bool bSuppressGameplayCues;
// EnableSuppressCuesOnGameplayCueManager CVar이 true일 때 존중됨
```

### 4.3 액터 레벨 거부

```cpp
// IGameplayCueInterface
virtual bool ShouldAcceptGameplayCue(UObject* Self, FGameplayTag GameplayCueTag,
    EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters);
// false를 반환하면 해당 액터에 대한 큐를 거부 (죽는 중일 때 등)
```

---

## 5. Actor 풀링 및 재활용

### 5.1 인스턴스 관리

```cpp
// 기존 인스턴스를 찾거나 새로 생성
virtual AGameplayCueNotify_Actor* GetInstancedCueActor(
    AActor* TargetActor,
    UClass* GameplayCueNotifyActorClass,
    const FGameplayCueParameters& Parameters);
```

내부 흐름:
```
1. FindExistingCueOnActor(): TargetActor->Children에서 기존 인스턴스 검색
   - CueClass 일치 + 고유 인스턴싱 조건(Instigator/SourceObject) 검사

2. 없으면 FindRecycledCue(): 재활용 풀에서 검색
   - PreallocatedInstances[CueClass]에서 유효한 인스턴스 팝

3. 재활용 인스턴스 있으면:
   - bInRecycleQueue = false
   - SetOwner(TargetActor)
   - SetActorLocationAndRotation()
   - ReuseAfterRecycle()
   - CueInstigator/CueSourceObject 설정

4. 없으면 SpawnActor():
   - Owner = TargetActor
   - Level = PersistentLevel
```

### 5.2 재활용 풀

```cpp
// 풀 데이터 구조
struct FPreallocationInfo
{
    TMap<UClass*, FGameplayCueNotifyActorArray> PreallocatedInstances;
    TArray<TSubclassOf<AGameplayCueNotify_Actor>> ClassesNeedingPreallocation;
    FObjectKey OwningWorldKey;  // 월드별 관리
};
```

### 5.3 풀 관리

```cpp
// 사전 할당 초기화 (GameState 등에서 호출)
void ResetPreallocation(UWorld* World);
void UpdatePreallocation(UWorld* World);

// 재활용 완료 통지
virtual void NotifyGameplayCueActorFinished(AGameplayCueNotify_Actor* Actor);

// EndPlay 통지 (리플레이 등에서 파괴될 때)
virtual void NotifyGameplayCueActorEndPlay(AGameplayCueNotify_Actor* Actor);

// 디버그
void DumpPreallocationStats(const FPreallocationInfo& Info, bool bWarnOnActiveActors = false);
```

### 5.4 재활용 CVar

```cpp
// AbilitySystem.GameplayCueActorRecycle = 1 (기본: 활성화)
// AbilitySystem.GameplayCueActorRecycleDebug = 0 (재활용 디버그 로그)
```

---

## 6. 에셋 로딩

### 6.1 Object Library 구조

```cpp
struct FGameplayCueObjectLibrary
{
    TArray<FString> Paths;                     // 검색 경로
    UObjectLibrary* ActorObjectLibrary;        // Actor 기반 Notify용
    UObjectLibrary* StaticObjectLibrary;       // UObject 기반 Notify용
    UGameplayCueSet* CueSet;                   // 결과를 넣을 CueSet
    
    bool bShouldSyncScan;    // AssetRegistry 동기 스캔
    bool bShouldAsyncLoad;   // 비동기 로드
    bool bShouldSyncLoad;    // 동기 로드
    bool bHasBeenInitialized;
};
```

### 6.2 로딩 정책

```cpp
// 서브클래스에서 오버라이드하여 커스터마이즈 가능
virtual bool ShouldSyncScanRuntimeObjectLibraries() const;
virtual bool ShouldSyncLoadRuntimeObjectLibraries() const;
virtual bool ShouldAsyncLoadRuntimeObjectLibraries() const;
virtual bool ShouldDeferScanningRuntimeLibraries() const;

// 누락된 큐 처리
virtual bool ShouldSyncLoadMissingGameplayCues() const;  // 기본: false
virtual bool ShouldAsyncLoadMissingGameplayCues() const;  // 기본: true
```

### 6.3 비동기 로딩 대기 큐

누락된 큐가 비동기 로딩 중일 때 이벤트를 캐싱:

```cpp
struct FAsyncLoadPendingGameplayCue
{
    TWeakObjectPtr<UGameplayCueSet> OwningSet;
    FGameplayTag GameplayCueTag;
    TWeakObjectPtr<AActor> TargetActor;
    EGameplayCueEvent::Type EventType;
    FGameplayCueParameters Parameters;
};

TMap<FSoftObjectPath, TArray<FAsyncLoadPendingGameplayCue>> AsyncLoadPendingGameplayCues;
```

로드 완료 시 `OnMissingCueAsyncLoadComplete()`에서 캐싱된 이벤트를 실행한다.

---

## 7. Pending Cue 배칭

### 7.1 FScopedGameplayCueSendContext

소스: `GameplayCue_Types.h`

여러 GameplayCue를 그룹화하여 네트워크 효율을 높인다:

```cpp
{
    FScopedGameplayCueSendContext ScopedContext;
    
    // 이 스코프 안에서 발생하는 모든 큐가 배칭됨
    ASC->ExecuteGameplayCue(Tag1, Context);
    ASC->ExecuteGameplayCue(Tag2, Context);
    ASC->ExecuteGameplayCue(Tag3, Context);
    
} // 스코프 끝에서 FlushPendingCues() 자동 호출
```

### 7.2 내부 메커니즘

```cpp
void StartGameplayCueSendContext();   // GameplayCueSendContextCount++
void EndGameplayCueSendContext();     // GameplayCueSendContextCount--, 0이면 Flush

virtual void FlushPendingCues();     // PendingExecuteCues 처리
FSimpleMulticastDelegate OnFlushPendingCues;  // Flush 시 브로드캐스트

virtual bool ProcessPendingCueExecute(FGameplayCuePendingExecute& PendingCue);
virtual bool DoesPendingCueExecuteMatch(FGameplayCuePendingExecute& A, FGameplayCuePendingExecute& B);
```

---

## 8. 커스터마이징

### 8.1 Manager 서브클래싱

`DefaultGame.ini`에서 커스텀 Manager 클래스 지정:

```ini
[/Script/GameplayAbilities.AbilitySystemGlobals]
GlobalGameplayCueManagerClass="/Script/MyGame.MyGameplayCueManager"
```

### 8.2 주요 오버라이드 포인트

```cpp
class UMyGameplayCueManager : public UGameplayCueManager
{
    // 에셋 필터링 (특정 에셋 건너뛰기)
    virtual bool ShouldLoadGameplayCueAssetData(const FAssetData& Data) const override;
    
    // 억제 조건 커스터마이징
    virtual bool ShouldSuppressGameplayCues(AActor* TargetActor) override;
    
    // 로딩 정책 변경
    virtual bool ShouldSyncLoadMissingGameplayCues() const override;
    virtual bool ShouldAsyncLoadMissingGameplayCues() const override;
    
    // 라우팅 커스터마이징
    virtual void RouteGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag,
        EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters,
        EGameplayCueExecutionOptions Options) override;
    
    // 유효한 경로 확장
    virtual TArray<FString> GetValidGameplayCuePaths() override;
};
```

### 8.3 이벤트 델리게이트

```cpp
// 큐 라우팅 시 브로드캐스트 (디버그/모니터링)
FOnRouteGameplayCue& OnGameplayCueRouted();
// Signature: (AActor*, FGameplayTag, EGameplayCueEvent::Type, const FGameplayCueParameters&, EGameplayCueExecutionOptions)

// Flush 시 브로드캐스트
FSimpleMulticastDelegate OnFlushPendingCues;

// Notify 추가/제거 시 (에디터)
FOnGameplayCueNotifyChange OnGameplayCueNotifyAddOrRemove;
```
