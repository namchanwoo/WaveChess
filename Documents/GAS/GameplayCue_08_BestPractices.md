# GameplayCue 성능 최적화 및 베스트 프랙티스 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. 성능 최적화

### 1.1 Actor 풀링/재활용 활용

Actor 기반 Notify(BurstLatent, Looping)는 스폰/파괴 비용이 크다.

```cpp
// Notify 클래스에서 사전 할당 수 설정
NumPreallocatedInstances = 5;  // 게임 시작 시 5개 미리 스폰

// Recycle()을 반드시 올바르게 구현
virtual bool Recycle() override
{
    // 1. 모든 이펙트 정지/제거
    // 2. 상태 변수 초기화
    // 3. Super::Recycle() 호출
    // 4. 절대 DestroyActor() 호출하지 말 것!
    Super::Recycle();
    MyCustomState = DefaultValue;
    return true;  // false면 재활용 거부 -> 파괴
}
```

CVar로 제어:
```
AbilitySystem.GameplayCueActorRecycle=1   (활성화, 기본값)
AbilitySystem.GameplayCueActorRecycleDebug=1  (디버그 시)
```

### 1.2 검색 경로 최소화

```ini
; BAD - 전체 /Game/ 스캔 (대규모 프로젝트에서 매우 느림)
[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]
; (미설정 시 자동으로 /Game/ 전체 스캔)

; GOOD - 필요한 경로만 지정
[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]
+GameplayCueNotifyPaths="/Game/Effects/GameplayCues"
+GameplayCueNotifyPaths="/Game/Characters/GameplayCues"
```

### 1.3 Burst vs BurstLatent 선택

| | Burst (UObject) | BurstLatent (AActor) |
|---|---|---|
| 메모리 | 낮음 (CDO 1개) | 높음 (인스턴스별) |
| 스폰 비용 | 없음 | SpawnActor 비용 |
| GC 압력 | 낮음 | 재활용 풀 관리 필요 |
| 기능 | 제한적 (Latent 불가) | Timeline, Delay 가능 |

**원칙**: Timeline/Delay가 불필요하면 반드시 Burst를 사용한다.

### 1.4 네트워크 최적화

```cpp
// FScopedGameplayCueSendContext로 배칭
{
    FScopedGameplayCueSendContext Scope;
    ASC->ExecuteGameplayCue(Tag1, Context);
    ASC->ExecuteGameplayCue(Tag2, Context);
    // 스코프 끝에서 한 번에 전송
}

// Minimal Replication Proxy 사용 (대규모 게임)
// 파라미터를 축소하여 대역폭 절약
FMinimalGameplayCueReplicationProxy MinimalProxy;
MinimalProxy.SetOwner(ASC);
```

### 1.5 Dedicated Server 비용 제거

기본적으로 Dedicated Server에서는 큐가 억제된다.
서버에서 필요한 경우만 활성화:

```
AbilitySystem.GameplayCue.RunOnDedicatedServer=0  (기본, 서버에서 억제)
```

---

## 2. 일반 베스트 프랙티스

### 2.1 태그 설계

```
# GOOD - 명확한 계층 구조
GameplayCue.Character.Hit.Physical
GameplayCue.Character.Hit.Fire
GameplayCue.Character.Death

# BAD - 너무 평평하거나 일관성 없음
GameplayCue.PhysicalHit
GameplayCue.fire_hit
GameplayCue.CharacterDeath
```

### 2.2 Override 활용

```
GameplayCue.Character.Hit          -> 기본 히트 이펙트 (IsOverride=false)
GameplayCue.Character.Hit.Physical -> 물리 히트 이펙트 (IsOverride=true)
GameplayCue.Character.Hit.Fire     -> 불 히트 이펙트 (IsOverride=true)

물리 히트 시: Physical 핸들러만 실행 (Override이므로 부모 Character.Hit는 건너뜀)
미등록 타입 히트 시: Character.Hit 폴백 실행
```

### 2.3 GE vs 직접 호출 선택

```
GE에 큐를 넣어야 하는 경우:
- 데미지/힐 등 GE가 이미 존재할 때
- 서버 권한 복제가 필요할 때
- GE의 레벨/크기와 연동해야 할 때

ASC->ExecuteGameplayCue()를 써야 하는 경우:
- Ability에서 독립적인 일회성 이펙트
- GE 없이 큐만 발동할 때
- 커스텀 파라미터가 필요할 때

NonReplicated를 써야 하는 경우:
- 애니메이션에서 발동 (이미 복제됨)
- 로컬 전용 이펙트
- ASC가 없는 액터
```

