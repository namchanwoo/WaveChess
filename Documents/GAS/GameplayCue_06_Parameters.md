# FGameplayCueParameters 상세 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서. 소스: `GameplayEffectTypes.h:841`

---

## 1. 구조체 정의

```cpp
USTRUCT(BlueprintType)
struct FGameplayCueParameters
{
    // --- 크기/강도 ---
    
    // GE 크기의 정규화 값 (0.0~1.0). "이펙트가 얼마나 강한지" (0=최소, 1=최대)
    float NormalizedMagnitude;
    
    // GE의 실제 최종 크기 값. 숫자 표시 등 정보용
    float RawMagnitude;

    // --- 컨텍스트 ---
    
    // 이펙트 컨텍스트 (HitResult, SourceObject 등 포함)
    FGameplayEffectContextHandle EffectContext;
    
    // 이 특정 핸들러와 매칭된 태그 이름 (계층 매칭 시 실제 매칭 포인트)
    // NotReplicated - 로컬에서만 설정됨
    mutable FGameplayTag MatchedTagName;
    
    // 원래 GameplayCue 태그 (변환 전 원본)
    // NotReplicated - 로컬에서만 설정됨
    mutable FGameplayTag OriginalTag;

    // --- 태그 ---
    
    // GE Spec에서 수집한 소스 태그
    FGameplayTagContainer AggregatedSourceTags;
    
    // GE Spec에서 수집한 타겟 태그
    FGameplayTagContainer AggregatedTargetTags;

    // --- 위치/방향 ---
    
    // 큐가 발생한 위치 (10비트 양자화)
    FVector_NetQuantize10 Location;
    
    // 임팩트의 법선 방향 (법선 양자화)
    FVector_NetQuantizeNormal Normal;

    // --- 액터 참조 ---
    
    // Instigator 액터 (ASC를 소유한 액터)
    TWeakObjectPtr<AActor> Instigator;
    
    // 실제로 데미지를 가한 물리 액터 (무기, 투사체 등)
    TWeakObjectPtr<AActor> EffectCauser;
    
    // 이펙트를 생성한 객체 (액터 또는 정적 오브젝트)
    TWeakObjectPtr<const UObject> SourceObject;
    
    // 히트의 물리 재질
    TWeakObjectPtr<const UPhysicalMaterial> PhysicalMaterial;

    // --- 레벨 ---
    
    // GameplayEffect의 레벨
    int32 GameplayEffectLevel;  // 기본값: 1
    
    // Ability의 레벨
    int32 AbilityLevel;  // 기본값: 1

    // --- 추가 옵션 ---
    
    // "항상 이 컴포넌트에 FX를 Attach하라" 지정
    TWeakObjectPtr<USceneComponent> TargetAttachComponent;
    
    // Minimal Replication Proxy 사용 시 위치 복제 여부
    bool bReplicateLocationWhenUsingMinimalRepProxy = false;
    
    // 원본 GE가 아직 활성 상태인지 여부
    bool bGameplayEffectActive = false;
};
```

---

## 2. 생성자

```cpp
// 기본 생성자
FGameplayCueParameters()
    : NormalizedMagnitude(0.0f)
    , RawMagnitude(0.0f)
    , Location(ForceInitToZero)
    , Normal(ForceInitToZero)
    , GameplayEffectLevel(1)
    , AbilityLevel(1)
{}

// GE Spec에서 생성 (UAbilitySystemGlobals에서 오버라이드 가능)
FGameplayCueParameters(const FGameplayEffectSpecForRPC& Spec);

// EffectContext에서 생성
FGameplayCueParameters(const FGameplayEffectContextHandle& EffectContext);
```

---

## 3. 파라미터 설정 방법

### 3.1 GE에서 자동 설정

GE를 통해 큐가 발동되면 파라미터가 자동으로 채워진다:
- `EffectContext`: GE Spec의 컨텍스트
- `NormalizedMagnitude`: GE의 MagnitudeAttribute를 MinLevel/MaxLevel로 정규화
- `RawMagnitude`: 수정된 어트리뷰트의 실제 값
- `AggregatedSourceTags`: GE Spec의 소스 태그
- `AggregatedTargetTags`: GE Spec의 타겟 태그
- `GameplayEffectLevel`: GE의 레벨
- `AbilityLevel`: EffectContext에서 가져온 Ability 레벨

### 3.2 수동 설정

```cpp
FGameplayCueParameters Params;

// HitResult에서 생성 (편의 함수)
Params = UGameplayCueFunctionLibrary::MakeGameplayCueParametersFromHitResult(HitResult);

// 또는 수동으로 개별 설정
Params.Location = HitResult.ImpactPoint;
Params.Normal = HitResult.ImpactNormal;
Params.PhysicalMaterial = HitResult.PhysMaterial.Get();
Params.Instigator = InstigatorActor;
Params.EffectCauser = ProjectileActor;
Params.NormalizedMagnitude = 0.8f;
Params.RawMagnitude = 150.0f;  // 실제 데미지 값 등

// EffectContext로부터
FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
Context.AddInstigator(InstigatorActor, EffectCauserActor);
Context.AddHitResult(HitResult);
Params.EffectContext = Context;
```

### 3.3 ASC 기본값 초기화

```cpp
// AbilitySystemComponent.h
virtual void InitDefaultGameplayCueParameters(FGameplayCueParameters& Parameters);
// ASC의 Owner(Instigator)와 AvatarActor(EffectCauser)로 기본값 설정
```

---

## 4. Notify에서 파라미터 사용

### 4.1 C++ Notify에서

