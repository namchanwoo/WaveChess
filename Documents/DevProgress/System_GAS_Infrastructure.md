# GAS Infrastructure - 기술 설계 문서

> **최종 갱신**: 2026-03-28
> **소스 경로**: `Source/CN/WaveChess/GAS/`
> **관련 GDD**: 8장 (데미지 공식)

---

## 시스템 개요

Wave Chess의 전투 시스템은 Unreal GAS(Gameplay Ability System) 위에 구축된다. 유닛의 스탯(HP, ATK, DEF)을 AttributeSet으로 관리하고, 데미지/힐은 메타 어트리뷰트 + SetByCaller 패턴으로 파이프라인화하여, GA에서 계산한 수치가 GE를 거쳐 최종 HP에 반영된다.

---

## 1. UCNAbilitySystemComponent

**파일**: `UCNAbilitySystemComponent.h / .cpp`
**부모**: `UAbilitySystemComponent`

### 현재 상태

빈 래퍼 클래스이다. 함수 오버라이드나 멤버 변수가 없다.

### 빈 래퍼인 이유

- **타입 안전성**: `UAbilitySystemComponent*` 대신 `UCNAbilitySystemComponent*`로 캐스팅하면, 프로젝트 전용 ASC임을 컴파일 타임에 보장할 수 있다.
- **확장 준비**: 향후 커스텀 이벤트 라우팅, 디버그 로깅, 어빌리티 큐 관리 등의 기능을 추가할 때 기존 코드 변경 없이 이 클래스에만 추가하면 된다.
- **패턴 관례**: Lyra, AirGAS 등 GAS 기반 프로젝트에서 프로젝트 전용 ASC 서브클래스를 두는 것이 표준 패턴이다.

### 확장 가능성

| 시나리오 | 추가할 내용 |
|----------|------------|
| 어빌리티 디버그 | `GiveAbility` 오버라이드 + 로그 |
| 커스텀 이벤트 | `SendGameplayEvent` 래핑 |
| 쿨다운 관리 | 글로벌 쿨다운 트래킹 |
| 어빌리티 큐 | 턴제 특화 큐잉 시스템 |
---

## 2. UCNUnitAttributeSet

**파일**: `UCNUnitAttributeSet.h / .cpp`
**부모**: `UAttributeSet`

### 2.1 전투 어트리뷰트 (Combat Stats)

| 어트리뷰트 | 타입 | 역할 |
|-----------|------|------|
| `HP` | `FGameplayAttributeData` | 현재 체력. 0 이하가 되면 사망(Dead 태그 부여) |
| `MaxHP` | `FGameplayAttributeData` | 최대 체력. HP 클램프 상한값으로 사용 |
| `ATK` | `FGameplayAttributeData` | 공격력. 데미지 계산 공식의 입력값 |
| `DEF` | `FGameplayAttributeData` | 방어력. 데미지 계산 공식에서 ATK에서 차감되는 값 |

이 4개 어트리뷰트는 유닛의 "실제 전투 스탯"이며, AbilitySet의 스탯 초기화 GE에 의해 초기값이 설정된다.

### 2.2 메타 어트리뷰트 (GE Pipeline)

| 어트리뷰트 | 역할 | 수명 |
|-----------|------|------|
| `IncomingDamage` | GE에서 SetByCaller로 주입되는 데미지 값. PostExecute에서 HP 차감 후 0으로 리셋 | 일시적 (매 GE 실행마다 리셋) |
| `IncomingHeal` | GE에서 SetByCaller로 주입되는 힐 값. PostExecute에서 HP 회복 후 0으로 리셋 | 일시적 (매 GE 실행마다 리셋) |

메타 어트리뷰트는 "실제 스탯"이 아니라 GE 파이프라인의 **중간 전달 변수**이다. GA가 직접 HP를 수정하지 않고, 메타 어트리뷰트를 경유하는 이유는 다음과 같다:

1. **GE Modifier 체인 활용**: 메타 어트리뷰트에 Modifier를 걸면 데미지 증감(버프/디버프)을 GE 레벨에서 처리할 수 있다
2. **PostExecute 집중 처리**: 클램핑, 사망 판정, 이벤트 발행 등을 한 곳에서 관리
3. **추적성**: GE 실행 로그에 IncomingDamage 변경이 남아 디버깅이 용이

