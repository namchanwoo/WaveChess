# UE5.7 AbilityTags Deprecated → GetAssetTags() (2026-02-23)

> **중요**: UE5.7부터 `UGameplayAbility::AbilityTags` 멤버 변수에 직접 접근하면 deprecated 경고가 발생합니다.

---

## 변경 요약

UE5.7에서 `UGameplayAbility`의 태그 관련 멤버 변수들이 **private으로 변경 예정**이며, Getter/Setter API로 대체됩니다.

### 컴파일러 경고 메시지

```
warning C4996: 'UGameplayAbility::AbilityTags': Use GetAssetTags().
This is being made non-mutable, private and renamed to AssetTags in the future.
Use SetAssetTags to set defaults (in constructor only).
```

---

## 마이그레이션 가이드

### 읽기 (런타임)

```cpp
// ❌ 기존 방식 (deprecated)
if (Spec.Ability->AbilityTags.HasTag(SomeTag)) { ... }

// ✅ 새 방식
if (Spec.Ability->GetAssetTags().HasTag(SomeTag)) { ... }
```

### 쓰기 (생성자에서만)

```cpp
// ❌ 기존 방식 (deprecated)
UMyAbility::UMyAbility()
{
    AbilityTags.AddTag(MyTag);
}

// ✅ 새 방식 (UE5.7+)
UMyAbility::UMyAbility()
{
    SetAssetTags(FGameplayTagContainer(MyTag));
    // 또는 여러 태그:
    FGameplayTagContainer Tags;
    Tags.AddTag(Tag1);
    Tags.AddTag(Tag2);
    SetAssetTags(Tags);
}
```

---

## 영향 받는 멤버 변수 및 대체 API

| 기존 (deprecated) | 읽기 API | 쓰기 API (생성자 전용) |
|-------------------|----------|----------------------|
| `AbilityTags` | `GetAssetTags()` | `SetAssetTags()` |
| `CancelAbilitiesWithTag` | `GetCancelAbilitiesTag()` | `SetCancelAbilitiesTag()` |
| `BlockAbilitiesWithTag` | `GetBlockAbilitiesTag()` | `SetBlockAbilitiesTag()` |
| `ActivationOwnedTags` | `GetActivationOwnedTags()` | `SetActivationOwnedTags()` |
| `ActivationRequiredTags` | `GetActivationRequiredTags()` | `SetActivationRequiredTags()` |
| `ActivationBlockedTags` | `GetActivationBlockedTags()` | `SetActivationBlockedTags()` |
| `SourceRequiredTags` | `GetSourceRequiredTags()` | `SetSourceRequiredTags()` |
| `SourceBlockedTags` | `GetSourceBlockedTags()` | `SetSourceBlockedTags()` |
| `TargetRequiredTags` | `GetTargetRequiredTags()` | `SetTargetRequiredTags()` |
| `TargetBlockedTags` | `GetTargetBlockedTags()` | `SetTargetBlockedTags()` |

---

## 프로젝트 적용 사례

### AirStanceComponent.cpp

```cpp
// 변경 전
if (Spec.Ability && Spec.Ability->AbilityTags.HasTag(AirGameplayTags::Ability_Stance))

// 변경 후
if (Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AirGameplayTags::Ability_Stance))
```

---

## 참조

- `Engine/Plugins/Runtime/GameplayAbilities/Source/GameplayAbilities/Public/Abilities/GameplayAbility.h`
- 변수명 변경 예정: `AbilityTags` → `AssetTags` (private)