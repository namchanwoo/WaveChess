# System: GAS (Gameplay Ability System)

> **최종 갱신**: 2026-04-01
> **소스 경로**: `Source/CN/WaveChess/GAS/`, `Source/CN/WaveChess/Animation/`

---

## 개요

UE5 Gameplay Ability System을 사용한 전투 시스템. AttributeSet(스탯), GameplayEffect(데미지/힐/게이지), GameplayAbility(스킬), AbilitySet(일괄 부여), GameplayCue(이펙트) 계층으로 구성된다.

---

## 1. UCNAbilitySystemComponent

**파일**: `GAS/UCNAbilitySystemComponent.h`, `GAS/UCNAbilitySystemComponent.cpp`

빈 래퍼 클래스. 미래 확장 대비 (커스텀 이벤트, 디버그 로깅 등).

```cpp
UCLASS()
class UCNAbilitySystemComponent : public UAbilitySystemComponent
{
    GENERATED_BODY()
};
```

- ACNUnit이 직접 소유 (`CreateDefaultSubobject`)
- `InitAbilityActorInfo(this, this)` — Owner와 Avatar 모두 유닛 자신

---

## 2. UCNUnitAttributeSet

**파일**: `GAS/UCNUnitAttributeSet.h`, `GAS/UCNUnitAttributeSet.cpp`

유닛 전투 스탯 + ATB 시스템 + 메타 어트리뷰트.

### Attributes

#### Combat Stats

| Attribute | 타입 | 용도 |
|-----------|------|------|
| `HP` | FGameplayAttributeData | 현재 체력 |
| `MaxHP` | FGameplayAttributeData | 최대 체력 (HP 클램프 상한) |
| `ATK` | FGameplayAttributeData | 공격력 |
| `DEF` | FGameplayAttributeData | 방어력 |

#### ATB (Action Time Battle)

| Attribute | 타입 | 용도 |
|-----------|------|------|
| `Speed` | FGameplayAttributeData | 행동 속도 (ActionGauge 충전 속도 결정) |
| `ActionGauge` | FGameplayAttributeData | 현재 행동 게이지 (0 ~ MaxActionGauge) |
| `MaxActionGauge` | FGameplayAttributeData | 최대 행동 게이지 (기본 100) |

#### Meta Attributes (GE 파이프라인)

| Attribute | 타입 | 용도 |
|-----------|------|------|
| `IncomingDamage` | FGameplayAttributeData | GE에서 SetByCaller로 주입 → HP 차감 후 0 리셋 |
| `IncomingHeal` | FGameplayAttributeData | GE에서 SetByCaller로 주입 → HP 회복 후 0 리셋 |

### PreAttributeChange

```cpp
virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
```

| Attribute | 클램프 |
|-----------|--------|
| HP | `[0, MaxHP]` |
| ActionGauge | `[0, MaxActionGauge]` |

### PostGameplayEffectExecute

```cpp
virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
```

#### IncomingDamage 처리
```
1. DamageValue = GetIncomingDamage()
2. SetIncomingDamage(0) — 메타 어트리뷰트 리셋
3. NewHP = Clamp(HP - DamageValue, 0, MaxHP)
4. SetHP(NewHP)
5. if (NewHP <= 0 && !HasTag(Dead)):
   → ASC->AddLooseGameplayTag(CN.State.Dead)
```

#### IncomingHeal 처리
```
1. HealValue = GetIncomingHeal()
2. SetIncomingHeal(0) — 메타 어트리뷰트 리셋
3. NewHP = Clamp(HP + HealValue, 0, MaxHP)
4. SetHP(NewHP)
```

#### ActionGauge 처리
```
if (MaxActionGauge > 0 && ActionGauge >= MaxActionGauge):
   → ASC->AddLooseGameplayTag(CN.State.ActionReady)
```

---

## 3. UCNAbilitySet

**파일**: `GAS/UCNAbilitySet.h`, `GAS/UCNAbilitySet.cpp`

