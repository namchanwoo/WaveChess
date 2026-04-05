# GameplayCue 복제 및 API 레퍼런스 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. 복제 아키텍처

### 1.1 복제 경로 개요

```
서버 ASC
   |
   +-- GE 적용 시 -> 자동 큐 발동
   |     -> NetMulticast RPC로 모든 클라이언트에 전파
   |
   +-- 직접 Execute/Add/Remove
   |     -> NetMulticast RPC
   |
   +-- 지속 큐 (Add) -> FActiveGameplayCueContainer에 추가
         -> FFastArraySerializer로 복제

클라이언트
   |
   +-- NetMulticast 수신 -> HandleGameplayCue()
   +-- FActiveGameplayCueContainer 복제 수신
         -> PreReplicatedRemove / PostReplicatedAdd
```

### 1.2 NetMulticast RPC 목록

소스: `AbilitySystemComponent.h:849-878`

```cpp
// Spec에서 큐 실행
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueExecuted_FromSpec(
    const FGameplayEffectSpecForRPC Spec, FPredictionKey PredictionKey);

// 단일 태그 + Context로 실행
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueExecuted(
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayEffectContextHandle EffectContext);

// 복수 태그 + Context로 실행
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCuesExecuted(
    const FGameplayTagContainer GameplayCueTags, FPredictionKey PredictionKey,
    FGameplayEffectContextHandle EffectContext);

// 단일 태그 + Parameters로 실행
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueExecuted_WithParams(
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayCueParameters GameplayCueParameters);

// 복수 태그 + Parameters로 실행
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCuesExecuted_WithParams(
    const FGameplayTagContainer GameplayCueTags, FPredictionKey PredictionKey,
    FGameplayCueParameters GameplayCueParameters);

// Added 이벤트 (단일 태그)
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueAdded(
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayEffectContextHandle EffectContext);

// Added + WhileActive (Spec에서)
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueAddedAndWhileActive_FromSpec(
    const FGameplayEffectSpecForRPC& Spec, FPredictionKey PredictionKey);

// Added + WhileActive (Parameters로)
UFUNCTION(NetMulticast, unreliable)
void NetMulticast_InvokeGameplayCueAddedAndWhileActive_WithParams(
    const FGameplayTag GameplayCueTag, FPredictionKey PredictionKey,
    FGameplayCueParameters GameplayCueParameters);
```

모든 RPC가 **unreliable**이다. 즉, 패킷 손실 시 큐가 누락될 수 있다.
지속 큐는 FActiveGameplayCueContainer의 reliable 복제로 보완된다.

### 1.3 FActiveGameplayCueContainer

소스: `GameplayCueInterface.h:130`

```cpp
struct FActiveGameplayCueContainer : public FFastArraySerializer
{
    TArray<FActiveGameplayCue> GameplayCues;
    
    void AddCue(const FGameplayTag& Tag, const FPredictionKey& PredictionKey,
                const FGameplayCueParameters& Parameters);
    void RemoveCue(const FGameplayTag& Tag);
    void PredictiveRemove(const FGameplayTag& Tag);
    void PredictiveAdd(const FGameplayTag& Tag, FPredictionKey& PredictionKey);
    bool HasCue(const FGameplayTag& Tag) const;
    void RemoveAllCues();
    
    bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
};

struct FActiveGameplayCue : public FFastArraySerializerItem
{
    FGameplayTag GameplayCueTag;
    FPredictionKey PredictionKey;
    FGameplayCueParameters Parameters;
    bool bPredictivelyRemoved;  // NotReplicated
    
    void PreReplicatedRemove(const FActiveGameplayCueContainer& InArray);
    void PostReplicatedAdd(const FActiveGameplayCueContainer& InArray);
};
```

### 1.4 FMinimalGameplayCueReplicationProxy

소스: `GameplayCueInterface.h:207`