### 2.4 인스턴싱 전략

```cpp
// 단순 이펙트 (파티클만) -> 고유 인스턴싱 불필요
bUniqueInstancePerInstigator = false;
bUniqueInstancePerSourceObject = false;

// 빔 이펙트 (Instigator -> Target) -> Instigator별 고유
bUniqueInstancePerInstigator = true;

// 무기별 이펙트 -> SourceObject별 고유
bUniqueInstancePerSourceObject = true;
```

### 2.5 정리(Cleanup) 전략

```cpp
// 자동 정리 (권장)
bAutoDestroyOnRemove = true;
AutoDestroyDelay = 0.0f;  // 즉시 정리

// 여운 있는 정리 (파티클이 자연스럽게 소멸되게)
bAutoDestroyOnRemove = true;
AutoDestroyDelay = 2.0f;  // 2초 후 정리

// 수동 정리 (복잡한 로직)
bAutoDestroyOnRemove = false;
// 적절한 시점에 K2_EndGameplayCue() 호출
```

---

## 3. C++ 구현 패턴

### 3.1 커스텀 Static Notify

```cpp
// MyBurstNotify.h
UCLASS()
class UMyBurstNotify : public UGameplayCueNotify_Static
{
    GENERATED_BODY()

protected:
    virtual bool OnExecute_Implementation(AActor* Target,
        const FGameplayCueParameters& Parameters) const override;

    UPROPERTY(EditDefaultsOnly, Category = "Effects")
    TObjectPtr<UNiagaraSystem> ImpactFX;

    UPROPERTY(EditDefaultsOnly, Category = "Effects")
    TObjectPtr<USoundBase> ImpactSound;
};

// MyBurstNotify.cpp
bool UMyBurstNotify::OnExecute_Implementation(AActor* Target,
    const FGameplayCueParameters& Parameters) const
{
    if (UWorld* World = Target->GetWorld())
    {
        FVector Loc = Parameters.Location;
        FRotator Rot = Parameters.Normal.Rotation();
        
        if (ImpactFX)
        {
            UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ImpactFX, Loc, Rot);
        }
        if (ImpactSound)
        {
            UGameplayStatics::PlaySoundAtLocation(World, ImpactSound, Loc);
        }
    }
    return false; // false = 부모 태그 핸들러도 호출 허용
}
```

### 3.2 커스텀 Looping Notify

```cpp
// MyBuffNotify.h
UCLASS()
class AMyBuffNotify : public AGameplayCueNotify_Actor
{
    GENERATED_BODY()

public:
    AMyBuffNotify();

protected:
    virtual bool OnActive_Implementation(AActor* Target,
        const FGameplayCueParameters& Parameters) override;
    virtual bool WhileActive_Implementation(AActor* Target,
        const FGameplayCueParameters& Parameters) override;
    virtual bool OnRemove_Implementation(AActor* Target,
        const FGameplayCueParameters& Parameters) override;
    virtual bool Recycle() override;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNiagaraComponent> AuraFX;
};

// MyBuffNotify.cpp
AMyBuffNotify::AMyBuffNotify()
{
    bAutoDestroyOnRemove = true;
    bAutoAttachToOwner = true;
    NumPreallocatedInstances = 3;
    
    AuraFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AuraFX"));
    AuraFX->SetupAttachment(RootComponent);
    AuraFX->bAutoActivate = false;
}

bool AMyBuffNotify::OnActive_Implementation(AActor* Target,
    const FGameplayCueParameters& Parameters)
{
    // 시작 이펙트
    return false;
}

bool AMyBuffNotify::WhileActive_Implementation(AActor* Target,
    const FGameplayCueParameters& Parameters)
{
    if (AuraFX)
    {
        AuraFX->Activate();
    }
    return false;
}

bool AMyBuffNotify::OnRemove_Implementation(AActor* Target,
    const FGameplayCueParameters& Parameters)
{
    if (AuraFX)
    {
        AuraFX->Deactivate();
    }
    return false;
}

bool AMyBuffNotify::Recycle()
{
    if (AuraFX)
    {
        AuraFX->Deactivate();
    }
    return Super::Recycle();  // 반드시 호출
}
```

### 3.3 IGameplayCueInterface 구현