### 2.3 ATTRIBUTE_ACCESSORS 매크로

```cpp
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)
```

헤더 상단에 정의된 이 매크로는 각 어트리뷰트에 대해 4개의 편의 함수를 자동 생성한다:

| 생성 함수 | 시그니처 예시 (HP 기준) | 용도 |
|----------|----------------------|------|
| Property Getter | `static FGameplayAttribute GetHPAttribute()` | GE Modifier에서 어트리뷰트를 참조할 때 |
| Value Getter | `float GetHP() const` | 현재 값 읽기 |
| Value Setter | `void SetHP(float NewVal)` | 현재 값 직접 설정 |
| Value Initter | `void InitHP(float NewVal)` | 초기값 설정 (Base Value) |

### 2.4 PreAttributeChange 로직

```cpp
void UCNUnitAttributeSet::PreAttributeChange(
    const FGameplayAttribute& Attribute, float& NewValue)
{
    if (Attribute == GetHPAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHP());
    }
}
```

**호출 시점**: 어트리뷰트 값이 변경되기 **직전**에 호출된다 (GE 적용, SetHP 등 모든 경로).

**동작**: HP가 변경될 때 `[0, MaxHP]` 범위로 클램핑한다. 이는 "CurrentValue" 레벨의 보호이며, 어떤 경로로든 HP가 음수가 되거나 MaxHP를 초과하는 것을 방지한다.

**주의**: PreAttributeChange는 CurrentValue만 클램프하고 BaseValue는 건드리지 않는다. 이는 GAS의 표준 패턴이다.

### 2.5 PostGameplayEffectExecute 로직

**호출 시점**: Instant GE가 실행 **완료된 직후** 호출된다.

#### IncomingDamage 처리 흐름

```
1. IncomingDamage 값 읽기
2. IncomingDamage를 0으로 리셋 (다음 GE를 위해)
3. 데미지가 양수일 때만 처리:
   a. NewHP = Clamp(HP - DamageValue, 0, MaxHP)
   b. HP 설정
   c. HP <= 0 이면 사망 판정:
      - ASC에 TAG_CN_State_Dead 태그 부여 (AddLooseGameplayTag)
      - 중복 부여 방지 (HasMatchingGameplayTag 체크)
      - 로그 출력
```

#### IncomingHeal 처리 흐름

```
1. IncomingHeal 값 읽기
2. IncomingHeal을 0으로 리셋
3. 힐이 양수일 때만 처리:
   a. NewHP = Clamp(HP + HealValue, 0, MaxHP)
   b. HP 설정
```

#### 사망 처리 설계 의도

- Dead 태그만 부여하고, 액터 Destroy는 하지 않는다
- 이유: 턴제 시스템에서 "전투 큐 처리 완료" 후 일괄 정리하기 위함
- Dead 태그(`CN.State.Dead`)는 이후 턴 매니저 또는 보드 시스템에서 감지하여 유닛 제거에 활용

### 2.6 GDD 8장 데미지 공식과의 연결

GDD 8장에서 정의한 데미지 공식:

```
Damage = max(1, ATK - DEF)
```

이 공식은 `UCNGameplayAbility::CalculateDamage()`에서 구현되며, 결과값이 메타 어트리뷰트 `IncomingDamage`를 통해 HP에 반영된다. 최소 데미지 1을 보장하여 DEF가 ATK보다 높아도 0 데미지가 발생하지 않는다.

---

## 3. UCNAbilitySet (DataAsset)

**파일**: `UCNAbilitySet.h / .cpp`
**부모**: `UPrimaryDataAsset`

GA + GE + AttributeSet을 하나의 데이터 에셋으로 묶어 ASC에 일괄 부여/회수하는 패턴이다.

### 3.1 구성 구조체

#### FCNAbilitySet_Ability

| 필드 | 타입 | 설명 |
|------|------|------|
| `Ability` | `TSubclassOf<UGameplayAbility>` | 부여할 어빌리티 클래스 |
| `AbilityLevel` | `int32` (기본 1) | 어빌리티 레벨 |