대규모 네트워크 게임용 경량 복제 프록시. FActiveGameplayCueContainer 대신 사용.

```cpp
struct FMinimalGameplayCueReplicationProxy
{
    // ASC 설정
    void SetOwner(UAbilitySystemComponent* ASC);
    
    // 복제 전 데이터 복사 (PreReplication에서 호출)
    void PreReplication(const FActiveGameplayCueContainer& SourceContainer);
    
    // 네트 직렬화 (TArray가 아닌 커스텀 포맷)
    bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);
    
    void RemoveAllCues();
    
    // 소유 클라이언트 연결에서는 업데이트 건너뛰기
    void SetRequireNonOwningNetConnection(bool b);
    
    // 파라미터 초기화 커스터마이징
    TFunction<void(FGameplayCueParameters&, UAbilitySystemComponent*)> InitGameplayCueParametersFunc;
    
private:
    TArray<FGameplayTag, TInlineAllocator<16>> ReplicatedTags;
    TArray<FVector_NetQuantize, TInlineAllocator<16>> ReplicatedLocations;
    // ... 내부 관리 데이터
};
```

특징:
- FFastArraySerializer 대신 커스텀 NetSerialize 사용
- 파라미터를 축소하여 전송 (태그 + 선택적 위치만)
- 수신 측에서 InitGameplayCueParametersFunc로 파라미터 재구성
- 대역폭 절약, 서버 CPU 사용 증가

---

## 2. 예측 (Prediction)

### 2.1 GE 기반 예측

```cpp
// 클라이언트가 GE를 예측 적용하면:
// 1. 로컬에서 큐 이벤트 발동 (OnActive + WhileActive)
// 2. 서버에서 GE가 복제되면, PredictionKey로 중복 체크
// 3. 이미 예측됨 -> 큐 이벤트 건너뜀
// 4. 예측 실패 -> Removed 이벤트로 롤백

// GameplayEffect.cpp 내부
void FActiveGameplayEffect::PostReplicatedAdd(...)
{
    if (InArray.HasPredictedEffectWithPredictedKey(PredictionKey))
    {
        ShouldInvokeGameplayCueEvents = false;  // 이미 예측함
    }
}
```

### 2.2 직접 호출 예측

```cpp
// FPredictionKey 기반
ASC->AddGameplayCue(CueTag, Params);
// PredictionKey가 있으면 PredictiveAdd 수행
// 서버 확인 후 중복 방지

ASC->RemoveGameplayCue(CueTag);
// PredictiveRemove로 마킹
// OnRep에서 중복 제거 방지
```

### 2.3 OnPredictiveGameplayCueCatchup

```cpp
// 예측 실패 캐치업
virtual void OnPredictiveGameplayCueCatchup(FGameplayTag Tag);
// 예측적으로 추가된 큐가 서버에서 거부된 경우 태그 카운트 제거 + OnRemove 호출
```

---

## 3. API 전체 레퍼런스

### 3.1 UAbilitySystemComponent 큐 API

| 메서드 | 복제 | 용도 |
|---|---|---|
| `ExecuteGameplayCue(Tag, Context)` | NetMulticast | 일회성 실행 (Executed) |
| `ExecuteGameplayCue(Tag, Params)` | NetMulticast | 일회성 실행 (Parameters) |
| `AddGameplayCue(Tag, Context)` | 복제 (Container) | 지속 큐 추가 (OnActive+WhileActive) |
| `AddGameplayCue(Tag, Params)` | 복제 (Container) | 지속 큐 추가 |
| `RemoveGameplayCue(Tag)` | 복제 (Container) | 지속 큐 제거 (Removed) |
| `RemoveAllGameplayCues()` | 복제 | 모든 독립 큐 제거 |
| `AddGameplayCue_MinimalReplication(Tag, Context)` | Minimal Proxy | 경량 추가 |
| `RemoveGameplayCue_MinimalReplication(Tag)` | Minimal Proxy | 경량 제거 |
| `IsGameplayCueActive(Tag)` | 로컬 | 활성 상태 폴링 |
| `InvokeGameplayCueEvent(Spec, EventType)` | 로컬 | 외부 소스 이벤트 |
| `InvokeGameplayCueEvent(Tag, EventType, Context)` | 로컬 | 외부 소스 이벤트 |
| `InvokeGameplayCueEvent(Tag, EventType, Params)` | 로컬 | 외부 소스 이벤트 |
| `InitDefaultGameplayCueParameters(Params)` | - | 기본 파라미터 초기화 |
| `IsReadyForGameplayCues()` | - | 큐 수신 준비 확인 |
| `HandleDeferredGameplayCues(Container)` | - | 지연된 큐 처리 |

