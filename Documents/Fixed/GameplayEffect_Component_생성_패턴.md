# GameplayEffect Component 생성 패턴 (UE5.3+)

> **중요**: 이 문서는 C++에서 GameplayEffect에 GameplayEffectComponent를 추가할 때 반드시 따라야 하는 패턴입니다.

---

## 핵심 규칙

### CDO 생성자에서는 `ObjectInitializer.CreateDefaultSubobject` 사용

```cpp
// ✅ 올바른 방식 - CDO 생성자
UMyGameplayEffect::UMyGameplayEffect(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    UChanceToApplyGameplayEffectComponent* ChanceComp =
        ObjectInitializer.CreateDefaultSubobject<UChanceToApplyGameplayEffectComponent>(
            this, TEXT("ChanceToApplyComponent"));

    if (ChanceComp)
    {
        GEComponents.Add(ChanceComp);
        ChanceComp->SetChanceToApplyToTarget(FScalableFloat(0.3f));
    }
}
```

---

## 잘못된 방식 (절대 사용 금지)

### `FindOrAddComponent<T>()` - 런타임 동적 GE 전용

```cpp
// ❌ 잘못된 방식 - CDO 생성자에서 사용하면 안 됨
UMyGameplayEffect::UMyGameplayEffect(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // 이렇게 하면 안 됨!
    UChanceToApplyGameplayEffectComponent& ChanceComp =
        FindOrAddComponent<UChanceToApplyGameplayEffectComponent>();
}
```

### 왜 `FindOrAddComponent`가 잘못인가?

엔진 코드 주석 (GameplayEffect.h):
```cpp
// 참고: const는 이것들이 런타임에 수정되어서는 안 되는 에셋임을 암시함.
// 동적 GameplayEffect를 직접 만드는 경우: @see AddComponent, FindOrAddComponent.
```

| API | 용도 | CDO 생성자 사용 |
|-----|------|----------------|
| `ObjectInitializer.CreateDefaultSubobject` | CDO/Asset으로 저장되는 GE | ✅ 사용 |
| `FindOrAddComponent<T>()` | 런타임 동적 생성 GE | ❌ 금지 |
| `AddComponent<T>()` | 런타임 동적 생성 GE | ❌ 금지 |

---

## 올바른 패턴 예시

### 1. 확률 적용 컴포넌트 (ChanceToApply)

```cpp
#include "GameplayEffectComponents/ChanceToApplyGameplayEffectComponent.h"
#include "ScalableFloat.h"

UAirGE_Erna_Stun::UAirGE_Erna_Stun(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // 30% 확률로 적용
    UChanceToApplyGameplayEffectComponent* ChanceComp =
        ObjectInitializer.CreateDefaultSubobject<UChanceToApplyGameplayEffectComponent>(
            this, TEXT("ChanceToApplyComponent"));

    if (ChanceComp)
    {
        GEComponents.Add(ChanceComp);
        ChanceComp->SetChanceToApplyToTarget(FScalableFloat(0.3f));
    }
}
```

### 2. 추가 효과 컴포넌트 (AdditionalEffects)

```cpp
#include "GameplayEffectComponents/AdditionalEffectsGameplayEffectComponent.h"

UAirGE_Erna_ShieldRush::UAirGE_Erna_ShieldRush(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // 데미지 적용 시 스턴 GE 추가 적용
    UAdditionalEffectsGameplayEffectComponent* AdditionalEffectsComp =
        ObjectInitializer.CreateDefaultSubobject<UAdditionalEffectsGameplayEffectComponent>(
            this, TEXT("AdditionalEffectsComponent"));

    if (AdditionalEffectsComp)
    {
        GEComponents.Add(AdditionalEffectsComp);

        FConditionalGameplayEffect ConditionalStun;
        ConditionalStun.EffectClass = UAirGE_Erna_Stun::StaticClass();
        AdditionalEffectsComp->OnApplicationGameplayEffects.Add(ConditionalStun);
    }
}
```

### 3. 타겟 태그 부여 컴포넌트 (TargetTags)

```cpp
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UAirGE_Stun::UAirGE_Stun(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    // 스턴 상태 태그 부여
    UTargetTagsGameplayEffectComponent* TargetTagsComp =
        ObjectInitializer.CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(
            this, TEXT("TargetTagsComponent"));

    if (TargetTagsComp)
    {
        GEComponents.Add(TargetTagsComp);

        FInheritedTagContainer GrantedTags;
        GrantedTags.AddTag(AirGameplayTags::Status_Stunned);
        TargetTagsComp->SetAndApplyTargetTagChanges(GrantedTags);
    }
}
```

---

## UE5.3+ GE Component 목록 (11개)

| Component | 용도 |
|-----------|------|
| `UChanceToApplyGameplayEffectComponent` | 확률적 GE 적용 |
| `UAdditionalEffectsGameplayEffectComponent` | 연쇄 GE 적용 (OnApplication/OnComplete) |
| `UTargetTagsGameplayEffectComponent` | 타겟에 태그 부여 |
| `UAssetTagsGameplayEffectComponent` | GE 자체에 태그 부여 |
| `UBlockAbilityTagsGameplayEffectComponent` | 어빌리티 블록 태그 |
| `UImmunityGameplayEffectComponent` | GE 면역 |
| `URemoveOtherGameplayEffectComponent` | 다른 GE 제거 |
| `UCustomCanApplyGameplayEffectComponent` | 커스텀 적용 조건 |
| `UAbilitiesGameplayEffectComponent` | 어빌리티 부여/제거 |
| `USetByCallerFloat` | SetByCaller 값 지정 |
| `UGameplayEffectUIData` | UI 데이터 |

---

## 체크리스트

C++에서 GameplayEffect를 만들 때:

- [ ] 생성자가 `const FObjectInitializer& ObjectInitializer`를 받는가?
- [ ] `ObjectInitializer.CreateDefaultSubobject<T>()`를 사용하는가?
- [ ] 생성 후 `GEComponents.Add()`를 호출하는가?
- [ ] `FindOrAddComponent` 또는 `AddComponent`를 사용하지 **않았는가?**

---

## 참조

- `Engine/Plugins/Runtime/GameplayAbilities/Source/GameplayAbilities/Public/GameplayEffect.h`
- `Engine/Plugins/Runtime/GameplayAbilities/Source/GameplayAbilities/Public/GameplayEffectComponents/*.h`