#### FCNAbilitySet_Effect

| 필드 | 타입 | 설명 |
|------|------|------|
| `Effect` | `TSubclassOf<UGameplayEffect>` | 부여할 GE 클래스 (스탯 초기화 GE 포함) |
| `EffectLevel` | `float` (기본 1.0) | GE 레벨 |

#### FCNAbilitySet_AttributeSet

| 필드 | 타입 | 설명 |
|------|------|------|
| `AttributeSet` | `TSubclassOf<UAttributeSet>` | 부여할 AttributeSet 클래스 |

### 3.2 FCNAbilitySet_GrantedHandles (부여/회수 핸들)

GiveToAbilitySystem()이 반환하는 핸들 구조체로, 나중에 부여한 항목을 ASC에서 제거할 때 사용한다.

| 필드 | 타입 | 용도 |
|------|------|------|
| `AbilityHandles` | `TArray<FGameplayAbilitySpecHandle>` | 부여된 GA 핸들 (ClearAbility용) |
| `EffectHandles` | `TArray<FActiveGameplayEffectHandle>` | 부여된 GE 핸들 (RemoveActiveGameplayEffect용) |
| `AttributeSets` | `TArray<TObjectPtr<UAttributeSet>>` | 부여된 AttributeSet 강참조 (GC 방지) |

**RemoveFromAbilitySystem()**: 핸들을 순회하며 GA는 `ClearAbility`, GE는 `RemoveActiveGameplayEffect`로 제거한다. AttributeSet은 Owner 서브오브젝트이므로 Owner Destroy 시 자동 정리되어 명시적 제거를 하지 않는다.

### 3.3 GiveToAbilitySystem 순서

```
1. AttributeSet 동적 생성 + ASC에 등록 (AddSpawnedAttribute)
2. GameplayEffect 부여 (스탯 초기화 GE 포함)
3. GameplayAbility 부여 (GiveAbility)
```

#### 이 순서의 이유

| 순서 | 이유 |
|------|------|
| **1. AttributeSet 먼저** | GE가 어트리뷰트를 수정하려면 먼저 AttributeSet이 ASC에 등록되어 있어야 한다. 순서가 바뀌면 GE가 대상 어트리뷰트를 찾지 못해 적용 실패 |
| **2. GE 두 번째** | 스탯 초기화 GE(Instant)가 AttributeSet의 초기값(HP, MaxHP, ATK, DEF)을 설정한다. GA가 활성화되기 전에 스탯이 준비되어야 한다 |
| **3. GA 마지막** | GA는 스탯이 초기화된 상태에서 정상 동작한다. 패시브 GA가 부여 즉시 활성화될 수 있으므로, 스탯이 없는 상태에서 실행되면 문제 발생 |

### 3.4 Lyra/AirGAS 패턴

이 구조는 Epic의 Lyra 프로젝트(`ULyraAbilitySet`)와 AirGAS 플러그인(`UGSCAbilitySet`)의 패턴을 참고한 것이다.

**핵심 아이디어**: 유닛 타입별로 "어떤 GA, GE, AttributeSet을 가지는가"를 하나의 DataAsset에 선언적으로 정의한다. 코드에서 개별 부여 로직을 작성하지 않고, DataAsset 하나만 교체하면 유닛의 능력 세트가 바뀌다.

**장점**:
- 기획자가 에디터에서 유닛별 능력 세트를 조합 가능
- 부여/회수가 원자적(atomic) -- GrantedHandles로 일괄 해제
- 유닛 풀링 시 AbilitySet 교체만으로 재활용 가능

---

## 4. UCNGameplayAbility (Base)

**파일**: `UCNGameplayAbility.h / .cpp`
**부모**: `UGameplayAbility`
**클래스 속성**: `Abstract` (직접 인스턴스화 불가, 반드시 서브클래싱)

Wave Chess의 모든 GA가 상속하는 공통 베이스 클래스이다.

### 4.1 유틸리티 헬퍼 (Actor Access)