Lyra `ULyraAbilitySet` 패턴 참고. GA + GE + AttributeSet을 묶어 ASC에 일괄 부여하는 데이터 에셋.

### 부여 순서 (GiveToAbilitySystem)

```
1. AttributeSet 동적 생성 → ASC->AddSpawnedAttribute()
2. GameplayEffect 부여 → ASC->ApplyGameplayEffectSpecToSelf()
3. GameplayAbility 부여 → ASC->GiveAbility()
```

> **순서가 중요**: AttributeSet을 먼저 등록해야 GE(스탯 초기화)가 해당 Attribute에 값을 설정할 수 있다.

### 데이터 구조체

#### FCNAbilitySet_Ability
| 필드 | 타입 | 기본값 |
|------|------|--------|
| `Ability` | `TSubclassOf<UGameplayAbility>` | nullptr |
| `AbilityLevel` | `int32` | 1 |

#### FCNAbilitySet_Effect
| 필드 | 타입 | 기본값 |
|------|------|--------|
| `Effect` | `TSubclassOf<UGameplayEffect>` | nullptr |
| `EffectLevel` | `float` | 1.0f |

#### FCNAbilitySet_AttributeSet
| 필드 | 타입 |
|------|------|
| `AttributeSet` | `TSubclassOf<UAttributeSet>` |

### FCNAbilitySet_GrantedHandles

해제용 핸들. `RemoveFromAbilitySystem(ASC)`로 모든 부여 항목을 제거.

| 필드 | 타입 | 설명 |
|------|------|------|
| `AbilityHandles` | `TArray<FGameplayAbilitySpecHandle>` | 부여된 GA 핸들 |
| `EffectHandles` | `TArray<FActiveGameplayEffectHandle>` | 부여된 GE 핸들 |
| `AttributeSets` | `TArray<TObjectPtr<UAttributeSet>>` | 부여된 AttributeSet (GC 방지용 강참조) |

### 에디터 설정
- UCNAbilitySet 데이터 에셋 생성
- `GrantedAttributes`: `UCNUnitAttributeSet` 추가
- `GrantedEffects`: 스탯 초기화 GE (Instant, HP/MaxHP/ATK/DEF/Speed/MaxActionGauge 설정) + ActionGaugeCharge GE
- `GrantedAbilities`: WaveReaction GA, Passive GA 등

---

## 4. UCNGameplayEffect_Damage

**파일**: `GAS/Effects/UCNGameplayEffect_Damage.h`, `GAS/Effects/UCNGameplayEffect_Damage.cpp`

데미지 전달 전용 GE. C++ 생성자에서 완전 설정.

### 설정
- **DurationPolicy**: `Instant`
- **Modifier**: `IncomingDamage += SetByCaller(CN.Data.Damage)`
  - Attribute: `UCNUnitAttributeSet::GetIncomingDamageAttribute()`
  - ModifierOp: `Additive`
  - Magnitude: `FSetByCallerFloat` with `DataTag = TAG_CN_Data_Damage`

### 사용처
- `UCNGameplayAbility::ApplyDamageToTarget()` — GA 내 데미지
- `ACNUnit::ApplyCollisionDamage()` — 충돌 데미지 (GA 컨텍스트 없음)

---

## 5. UCNGameplayEffect_ActionGaugeCharge

**파일**: `GAS/Effects/UCNGameplayEffect_ActionGaugeCharge.h`, `GAS/Effects/UCNGameplayEffect_ActionGaugeCharge.cpp`

ATB 시스템의 핵심. Speed 기반으로 ActionGauge를 자동 충전하는 Periodic GE.

### 설정

| 항목 | 값 | 설명 |
|------|-----|------|
| DurationPolicy | **Infinite** | 유닛 생존 동안 영구 유지 |
| Period | **0.05s** (20Hz) | 12유닛 기준 초당 240 exec |
| bExecutePeriodicEffectOnApplication | false | 적용 즉시 실행하지 않음 |
| PeriodicInhibitionPolicy | NeverReset | 억제 해제 시 주기 리셋하지 않음 |

