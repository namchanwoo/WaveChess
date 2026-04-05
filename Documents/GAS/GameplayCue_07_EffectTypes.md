# GameplayCue Notify 이펙트 타입 상세 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서. 소스: `GameplayCueNotifyTypes.h`

---

## 1. 개요

Notify 클래스(Burst, BurstLatent, Looping)에서 사용하는 데이터 드리븐 이펙트 시스템.
각 이펙트 타입은 독립적인 SpawnCondition과 PlacementInfo 오버라이드를 가질 수 있다.

---

## 2. BurstEffects (일회성 이펙트 세트)

```cpp
struct FGameplayCueNotify_BurstEffects
{
    TArray<FGameplayCueNotify_ParticleInfo> BurstParticles;       // 파티클들
    TArray<FGameplayCueNotify_SoundInfo> BurstSounds;             // 사운드들
    FGameplayCueNotify_CameraShakeInfo BurstCameraShake;          // 카메라 쉐이크
    FGameplayCueNotify_CameraLensEffectInfo BurstCameraLensEffect; // 렌즈 이펙트
    FGameplayCueNotify_ForceFeedbackInfo BurstForceFeedback;      // 포스 피드백
    FGameplayCueNotify_InputDevicePropertyInfo BurstDevicePropertyEffect; // 입력 디바이스
    FGameplayCueNotify_DecalInfo BurstDecal;                      // 디칼
};
```

### ExecuteEffects 호출 순서

```
1. BurstParticles -> PlayParticleEffect()
2. BurstSounds -> PlaySound()
3. BurstCameraShake -> PlayCameraShake()
4. BurstCameraLensEffect -> PlayCameraLensEffect()
5. BurstForceFeedback -> PlayForceFeedback()
6. BurstDevicePropertyEffect -> SetDeviceProperties()
7. BurstDecal -> SpawnDecal()
```

---

## 3. LoopingEffects (루핑 이펙트 세트)

```cpp
struct FGameplayCueNotify_LoopingEffects
{
    TArray<FGameplayCueNotify_ParticleInfo> LoopingParticles;       // 루핑 파티클
    TArray<FGameplayCueNotify_SoundInfo> LoopingSounds;             // 루핑 사운드
    FGameplayCueNotify_CameraShakeInfo LoopingCameraShake;          // 루핑 카메라 쉐이크
    FGameplayCueNotify_CameraLensEffectInfo LoopingCameraLensEffect; // 루핑 렌즈 이펙트
    FGameplayCueNotify_ForceFeedbackInfo LoopingForceFeedback;      // 루핑 포스 피드백
    FGameplayCueNotify_InputDevicePropertyInfo LoopingInputDevicePropertyEffect;
};

// 시작
void StartEffects(const FGameplayCueNotify_SpawnContext& SpawnContext,
                  FGameplayCueNotify_SpawnResult& OutSpawnResult) const;

// 정지
void StopEffects(FGameplayCueNotify_SpawnResult& SpawnResult) const;
```

---

## 4. 개별 이펙트 타입

### 4.1 ParticleInfo (Niagara)

```cpp
struct FGameplayCueNotify_ParticleInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    UNiagaraSystem* NiagaraSystem;      // Niagara 시스템 (Cascade 아님!)
    
    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bCastShadow : 1;             // 그림자 캐스팅
};
```

### 4.2 SoundInfo

```cpp
struct FGameplayCueNotify_SoundInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    USoundBase* Sound;                   // 재생할 사운드
    // USoundBase SoundCue -> Deprecated (5.0)
    
    float LoopingFadeOutDuration;        // 루핑 큐에서 페이드 아웃 시간
    float LoopingFadeVolumeLevel;        // 페이드 아웃 목표 볼륨

    // Sound Parameter Interface 연동
    FGameplayCueNotify_SoundParameterInterfaceInfo SoundParameterInterfaceInfo;
    // StopTriggerName: "OnStop" (기본값)

    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bUseSoundParameterInterface : 1;
};
```

### 4.3 CameraShakeInfo

```cpp
struct FGameplayCueNotify_CameraShakeInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    TSubclassOf<UCameraShakeBase> CameraShake;     // 쉐이크 클래스
    float ShakeScale;                               // 스케일 배율
    EGameplayCueNotify_EffectPlaySpace PlaySpace;   // WorldSpace or CameraSpace
    
    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bPlayInWorld : 1;             // 월드에서 모든 플레이어에게 적용
    
    // bPlayInWorld가 true일 때
    float WorldInnerRadius;              // 전체 강도 반경
    float WorldOuterRadius;              // 영향 최대 반경
    float WorldFalloffExponent;          // 감쇠 지수 (1.0 = 선형)
};
```

### 4.4 CameraLensEffectInfo

```cpp
struct FGameplayCueNotify_CameraLensEffectInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    TSubclassOf<AActor> CameraLensEffect;  // ICameraLensEffectInterface 구현 필요
    
    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bPlayInWorld : 1;
    
    float WorldInnerRadius;
    float WorldOuterRadius;
};
```