| 함수 | 반환 | 동작 |
|------|------|------|
| `GetOwnerUnit()` | `ACNUnit*` | `GetAvatarActorFromActorInfo()`를 `ACNUnit`으로 캐스트 |
| `GetBoard()` | `ACNBoard*` | OwnerUnit의 `GetBoard()` 호출 |
| `GetOwnerAttributeSet()` | `const UCNUnitAttributeSet*` | OwnerUnit의 `GetAttributeSet()` 호출 |

모든 GA에서 반복되는 "소유 유닛 -> 보드 -> 어트리뷰트" 접근을 한 줄로 해결한다. BlueprintCallable이므로 BP GA에서도 사용 가능.

### 4.2 데미지 계산 (CalculateDamage)

```cpp
static float CalculateDamage(float AttackerATK, float DefenderDEF)
{
    return FMath::Max(1.0f, AttackerATK - DefenderDEF);
}
```

- **static 함수**: 어빌리티 인스턴스 없이도 호출 가능
- **공식**: `max(1, ATK - DEF)` -- GDD 8장 데미지 공식 그대로
- **최소 1**: DEF >= ATK 상황에서도 최소 1의 데미지 보장

### 4.3 GE 적용 (SetByCaller 패턴)

#### ApplyDamageToTarget(Target, DamageAmount)

```
1. 유효성 검사 (Target != null, DamageAmount > 0, DamageGEClass != null)
2. Target ASC, Source ASC 획득
3. DamageGEClass로 GE Spec 생성
4. Spec에 SetByCaller 값 설정: TAG_CN_Data_Damage = DamageAmount
5. Source ASC -> Target ASC로 GE 적용
```

#### ApplyHealToTarget(Target, HealAmount)

```
1. 유효성 검사 (Target != null, HealAmount > 0, HealGEClass != null)
2. Target ASC, Source ASC 획득
3. HealGEClass로 GE Spec 생성
4. Spec에 SetByCaller 값 설정: TAG_CN_Data_Heal = HealAmount
5. Source ASC -> Target ASC로 GE 적용
```

두 함수 모두 동일한 패턴을 따른다: GE Spec을 만들고, SetByCaller로 수치를 주입한 뒤, Source에서 Target으로 적용.

### 4.4 DamageGEClass / HealGEClass 설정

```cpp
UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
TSubclassOf<UGameplayEffect> DamageGEClass;

UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
TSubclassOf<UGameplayEffect> HealGEClass;
```

- `EditDefaultsOnly`: GA 블루프린트 CDO에서 한 번 설정하면 모든 인스턴스에 적용
- 서브클래스 GA의 BP 디폴트에서 `GE_Damage`, `GE_Heal` 에셋을 할당해야 한다
- 미할당 시 Error 로그 출력 후 함수가 조기 반환된다

---

## 5. GameplayEffect 파이프라인 전체 흐름

데미지를 예시로 한 전체 흐름:

```
[GA: 공격 어빌리티]
  |
  | 1. CalculateDamage(MyATK, TargetDEF) -> DamageAmount
  |
  | 2. ApplyDamageToTarget(Target, DamageAmount)
  |
  v
[GE: GE_Damage (Instant)]
  |
  | 3. SetByCaller(TAG_CN_Data_Damage) = DamageAmount
  |    -> Modifier: IncomingDamage에 Add
  |
  v
[AttributeSet: PostGameplayEffectExecute]
  |
  | 4. IncomingDamage 값 읽기
  | 5. IncomingDamage = 0 (리셋)
  | 6. NewHP = Clamp(HP - IncomingDamage, 0, MaxHP)
  | 7. SetHP(NewHP)
  |
  | 8. HP <= 0?
  |    -> Yes: AddLooseGameplayTag(TAG_CN_State_Dead)
  |    -> No: 종료
  |
  v
[PreAttributeChange]
  |
  | 9. HP 값 최종 클램프: [0, MaxHP]
  |
  v
[결과: 유닛 HP 변경 완료, 필요 시 Dead 태그 부여]
```

힐도 동일한 구조이며, `IncomingHeal`과 `TAG_CN_Data_Heal`을 사용하고 HP를 회복(+)하는 것만 다르다.

### SetByCaller 패턴을 사용하는 이유

