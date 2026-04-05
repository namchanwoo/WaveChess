# UE5.7 AbilityTriggers / GameplayEventTriggeredAbilities는 protected (2026-03-24)

> **중요**: UE5.7에서 `UGameplayAbility::AbilityTriggers`와 `UAbilitySystemComponent::GameplayEventTriggeredAbilities`는 모두 `protected`입니다. 외부에서 직접 접근하면 C2248 컴파일 오류가 발생합니다.

---

## 문제

AbilityTriggers에 등록된 트리거 태그를 외부 코드에서 조회하려면 public API가 필요하지만, UE5.7에는 제공되지 않습니다.

### 사용 불가능한 접근 방식

```cpp
// ❌ protected — C2248 오류
Spec.Ability->AbilityTriggers;

// ❌ protected — C2248 오류
AbilitySystemComponent->GameplayEventTriggeredAbilities.Find(TriggerTag);
```

### 유일한 public API (제한적)

| API | 반환 | 한계 |
|-----|------|------|
| `UGameplayAbility::IsTriggered()` | `bool` | 트리거 존재 여부만, 태그 정보 없음 |
| `UAbilitySystemComponent::HasActivatableTriggeredAbility(Tag)` | `bool` | 존재+활성화 가능 여부만, 핸들 목록 없음 |

---

## 해결: ASC 서브클래스에 래퍼 함수 추가

`UGSCAbilitySystemComponent` (또는 프로젝트 ASC 서브클래스)에 추가:

```cpp
// GSCAbilitySystemComponent.h — public 섹션
const TArray<FGameplayAbilitySpecHandle>* FindEventTriggeredAbilities(FGameplayTag EventTag) const
{
    return GameplayEventTriggeredAbilities.Find(EventTag);
}
```

### 사용 예시

```cpp
// ✅ ASC의 public 래퍼를 통해 접근
const TArray<FGameplayAbilitySpecHandle>* Handles =
    AbilitySystemComponent->FindEventTriggeredAbilities(TriggerTag);

if (Handles)
{
    for (const FGameplayAbilitySpecHandle& Handle : *Handles)
    {
        // Handle로 FAirPrimaryAction 생성 등
    }
}
```

---

## AbilityTriggers vs AssetTags — 혼동 주의

| | AbilityTriggers | AssetTags (구 AbilityTags) |
|---|---|---|
| **용도** | GameplayEvent 수신 시 어빌리티 자동 활성화 | 어빌리티 분류/메타데이터 |
| **등록** | `AbilityTriggers.Add(FAbilityTriggerData{Tag, Source})` | `SetAssetTags(TagContainer)` |
| **엔진 처리** | ASC가 `GiveAbility` 시 `GameplayEventTriggeredAbilities` 맵에 자동 등록 | 매칭/Block/Cancel 판정에 사용 |
| **검색** | ASC 맵 조회 O(1) | `GetAssetTags().HasTag()` |

**절대 AssetTags를 트리거 용도로 사용하지 마세요.** 트리거 어빌리티는 반드시 `AbilityTriggers`로 등록해야 합니다.

---

## 참조

- `Engine/Plugins/Runtime/GameplayAbilities/Source/GameplayAbilities/Public/Abilities/GameplayAbility.h` (746행)
- `Engine/Plugins/Runtime/GameplayAbilities/Source/GameplayAbilities/Public/AbilitySystemComponent.h` (1813행)