### Modifier
```
ActionGauge += Speed * 0.05 (per tick)
→ 초당 ActionGauge += Speed * 1.0
```

- **AttributeBased Float**: Speed를 Target에서 Capture (bSnapshot=false → 매 tick 재평가)
- Coefficient: 0.05f (Period와 동일 → 초당 Speed만큼 충전)

### 억제 조건 (OngoingTagRequirements.IgnoreTags)

| 태그 | 효과 |
|------|------|
| `CN.State.Dead` | 사망 시 충전 정지 |
| `CN.State.ActionReady` | 게이지 만충 시 추가 충전 방지 |
| `CN.State.Moving` | 슬링샷 이동 중 충전 정지 |

> **UTargetTagRequirementsGameplayEffectComponent** 사용. GEComponents에 추가.

---

## 6. UCNGameplayAbility (베이스)

**파일**: `GAS/Abilities/UCNGameplayAbility.h`, `GAS/Abilities/UCNGameplayAbility.cpp`

모든 Wave Chess GA의 공통 베이스. Abstract 클래스.

### 생성자
```cpp
DamageGEClass = UCNGameplayEffect_Damage::StaticClass();
```

### 헬퍼 함수

| 함수 | 반환 | 설명 |
|------|------|------|
| `GetOwnerUnit()` | `ACNUnit*` | `GetAvatarActorFromActorInfo()` Cast |
| `GetOwnerAttributeSet()` | `const UCNUnitAttributeSet*` | OwnerUnit->GetAttributeSet() |
| `CalculateDamage(ATK, DEF)` | `float` | `Max(1, ATK - DEF)` (static) |
| `ApplyDamageToTarget(Target, Amount)` | void | DamageGEClass + SetByCaller(CN.Data.Damage) |
| `ApplyHealToTarget(Target, Amount)` | void | HealGEClass + SetByCaller(CN.Data.Heal) |

### UPROPERTY

| 프로퍼티 | 타입 | 기본값 | 설명 |
|----------|------|--------|------|
| `DamageGEClass` | `TSubclassOf<UGameplayEffect>` | UCNGameplayEffect_Damage | 데미지 GE |
| `HealGEClass` | `TSubclassOf<UGameplayEffect>` | nullptr | 힐 GE (BP에서 할당) |

---

## 7. UCNGameplayAbility_WaveReaction

**파일**: `GAS/Abilities/UCNGameplayAbility_WaveReaction.h`, `GAS/Abilities/UCNGameplayAbility_WaveReaction.cpp`

파동 반응 스킬 GA 베이스. Abstract + Blueprintable.

### 생성자 설정

| 항목 | 값 | 용도 |
|------|-----|------|
| InstancingPolicy | **InstancedPerExecution** | 중복 히트 대응 |
| AbilityTriggers[0].TriggerTag | `CN.Event.WaveHit` | 퐁 히트 시 자동 활성화 |
| AbilityTriggers[0].TriggerSource | `GameplayEvent` | 이벤트 기반 트리거 |
| AssetTags | `CN.Ability.WaveReaction` | BlockAbilitiesWithTag 매칭용 |
| BlockAbilitiesWithTag | `CN.Ability.MoveAction` | WaveReaction 중 MoveAction 차단 |
| ActivationOwnedTags | `CN.State.WaveReacting` | 실행 중 자동 부여/제거 |
| ActivationBlockedTags | `CN.State.WaveReacting`, `CN.State.Moving` | 중복 실행 / 이동 중 차단 |

### 사용법
- BP 서브클래스에서 `ActivateAbility`를 오버라이드하여 구체적 스킬 효과 구현
- 또는 C++ 서브클래스 (UCNGameplayAbility_Tempest)

---

## 8. UCNGameplayAbility_Tempest

**파일**: `GAS/Abilities/UCNGameplayAbility_Tempest.h`, `GAS/Abilities/UCNGameplayAbility_Tempest.cpp`