| 대안 | 문제점 |
|------|--------|
| GE Modifier에 고정값 | 매번 다른 데미지를 적용할 수 없음 |
| GA에서 직접 HP 수정 | GE 파이프라인(Modifier 체인, ExecutionCalc)을 우회 |
| ExecutionCalculation | 단순 ATK-DEF 공식에는 과도한 구조 |

SetByCaller는 GA가 계산한 **동적 수치**를 GE에 주입하는 가장 가벼운 방법이며, 향후 데미지 증감 버프를 GE Modifier로 확장할 여지를 남긴다.

---

## 6. 사용되는 GameplayTag 목록

| 태그 | 문자열 | 용도 | 사용 위치 |
|------|--------|------|----------|
| `TAG_CN_State_Dead` | `CN.State.Dead` | 사망 상태 표시 | PostGameplayEffectExecute |
| `TAG_CN_Data_Damage` | `CN.Data.Damage` | 데미지 SetByCaller 키 | ApplyDamageToTarget |
| `TAG_CN_Data_Heal` | `CN.Data.Heal` | 힐 SetByCaller 키 | ApplyHealToTarget |

태그 정의 파일: `Source/CN/WaveChess/Core/CNGameplayTags.h / .cpp`

---

## 7. 블루프린트에서 생성해야 할 에셋 목록

### 필수 에셋

| 에셋 | 타입 | 설명 | 설정 |
|------|------|------|------|
| **GE_Damage** | `GameplayEffect` (Instant) | 데미지 전달용 GE | Modifier: `IncomingDamage`에 Add, Magnitude = SetByCaller(`CN.Data.Damage`) |
| **GE_Heal** | `GameplayEffect` (Instant) | 힐 전달용 GE | Modifier: `IncomingHeal`에 Add, Magnitude = SetByCaller(`CN.Data.Heal`) |
| **GE_InitStats_[유닛명]** | `GameplayEffect` (Instant) | 유닛별 스탯 초기화 GE | Modifier: HP, MaxHP, ATK, DEF에 Override로 초기값 설정 |
| **DA_AbilitySet_[유닛명]** | `UCNAbilitySet` (DataAsset) | 유닛별 능력 세트 | GrantedAttributes: `UCNUnitAttributeSet`, GrantedEffects: `GE_InitStats_[유닛명]`, GrantedAbilities: 유닛별 GA 목록 |

### GA 서브클래스 에셋 (유닛별)

| 에셋 | 타입 | 설명 | 설정 |
|------|------|------|------|
| **GA_[스킬명]** | `UCNGameplayAbility` 서브클래스 BP | 유닛별 스킬 어빌리티 | DamageGEClass = GE_Damage, HealGEClass = GE_Heal (필요 시) |

### 에셋 생성 순서 권장

```
1. GE_Damage, GE_Heal (공용 -- 프로젝트에서 하나씩만)
2. GE_InitStats_[유닛명] (유닛 타입별)
3. GA_[스킬명] BP 서브클래스 (유닛 스킬별)
4. DA_AbilitySet_[유닛명] (위 3개를 묶는 DataAsset)
```

---

## 8. 소스 파일 인덱스

| 파일 | 클래스 | 핵심 역할 |
|------|--------|----------|
| `WaveChess/GAS/UCNAbilitySystemComponent.h/.cpp` | `UCNAbilitySystemComponent` | 프로젝트 전용 ASC 래퍼 |
| `WaveChess/GAS/UCNUnitAttributeSet.h/.cpp` | `UCNUnitAttributeSet` | 전투 스탯 + 메타 어트리뷰트 + 데미지/힐 처리 |
| `WaveChess/GAS/UCNAbilitySet.h/.cpp` | `UCNAbilitySet` | GA+GE+AttributeSet 일괄 부여 DataAsset |
| `WaveChess/GAS/Abilities/UCNGameplayAbility.h/.cpp` | `UCNGameplayAbility` | GA 공통 베이스 (헬퍼 + 데미지/힐 유틸) |
| `WaveChess/Core/CNGameplayTags.h/.cpp` | (네임스페이스) | 네이티브 GameplayTag 선언/정의 |