### 4.5 ForceFeedbackInfo

```cpp
struct FGameplayCueNotify_ForceFeedbackInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    UForceFeedbackEffect* ForceFeedbackEffect;
    FName ForceFeedbackTag;           // 취소용 태그 (None이면 모든 피드백 정지)
    
    uint32 bIsLooping : 1;            // 루핑 여부
    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bPlayInWorld : 1;          // 월드 공간에서 재생
    
    float WorldIntensity;             // 월드 재생 시 강도 배율
    UForceFeedbackAttenuation* WorldAttenuation;  // 거리 감쇠
};
```

### 4.6 InputDevicePropertyInfo (UE 5.x)

```cpp
struct FGameplayCueNotify_InputDevicePropertyInfo
{
    TArray<TSubclassOf<UInputDeviceProperty>> DeviceProperties;
    // DualSense 같은 입력 디바이스의 속성을 설정
};
```

### 4.7 DecalInfo

```cpp
struct FGameplayCueNotify_DecalInfo
{
    FGameplayCueNotify_SpawnCondition SpawnConditionOverride;
    FGameplayCueNotify_PlacementInfo PlacementInfoOverride;
    
    UMaterialInterface* DecalMaterial;
    FVector DecalSize;                   // 로컬 공간 크기
    
    uint32 bOverrideSpawnCondition : 1;
    uint32 bOverridePlacementInfo : 1;
    uint32 bOverrideFadeOut : 1;         // 페이드 아웃 오버라이드
    
    float FadeOutStartDelay;             // 페이드 아웃 시작 딜레이
    float FadeOutDuration;               // 페이드 아웃 시간
};
```

---

## 5. SpawnResult (스폰 결과)

모든 스폰된 이펙트의 참조를 보관:

```cpp
struct FGameplayCueNotify_SpawnResult
{
    TArray<UFXSystemComponent*> FxSystemComponents;       // Niagara 컴포넌트들
    TArray<UAudioComponent*> AudioComponents;              // 오디오 컴포넌트들
    TArray<UCameraShakeBase*> CameraShakes;                // 카메라 쉐이크들
    TArray<TScriptInterface<ICameraLensEffectInterface>> CameraLensEffects;
    UForceFeedbackComponent* ForceFeedbackComponent;       // 포스 피드백
    APlayerController* ForceFeedbackTargetPC;              // 피드백 대상 PC
    UDecalComponent* DecalComponent;                       // 디칼
    
    void Reset();  // 모든 참조 초기화
};
```

BurstLatent과 Looping에서 `BlueprintReadOnly`로 노출되어 BP에서 접근 가능.

---

## 6. 스폰 조건 정책

### LocallyControlled 정책

```cpp
enum class EGameplayCueNotify_LocallyControlledSource : uint8
{
    InstigatorActor,  // Instigator 기준으로 로컬 판단
    TargetActor,      // Target 기준으로 로컬 판단
};

enum class EGameplayCueNotify_LocallyControlledPolicy : uint8
{
    Always,    // 항상 스폰
    LocalOnly, // 로컬 제어 시에만 스폰
    NotLocal,  // 로컬 제어가 아닐 때만 스폰
};
```

### 사용 예시

```
1인칭 머즐 플래시 -> LocalOnly (소스: InstigatorActor)
  = 자신이 쏠 때만 보이는 이펙트

3인칭 피격 이펙트 -> Always
  = 모든 플레이어가 봄

카메라 쉐이크 -> LocalOnly (소스: TargetActor)  
  = 피격당한 로컬 플레이어만 쉐이크

사운드 -> Always (3D 공간 사운드)
  = 모든 플레이어가 들음
```

### Surface Type 필터링

```
AllowedSurfaceTypes: [Metal, Stone]
-> 금속이나 돌 표면에서만 이 이펙트 스폰

RejectedSurfaceTypes: [Water]
-> 물 표면에서는 이 이펙트 스폰 안 함

빈 목록 = 제한 없음
```

### ChanceToPlay

```
ChanceToPlay = 1.0  -> 항상 재생
ChanceToPlay = 0.5  -> 50% 확률
ChanceToPlay = 0.0  -> 절대 재생 안 함
```

---

## 7. 배치 정책

### AttachPolicy

```cpp
enum class EGameplayCueNotify_AttachPolicy : uint8
{
    DoNotAttach,     // Attach하지 않음 (위치 정보만 사용)
    AttachToTarget,  // 타겟 액터에 Attach
};
```

### PlacementInfo 세부 설정

| 프로퍼티 | 설명 |
|---|---|
| SocketName | 타겟의 소켓/본 이름 (None이면 루트) |
| AttachPolicy | DoNotAttach / AttachToTarget |
| AttachmentRule | KeepRelative / KeepWorld / SnapToTarget |
| bOverrideRotation | true면 RotationOverride 사용 (절대 회전) |
| bOverrideScale | true면 ScaleOverride 사용 (절대 스케일) |
