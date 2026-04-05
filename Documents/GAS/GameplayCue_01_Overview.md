# GameplayCue 시스템 개요 및 아키텍처 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서. 경로: `Engine/Plugins/Runtime/GameplayAbilities/`

---

## 1. GameplayCue란?

GameplayCue는 GAS(Gameplay Ability System)에서 **코스메틱(시각/청각) 효과를 게임 로직과 분리**하기 위한 시스템이다.
폭발 파티클, 피격 사운드, 카메라 쉐이크, 디칼 등 "게임 결과에 영향을 주지 않는 효과"를 관리한다.

핵심 설계 원칙:
- **서버에서 실행하지 않음**: Dedicated Server에서는 기본적으로 GameplayCue를 억제한다
- **태그 기반 디스패치**: `GameplayCue.` 접두사를 가진 FGameplayTag로 특정 Notify 클래스를 찾아 실행한다
- **GE 연동 또는 독립 실행**: GameplayEffect의 일부로 자동 발동하거나, Ability에서 직접 호출할 수 있다

---

## 2. 전체 아키텍처

```
[GameplayEffect / GameplayAbility / 직접 호출]
                    |
                    v
        UAbilitySystemComponent
        (Execute/Add/Remove GameplayCue)
                    |
                    v
           UGameplayCueManager  (싱글톤)
           - ShouldSuppressGameplayCues()  : 억제 판단
           - TranslateGameplayCue()        : 태그 변환
           - RouteGameplayCue()            : 디스패치
                    |
          +---------+---------+
          |                   |
          v                   v
   UGameplayCueSet      IGameplayCueInterface
   (태그 -> Notify 매핑)   (액터 직접 처리)
          |
          v
   GCN Notify Classes
   - UGameplayCueNotify_Static  (UObject 기반, 비인스턴스)
   - AGameplayCueNotify_Actor   (AActor 기반, 인스턴스)
```

---

## 3. 이벤트 타입 (EGameplayCueEvent)

소스: `GameplayEffectTypes.h:965`

```cpp
namespace EGameplayCueEvent
{
    enum Type : int
    {
        OnActive,     // Duration GE 최초 적용 시 (클라이언트가 적용 시점을 목격한 경우만)
        WhileActive,  // Duration GE가 활성 상태일 때 (Join-in-progress 포함)
        Executed,     // Instant GE 실행 시, 또는 Periodic GE의 매 틱
        Removed       // Duration GE 제거 시
    };
};
```

### 이벤트 흐름 매핑

| GE Duration 타입 | 발동 시점 | EGameplayCueEvent |
|---|---|---|
| Instant | 적용 즉시 | `Executed` |
| Has Duration | 적용 시 | `OnActive` + `WhileActive` |
| Has Duration | 매 주기(Period) | `Executed` |
| Has Duration | 만료/제거 시 | `Removed` |
| Infinite | 적용 시 | `OnActive` + `WhileActive` |
| Infinite | 제거 시 | `Removed` |

---

## 4. GameplayCue 처리 흐름 (상세)

`UGameplayCueManager::HandleGameplayCue()` 소스 분석:

```
1. ShouldSuppressGameplayCues() 체크
   - DisableGameplayCues CVar가 켜져있으면 억제
   - TargetActor가 null이면 억제
   - Dedicated Server이고 GameplayCueRunOnDedicatedServer==0 이면 억제

2. TranslateGameplayCue()
   - FGameplayCueTranslationManager::TranslateTag() 호출
   - 등록된 UGameplayCueTranslator 규칙에 따라 태그를 런타임에 변환

3. RouteGameplayCue()
   a. Parameters.OriginalTag 설정 (아직 없는 경우)
   b. IGameplayCueInterface::ShouldAcceptGameplayCue() 체크
   c. OnRouteGameplayCue 이벤트 브로드캐스트 (디버그용)
   d. 디버그 표시 (DisplayGameplayCues CVar)
   e. RuntimeGameplayCueObjectLibrary.CueSet->HandleGameplayCue() 호출
      - UGameplayCueSet에서 태그에 매핑된 Notify 클래스를 찾아 실행
   f. IGameplayCueInterface::HandleGameplayCue() 호출
      - 액터가 인터페이스를 구현한 경우 직접 처리 기회 부여
   g. TargetActor->ForceNetUpdate() 호출 (리플레이 기록용)
```