템페스트 -- 8방향 근접 휘두르기 파동 반응 어빌리티.

### 활성화 흐름 (ActivateAbility)

```
1. OwnerUnit 유효성 검사
2. TempestMontage 유효성 검사
   └── nullptr이면 즉시 ApplyCleaveToSurroundingEnemies() + EndAbility
3. GameplayCue: GC.CN.Ability.Tempest.AOE 실행 (바닥 범위 이펙트)
4. 디버그: DrawDebugSphere (CleaveSphereRadius, Cyan, 3초)
5. UAbilityTask_PlayMontageAndWait 생성 + ReadyForActivation
   ├── OnCompleted → OnMontageCompleted
   ├── OnInterrupted → OnMontageInterrupted
   └── OnCancelled → OnMontageCancelled
6. UAbilityTask_WaitGameplayEvent(CN.Event.AttackHit) 생성 + ReadyForActivation
   └── EventReceived → OnAttackHitReceived
```

### 타격 판정 (OnAttackHitReceived → ApplyCleaveToSurroundingEnemies)

```
1. OverlapMultiByObjectType(ECC_WorldDynamic, CleaveSphereRadius)
   → 주의: 현재 ECC_WorldDynamic으로 탐색 (유닛은 ECC_Pawn이므로 미스매치 가능성)
2. 범위 내 적군 필터링 (IsAlly != OwnerIsAlly, !IsDead)
3. 데미지 = CalculateDamage(ATK, DEF) * DamageMultiplier
4. ApplyDamageToTarget(Target, FinalDamage)
5. GameplayCue: GC.CN.Ability.Tempest.Hit (적중 이펙트)
```

### bDamageApplied 중복 방지
- `InstancedPerExecution`이므로 인스턴스별 독립
- 한 번 타격 적용 후 `bDamageApplied = true` → 이후 AttackHit 무시
- 몽타주 완료 시까지 AttackHit 미수신이면 즉시 타격 실행 (안전망)

### UPROPERTY

| 프로퍼티 | 타입 | 기본값 | 설명 |
|----------|------|--------|------|
| `TempestMontage` | `TObjectPtr<UAnimMontage>` | nullptr | 휘두르기 몽타주 (AnimNotify 필수) |
| `MontageRate` | `float` | 1.0f | 재생 속도 (0.1~5.0) |
| `DamageMultiplier` | `float` | 1.0f | ATK 기반 데미지 배율 (0.1~) |
| `CleaveSphereRadius` | `float` | 150.0f | 범위 공격 반경 (cm, 10.0~) |
| `bDebugDrawCleaveRadius` | `bool` | true | 디버그 범위 구체 표시 |

### TODO
- v3.0: 물리 기반 범위 탐지로 전환 필요 (현재 OverlapSphere의 오브젝트 타입 미스매치 가능성)

---

## 9. UCNGameplayAbility_Passive

**파일**: `GAS/Abilities/UCNGameplayAbility_Passive.h`, `GAS/Abilities/UCNGameplayAbility_Passive.cpp`

패시브 GA 베이스. Abstract + Blueprintable.

### 생성자 설정
- `InstancingPolicy = InstancedPerExecution`
- AbilityTrigger는 **BP 서브클래스에서 설정**

### 트리거 가능 이벤트
| EventTag | 용도 |
|----------|------|
| `CN.Event.MoveComplete` | 이동 완료 시 패시브 발동 |
| `CN.Event.KillEnemy` | 적 처치 시 패시브 발동 |

---

## 10. GameplayCue 설정

### DefaultGame.ini
```ini
[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]
+GameplayCueNotifyPaths=/Game/CN/CombatSystem/GameplayCues
```

### 등록된 GameplayCue 태그

| 태그 | 용도 |
|------|------|
| `GameplayCue.CN.Ability.Tempest.AOE` | 템페스트 AOE 범위 이펙트 (바닥 원형, 나이아가라) |
| `GameplayCue.CN.Ability.Tempest.Hit` | 템페스트 적중 이펙트 + 카메라 셰이크 |