```cpp
bool UMyBurstNotify::OnExecute_Implementation(AActor* Target,
    const FGameplayCueParameters& Parameters) const
{
    // 위치에 파티클 스폰
    if (!Parameters.Location.IsZero())
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), MyNiagaraSystem,
            Parameters.Location, Parameters.Normal.Rotation());
    }

    // Instigator에서 정보 추출
    if (AActor* Instigator = Parameters.Instigator.Get())
    {
        // Instigator 기반 로직
    }

    // 크기에 따른 이펙트 스케일링
    float Scale = FMath::Lerp(0.5f, 2.0f, Parameters.NormalizedMagnitude);

    // 물리 재질별 분기
    if (const UPhysicalMaterial* PhysMat = Parameters.PhysicalMaterial.Get())
    {
        EPhysicalSurface Surface = PhysMat->SurfaceType;
        // Surface에 따른 다른 이펙트
    }

    // GE가 아직 활성인지 확인
    if (Parameters.bGameplayEffectActive)
    {
        // Duration/Infinite GE가 활성 상태
    }

    return false; // false: 부모 핸들러도 호출, true: 여기서 중단
}
```

### 4.2 BP에서 접근

모든 프로퍼티가 `BlueprintReadWrite`이므로 BP에서 직접 접근 가능:
- `Parameters.Location` -> 위치
- `Parameters.Normal` -> 법선
- `Parameters.NormalizedMagnitude` -> 강도 (0-1)
- `Parameters.Instigator` -> 원인 액터
- `Parameters.EffectCauser` -> 물리적 원인 액터
- `Parameters.EffectContext` -> 전체 컨텍스트 핸들
- `Parameters.PhysicalMaterial` -> 물리 재질

---

## 5. SpawnContext와 파라미터 연동

소스: `GameplayCueNotifyTypes.h`

### FGameplayCueNotify_SpawnContext

파라미터에서 추출한 스폰 정보를 담는 임시 구조체:

```cpp
struct FGameplayCueNotify_SpawnContext
{
    FGameplayCueNotify_SpawnContext(UWorld* InWorld, AActor* InTargetActor,
                                   const FGameplayCueParameters& InCueParameters);
    
    UWorld* World;
    AActor* TargetActor;
    const FGameplayCueParameters& CueParameters;
    const FHitResult* HitResult;              // EffectContext에서 추출
    USceneComponent* TargetComponent;         // TargetAttachComponent 또는 RootComponent
    EPhysicalSurface SurfaceType;             // PhysicalMaterial에서 추출
};
```

### 스폰 조건 (FGameplayCueNotify_SpawnCondition)

```cpp
struct FGameplayCueNotify_SpawnCondition
{
    // 로컬 제어 소스 (Instigator or Target)
    EGameplayCueNotify_LocallyControlledSource LocallyControlledSource;
    
    // 로컬 제어 정책 (Always, LocalOnly, NotLocal)
    EGameplayCueNotify_LocallyControlledPolicy LocallyControlledPolicy;
    
    // 재생 확률 (0.0~1.0)
    float ChanceToPlay;
    
    // 허용/거부 표면 타입 목록
    TArray<TEnumAsByte<EPhysicalSurface>> AllowedSurfaceTypes;
    TArray<TEnumAsByte<EPhysicalSurface>> RejectedSurfaceTypes;
};
```

### 배치 정보 (FGameplayCueNotify_PlacementInfo)

```cpp
struct FGameplayCueNotify_PlacementInfo
{
    FName SocketName;                            // 타겟의 소켓/본 이름
    EGameplayCueNotify_AttachPolicy AttachPolicy; // DoNotAttach or AttachToTarget
    EAttachmentRule AttachmentRule;               // Attach 시 트랜스폼 규칙
    
    uint32 bOverrideRotation : 1;                // 회전 오버라이드 활성화
    uint32 bOverrideScale : 1;                   // 스케일 오버라이드 활성화
    FRotator RotationOverride;                   // 회전 오버라이드 값
    FVector ScaleOverride;                       // 스케일 오버라이드 값
};
```

---

## 6. 복제 관련 주의사항

### 복제되는 필드

FGameplayCueParameters의 대부분의 필드는 복제된다.

### 복제되지 않는 필드 (NotReplicated)

```cpp
mutable FGameplayTag MatchedTagName;   // 로컬 매칭 결과
mutable FGameplayTag OriginalTag;      // 로컬 변환 전 원본
```

### 양자화

```cpp
FVector_NetQuantize10 Location;       // 10비트 정밀도 양자화
FVector_NetQuantizeNormal Normal;     // 법선 양자화 (16비트)
```

### Minimal Replication Proxy

```cpp
bool bReplicateLocationWhenUsingMinimalRepProxy = false;
// FMinimalGameplayCueReplicationProxy 사용 시 Location 복제 여부
// 기본 false -> 위치 정보 없이 복제 (대역폭 절약)
// true로 설정하면 ReplicatedLocations에 포함됨
```

---

## 7. 커스터마이징

### UAbilitySystemGlobals 오버라이드

```cpp
// AbilitySystemGlobals.h
// FGameplayCueParameters 생성을 커스터마이징할 수 있는 가상 함수
virtual void InitGameplayCueParameters(FGameplayCueParameters& CueParameters,
    const FGameplayEffectSpecForRPC& Spec);
virtual void InitGameplayCueParameters_GESpec(FGameplayCueParameters& CueParameters,
    const FGameplayEffectSpec& Spec);
```

프로젝트별로 커스텀 데이터를 FGameplayCueParameters에 채울 수 있다.