---

## 5. Notify 클래스 상속 계층

```
UObject
  +-- UGameplayCueNotify_Static         (비인스턴스, UObject 기반)
  |     +-- UGameplayCueNotify_Burst     (일회성 효과, 데이터 전용)
  |     +-- UGameplayCueNotify_HitImpact (Deprecated, Burst 사용 권장)
  |
AActor
  +-- AGameplayCueNotify_Actor           (인스턴스, AActor 기반)
        +-- AGameplayCueNotify_BurstLatent (일회성 + Latent 지원)
        +-- AGameplayCueNotify_Looping     (루핑 효과)
```

---

## 6. CVar 설정 요약

소스: `GameplayCueManager.cpp` 상단

| CVar | 기본값 | 설명 |
|---|---|---|
| `AbilitySystem.DisableGameplayCues` | 0 | 1이면 모든 GameplayCue 비활성화 |
| `AbilitySystem.DisplayGameplayCues` | 0 | 1이면 월드에 GameplayCue 이벤트를 텍스트로 표시 |
| `AbilitySystem.GameplayCue.DisplayDuration` | 5.0 | 디버그 텍스트 표시 시간(초) |
| `AbilitySystem.GameplayCue.RunOnDedicatedServer` | 0 | 1이면 데디케이티드 서버에서도 실행 |
| `AbilitySystem.GameplayCueActorRecycle` | 1 | 1이면 Actor 기반 GCN 재활용 활성화 |
| `AbilitySystem.GameplayCueActorRecycleDebug` | 0 | 1이면 재활용 디버그 로그 출력 |
| `AbilitySystem.LogGameplayCueActorSpawning` | 0 | 1이면 GCN Actor 스폰 로그 출력 |
| `AbilitySystem.GameplayCue.EnableSuppressCuesOnGameplayCueManager` | true | ASC의 bSuppressGameplayCues 플래그 존중 여부 |

---

## 7. 핵심 소스 파일 위치

| 파일 | 경로 (Public/) |
|---|---|
| `GameplayCue_Types.h` | 기본 타입 정의 (FGameplayCuePendingExecute, FScopedGameplayCueSendContext) |
| `GameplayCueInterface.h` | IGameplayCueInterface, FActiveGameplayCueContainer, FMinimalGameplayCueReplicationProxy |
| `GameplayCueManager.h` | UGameplayCueManager 싱글톤 |
| `GameplayCueSet.h` | UGameplayCueSet (태그->Notify 매핑) |
| `GameplayCueTranslator.h` | 태그 변환 시스템 |
| `GameplayCueFunctionLibrary.h` | BP 유틸리티 함수 |
| `GameplayCueNotifyTypes.h` | SpawnCondition, PlacementInfo, BurstEffects, LoopingEffects 등 |
| `GameplayCueNotify_Static.h` | 비인스턴스 기반 Notify |
| `GameplayCueNotify_Actor.h` | 인스턴스 기반 Notify |
| `GameplayCueNotify_Burst.h` | 일회성 Burst 효과 |
| `GameplayCueNotify_BurstLatent.h` | Latent 지원 Burst 효과 |
| `GameplayCueNotify_Looping.h` | 루핑 효과 |
| `GameplayCueNotify_HitImpact.h` | (Deprecated) 히트 임팩트 |
| `AnimNotify_GameplayCue.h` | 애니메이션 Notify 연동 |
| `Sequencer/MovieSceneGameplayCueSections.h` | 시퀀서 연동 |