### 에디터 설정
- `/Game/CN/CombatSystem/GameplayCues/` 폴더에 GameplayCueNotify_Static 또는 Burst BP 생성
- 태그명과 GC BP의 GameplayCueTag 일치시켜야 함

---

## 11. UCNAnimNotify_GameplayEvent

**파일**: `Animation/UCNAnimNotify_GameplayEvent.h`, `Animation/UCNAnimNotify_GameplayEvent.cpp`

몽타주 타이밍에 GameplayEvent를 ASC로 발사하는 AnimNotify.

### 동작 (Notify)
```
1. EventTag 유효성 검사
2. MeshComp->GetOwner() → IAbilitySystemInterface Cast → ASC
3. ASC->HandleGameplayEvent(EventTag, Payload)
   - Payload.EventTag = EventTag
   - Payload.Instigator = Owner
   - Payload.Target = Owner
```

### UPROPERTY

| 프로퍼티 | 타입 | 설명 |
|----------|------|------|
| `EventTag` | `FGameplayTag` | 발사할 이벤트 태그 (meta Categories="CN.Event") |

### 에디터 표시
- 노티파이 이름: `GE: CN.Event.AttackHit` (또는 태그 없으면 `GE: (None)`)

### 에디터 설정
- 몽타주 노티파이 트랙에 "CN: Send Gameplay Event" 추가
- EventTag = `CN.Event.AttackHit` 설정
- 타격 판정 원하는 프레임에 배치

---

## GAS 초기화 전체 흐름

```
ACNUnit::InitializeAbilities(FactionTag)
  ├── ApplyPhysicsConfig()
  ├── ASC->InitAbilityActorInfo(this, this)
  ├── AbilitySet->GiveToAbilitySystem(ASC, Handles):
  │   ├── [1] AttributeSet 생성: UCNUnitAttributeSet
  │   ├── [2] GE 적용:
  │   │   ├── GE_InitStats (Instant) → HP/MaxHP/ATK/DEF/Speed/MaxActionGauge 초기값 설정
  │   │   └── GE_ActionGaugeCharge (Infinite/Periodic) → 자동 게이지 충전 시작
  │   └── [3] GA 부여:
  │       ├── GA_WaveReaction (Tempest 등) → WaveHit 이벤트 트리거
  │       └── GA_Passive (선택) → MoveComplete/KillEnemy 트리거
  ├── 진영 태그 + 유닛 고유 태그 부여
  ├── Dead/ActionReady 태그 이벤트 구독
  ├── 물리 충돌 이벤트 바인딩
  └── 물리 시뮬레이션 상시 활성화
```

---

## 에디터 설정 체크리스트

1. **UCNUnitDefinition 데이터 에셋**:
   - AbilitySet 할당
2. **UCNAbilitySet 데이터 에셋**:
   - GrantedAttributes: `UCNUnitAttributeSet`
   - GrantedEffects: 스탯 초기화 GE + `UCNGameplayEffect_ActionGaugeCharge`
   - GrantedAbilities: WaveReaction GA BP 서브클래스
3. **스탯 초기화 GE** (BP에서 생성):
   - Duration: Instant
   - Modifiers: HP/MaxHP/ATK/DEF/Speed/MaxActionGauge를 Override로 초기값 설정
4. **WaveReaction GA BP 서브클래스**:
   - 부모: UCNGameplayAbility_Tempest (또는 UCNGameplayAbility_WaveReaction)
   - TempestMontage 할당 (AnimNotify CN.Event.AttackHit 포함)
5. **몽타주**:
   - AnimNotify "CN: Send Gameplay Event" 추가
   - EventTag = CN.Event.AttackHit
6. **GameplayCue BP**:
   - `/Game/CN/CombatSystem/GameplayCues/` 폴더에 생성
   - GC.CN.Ability.Tempest.AOE, GC.CN.Ability.Tempest.Hit