### 3.2 UGameplayCueManager API

| 메서드 | 설명 |
|---|---|
| `HandleGameplayCues(Actor, Tags, Event, Params, Options)` | 메인 디스패치 (다중 태그) |
| `HandleGameplayCue(Actor, Tag, Event, Params, Options)` | 메인 디스패치 (단일 태그) |
| `ShouldSuppressGameplayCues(Actor)` | 억제 판단 |
| `TranslateGameplayCue(Tag, Actor, Params)` | 태그 변환 |
| `RouteGameplayCue(Actor, Tag, Event, Params, Options)` | 라우팅 |
| `AddGameplayCue_NonReplicated(Target, Tag, Params)` | 비복제 추가 (static) |
| `RemoveGameplayCue_NonReplicated(Target, Tag, Params)` | 비복제 제거 (static) |
| `ExecuteGameplayCue_NonReplicated(Target, Tag, Params)` | 비복제 실행 (static) |
| `GetInstancedCueActor(Target, Class, Params)` | 인스턴스 가져오기/생성 |
| `EndGameplayCuesFor(Actor)` | 액터의 모든 큐 종료 |
| `NotifyGameplayCueActorFinished(Actor)` | 재활용/파괴 통지 |
| `NotifyGameplayCueActorEndPlay(Actor)` | EndPlay 통지 |
| `GetRuntimeCueSet()` | 런타임 CueSet 가져오기 |
| `InitializeRuntimeObjectLibrary()` | 런타임 라이브러리 초기화 |
| `AddGameplayCueNotifyPath(Path, bRescan)` | 검색 경로 추가 |
| `RemoveGameplayCueNotifyPath(Path, bRescan)` | 검색 경로 제거 |
| `FinishLoadingGameplayCueNotifies()` | 로딩 완료 대기 |
| `OnGameplayCueRouted()` | 라우팅 이벤트 델리게이트 |
| `IsGameplayCueRecylingEnabled()` | 재활용 활성화 여부 (static) |
| `GetCachedWorldForGameplayCueNotifies()` | 캐싱된 월드 (static) |
| `ResetPreallocation(World)` | 사전 할당 초기화 |
| `UpdatePreallocation(World)` | 사전 할당 업데이트 |

### 3.3 UGameplayCueFunctionLibrary API (Blueprint)

| 메서드 | BP 표시명 | 설명 |
|---|---|---|
| `MakeGameplayCueParametersFromHitResult(Hit)` | - | HitResult에서 파라미터 생성 |
| `ExecuteGameplayCueOnActor(Target, Tag, Params)` | "Execute GameplayCue On Actor (Burst)" | 일회성 실행 |
| `AddGameplayCueOnActor(Target, Tag, Params)` | "Add GameplayCue On Actor (Looping)" | 지속 추가 |
| `RemoveGameplayCueOnActor(Target, Tag, Params)` | "Remove GameplayCue On Actor (Looping)" | 지속 제거 |

### 3.4 UGameplayCueNotify_Static 가상 함수