```cpp
// MyCharacter.h
UCLASS()
class AMyCharacter : public ACharacter, public IGameplayCueInterface
{
    GENERATED_BODY()

public:
    // 큐 수락 여부 결정
    virtual bool ShouldAcceptGameplayCue(UObject* Self, FGameplayTag GameplayCueTag,
        EGameplayCueEvent::Type EventType,
        const FGameplayCueParameters& Parameters) override;

    // 큐 직접 처리
    virtual void HandleGameplayCue(UObject* Self, FGameplayTag GameplayCueTag,
        EGameplayCueEvent::Type EventType,
        const FGameplayCueParameters& Parameters) override;
};

// MyCharacter.cpp
bool AMyCharacter::ShouldAcceptGameplayCue(UObject* Self, FGameplayTag GameplayCueTag,
    EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
    // 죽는 중이면 새 큐 거부
    if (bIsDying && EventType != EGameplayCueEvent::Removed)
    {
        return false;
    }
    return true;
}
```

---

## 4. 일반적 함정 (Gotchas)

### 4.1 Dedicated Server에서 실행되지 않음

기본적으로 큐는 DS에서 실행되지 않는다.
서버에서 큐 기반 로직을 수행하면 안 된다.

### 4.2 const 함수 주의 (Static Notify)

UGameplayCueNotify_Static의 이벤트 함수는 모두 `const`이다.
멤버 변수를 수정하려면 `mutable`이 필요하지만, CDO에서 호출되므로 상태 유지가 의미 없다.

### 4.3 Recycle에서 DestroyActor 금지

```cpp
// BAD
bool AMyNotify::Recycle()
{
    DestroyActor();  // 풀링 시스템 깨짐!
    return true;
}

// GOOD
bool AMyNotify::Recycle()
{
    // 상태만 초기화
    MyEffect->Deactivate();
    return Super::Recycle();
}
```

### 4.4 OnBurst는 BlueprintImplementableEvent

Burst, BurstLatent의 `OnBurst()`는 `BlueprintImplementableEvent`이다.
C++에서 `_Implementation`을 오버라이드할 수 없다. `OnExecute_Implementation()`을 대신 오버라이드하라.

### 4.5 반환값의 의미

OnExecute, OnActive, WhileActive, OnRemove의 반환값:
- `false`: 부모 태그 핸들러에게 전달 (체인 계속)
- `true`: 여기서 처리 완료 (더 이상 체인하지 않음)

### 4.6 FActiveGameplayCueContainer 복제

지속 큐는 `FActiveGameplayCueContainer`를 통해 복제된다.
이것은 `FFastArraySerializer`를 사용하므로 효율적이지만, 대량의 큐가 빈번히 변경되면 부하가 된다.

---

## 5. 디버그 방법

### 5.1 CVar로 시각화

```
// 월드에 큐 이벤트 텍스트 표시
AbilitySystem.DisplayGameplayCues 1

// 텍스트 표시 시간 조정
AbilitySystem.GameplayCue.DisplayDuration 10

// 모든 큐 비활성화 (이펙트 없이 게임 테스트)
AbilitySystem.DisableGameplayCues 1

// Actor 스폰 로그
AbilitySystem.LogGameplayCueActorSpawning 1

// 재활용 디버그 로그
AbilitySystem.GameplayCueActorRecycleDebug 1
```

### 5.2 매니저 정보 출력

```cpp
UGameplayCueManager* GCM = UAbilitySystemGlobals::Get().GetGameplayCueManager();
GCM->PrintGameplayCueNotifyMap();         // 등록된 Notify 맵 출력
GCM->PrintLoadedGameplayCueNotifyClasses(); // 로드된 클래스 목록 출력
```

### 5.3 Translator 디버그

```
Log LogGameplayCueTranslator Verbose
GameplayCue.PrintGameplayCueTranslator
GameplayCue.BuildGameplayCueTranslator
```

### 5.4 OnGameplayCueRouted 이벤트

```cpp
UGameplayCueManager* GCM = UAbilitySystemGlobals::Get().GetGameplayCueManager();
GCM->OnGameplayCueRouted().AddLambda(
    [](AActor* Actor, FGameplayTag Tag, EGameplayCueEvent::Type Event,
       const FGameplayCueParameters& Params, EGameplayCueExecutionOptions Options)
    {
        UE_LOG(LogTemp, Log, TEXT("GameplayCue Routed: %s on %s, Event: %d"),
            *Tag.ToString(), *GetNameSafe(Actor), (int32)Event);
    });
```