| 메서드 | 설명 |
|---|---|
| `HandlesEvent(EventType)` | 이벤트 타입 처리 여부 |
| `HandleGameplayCue(Target, EventType, Params)` | 큐 처리 디스패처 |
| `OnExecute_Implementation(Target, Params) const` | Executed 이벤트 |
| `OnActive_Implementation(Target, Params) const` | OnActive 이벤트 |
| `WhileActive_Implementation(Target, Params) const` | WhileActive 이벤트 |
| `OnRemove_Implementation(Target, Params) const` | Removed 이벤트 |
| `OnOwnerDestroyed()` | 소유자 파괴 시 |

### 3.5 AGameplayCueNotify_Actor 가상 함수

| 메서드 | 설명 |
|---|---|
| `HandlesEvent(EventType)` | 이벤트 타입 처리 여부 |
| `HandleGameplayCue(Target, EventType, Params)` | 큐 처리 디스패처 |
| `OnExecute_Implementation(Target, Params)` | Executed 이벤트 |
| `OnActive_Implementation(Target, Params)` | OnActive/OnBurst |
| `WhileActive_Implementation(Target, Params)` | WhileActive/OnBecomeRelevant |
| `OnRemove_Implementation(Target, Params)` | OnRemove/OnCeaseRelevant |
| `Recycle()` | 풀에 반환, 상태 초기화 |
| `ReuseAfterRecycle()` | 풀에서 꺼내 재사용 |
| `K2_EndGameplayCue()` | 수동 종료 (BP 호출용) |
| `GameplayCueFinishedCallback()` | 종료 콜백 |
| `GameplayCuePendingRemove()` | 제거 대기 확인 |

### 3.6 IGameplayCueInterface

| 메서드 | 설명 |
|---|---|
| `HandleGameplayCue(Self, Tag, EventType, Params)` | 단일 큐 처리 |
| `HandleGameplayCues(Self, Tags, EventType, Params)` | 다중 큐 처리 |
| `ShouldAcceptGameplayCue(Self, Tag, EventType, Params)` | 큐 수락 여부 |
| `GetGameplayCueSets(OutSets)` | 커스텀 CueSet 제공 |
| `GameplayCueDefaultHandler(EventType, Params)` | 기본 핸들러 |
| `ForwardGameplayCueToParent()` | 부모 핸들러로 전달 |

---

## 4. 설정 파일 레퍼런스

### DefaultGame.ini

```ini
[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]
; GameplayCue Notify 검색 경로
+GameplayCueNotifyPaths="/Game/Effects/GameplayCues"

[/Script/GameplayAbilities.AbilitySystemGlobals]
; 커스텀 Manager 클래스 (선택사항)
GlobalGameplayCueManagerClass="/Script/MyGame.MyGameplayCueManager"

; 레거시 경로 설정 (5.5 deprecated 예고)
+GameplayCueNotifyPaths="/Game/Effects/GameplayCues"
```

### 콘솔 변수

| CVar | 기본값 | 설명 |
|---|---|---|
| `AbilitySystem.DisableGameplayCues` | 0 | 모든 큐 비활성화 |
| `AbilitySystem.DisplayGameplayCues` | 0 | 월드 텍스트 표시 |
| `AbilitySystem.GameplayCue.DisplayDuration` | 5.0 | 표시 시간 |
| `AbilitySystem.GameplayCue.RunOnDedicatedServer` | 0 | DS 실행 허용 |
| `AbilitySystem.GameplayCueActorRecycle` | 1 | Actor 재활용 |
| `AbilitySystem.GameplayCueActorRecycleDebug` | 0 | 재활용 디버그 |
| `AbilitySystem.LogGameplayCueActorSpawning` | 0 | 스폰 로그 |
| `AbilitySystem.GameplayCue.EnableSuppressCuesOnGameplayCueManager` | true | ASC 억제 존중 |
| `AbilitySystem.Fix.SkipUnmappedReferencesCheckForGameplayCues` | true | 미매핑 참조 체크 건너뛰기 |
