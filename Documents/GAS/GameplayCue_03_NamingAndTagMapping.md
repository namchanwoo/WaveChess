# GameplayCue 네이밍 규칙 및 태그 매핑 (UE 5.7)

> 엔진 소스 코드 직접 분석 기반 문서

---

## 1. 태그 규칙

모든 GameplayCue 태그는 반드시 **`GameplayCue.`** 접두사로 시작해야 한다.

```
GameplayCue.Damage.Physical
GameplayCue.Damage.Physical.Slash
GameplayCue.Heal.Health
GameplayCue.Buff.Speed
GameplayCue.Debuff.Fire.Burning
```

### 계층 구조와 Override

태그는 계층적으로 매칭된다. `GameplayCue.Damage.Physical.Slash` 이벤트가 발생하면:

1. `GameplayCue.Damage.Physical.Slash` 핸들러를 먼저 찾는다
2. 없으면 `GameplayCue.Damage.Physical` 핸들러를 찾는다
3. 없으면 `GameplayCue.Damage` 핸들러를 찾는다

**IsOverride 플래그**: Notify의 `IsOverride`가 `true`이면 매칭 후 부모 태그 핸들러를 호출하지 않는다.

```
예: GameplayCue.Damage.Physical.Slash (IsOverride=true)
-> 이 핸들러만 실행, GameplayCue.Damage.Physical은 호출 안됨

예: GameplayCue.Damage.Physical.Slash (IsOverride=false)
-> 이 핸들러 실행 후 GameplayCue.Damage.Physical도 실행
```

---

## 2. 에셋 이름으로 자동 태그 매핑

소스: `GameplayCueNotify_Static::DeriveGameplayCueTagFromAssetName()`, `GameplayCueNotify_Actor::DeriveGameplayCueTagFromAssetName()`

Notify 에셋의 이름에서 자동으로 GameplayCue 태그를 유도한다.

### 규칙

에셋 이름에서 `GameplayCue` 이후의 부분을 `_`에서 `.`으로 변환하여 태그를 만든다.

```
에셋 이름: GCN_Damage_Physical_Slash
유도 태그: GameplayCue.Damage.Physical.Slash

에셋 이름: GC_Heal_Health
유도 태그: GameplayCue.Heal.Health
```

접두사 패턴:
- `GCN_` -> `GameplayCue.`
- `GC_`  -> `GameplayCue.`
- `GameplayCue_` -> `GameplayCue.`
- `Default__` 접두사는 무시됨

### 수동 태그 지정

에셋의 `GameplayCueTag` 프로퍼티를 직접 설정하면 자동 유도를 덮어쓴다.
에디터에서 `meta=(Categories="GameplayCue")`로 필터링된 태그 선택기를 제공한다.

```cpp
// Static Notify
UPROPERTY(EditDefaultsOnly, Category=GameplayCue, meta=(Categories="GameplayCue"))
FGameplayTag GameplayCueTag;

// Actor Notify
UPROPERTY(EditDefaultsOnly, Category=GameplayCue, meta=(Categories="GameplayCue"))
FGameplayTag GameplayCueTag;
```

---

## 3. UGameplayCueSet: 태그 -> Notify 매핑

소스: `GameplayCueSet.h`

### 구조

```cpp
USTRUCT()
struct FGameplayCueNotifyData
{
    FGameplayTag GameplayCueTag;                       // 매핑 태그
    FSoftObjectPath GameplayCueNotifyObj;               // Notify 에셋 경로
    UClass* LoadedGameplayCueClass;                     // 로드된 클래스 (transient)
    int32 ParentDataIdx;                               // 부모 태그 데이터 인덱스
};

UCLASS()
class UGameplayCueSet : public UDataAsset
{
    TArray<FGameplayCueNotifyData> GameplayCueData;    // 전체 매핑 데이터
    TMap<FGameplayTag, int32> GameplayCueDataMap;      // 태그 -> 인덱스 가속 맵
};
```

### 탐색 흐름 (HandleGameplayCue)

```
1. GameplayCueDataMap에서 태그로 인덱스 조회
2. 인덱스가 있으면 해당 Notify 클래스 로드/실행
3. 없으면 태그의 부모를 따라 올라가며 반복
4. ParentDataIdx를 통해 부모 체인을 효율적으로 탐색
```

### 정적 기반 태그

```cpp
static FGameplayTag BaseGameplayCueTag();
// "GameplayCue" 태그를 반환 - 모든 GameplayCue의 루트
```

---

## 4. GameplayCue Translator 시스템

소스: `GameplayCueTranslator.h`

**런타임에 GameplayCue 태그를 다른 태그로 변환**하는 시스템.
커스터마이제이션과 오버라이드에 유용하다.

### 사용 예시

```
1. 영웅별 커스텀 이펙트:
   GameplayCue.Hero.Victory -> GameplayCue.Steel.Victory     (Steel 영웅일 때)
   GameplayCue.Hero.Victory -> GameplayCue.Rampage.Victory   (Rampage 영웅일 때)

2. 물리 재질별 임팩트:
   GameplayCue.Impact.Material -> GameplayCue.Impact.Stone   (돌 표면)
   GameplayCue.Impact.Material -> GameplayCue.Impact.Wood    (나무 표면)
   GameplayCue.Impact.Material -> GameplayCue.Impact.Water   (물 표면)
```

### 구현 방법

```cpp
// 1. UGameplayCueTranslator 상속
UCLASS()
class UMyGameplayCueTranslator : public UGameplayCueTranslator
{
    GENERATED_BODY()

public:
    // 가능한 변환 규칙 정의 (시작 시 한 번 호출)
    virtual void GetTranslationNameSpawns(
        TArray<FGameplayCueTranslationNameSwap>& SwapList) const override
    {
        FGameplayCueTranslationNameSwap Swap;
        Swap.FromName = FName(TEXT("Hero"));
        
        Swap.ToNames.Reset();
        Swap.ToNames.Add(FName(TEXT("WarriorClass")));
        SwapList.Add(Swap);

        Swap.ToNames.Reset();
        Swap.ToNames.Add(FName(TEXT("MageClass")));
        SwapList.Add(Swap);
    }

    // 런타임 변환 결정 (매 호출마다)
    // 반환값 = GetTranslationNameSpawns에서 반환한 배열의 인덱스
    virtual int32 GameplayCueToTranslationIndex(
        const FName& TagName, AActor* TargetActor,
        const FGameplayCueParameters& Parameters) const override
    {
        if (AMyCharacter* Char = Cast<AMyCharacter>(TargetActor))
        {
            if (Char->IsWarrior()) return 0;  // -> WarriorClass
            if (Char->IsMage())    return 1;  // -> MageClass
        }
        return INDEX_NONE; // 변환하지 않음
    }

    // 우선순위 (높을수록 먼저 변환 시도)
    virtual int32 GetPriority() const override { return 10; }

    // 활성화 여부
    virtual bool IsEnabled() const override { return true; }
};
```

### Translation Manager

```cpp
struct FGameplayCueTranslationManager
{
    // 런타임 태그 변환 (메인 함수)
    void TranslateTag(FGameplayTag& Tag, AActor* TargetActor,
                      const FGameplayCueParameters& Parameters);
    
    // 변환 테이블 빌드 (시작 시 호출)
    void BuildTagTranslationTable();
    
    // 디버그 출력
    void PrintTranslationTable();
};
```

### 디버그 명령어

| 명령어 | 설명 |
|---|---|
| `Log LogGameplayCueTranslator Verbose` | 태그 변환 로깅 활성화 |
| `GameplayCue.PrintGameplayCueTranslator` | 변환 LUT 출력 |
| `GameplayCue.BuildGameplayCueTranslator` | 변환 LUT 재빌드 |

---

## 5. GameplayCue 에셋 탐색 경로

### 경로 설정

소스: `AbilitySystemGlobals.h`, `GameplayAbilitiesDeveloperSettings.h`

```ini
; DefaultGame.ini (UE 5.5+ 권장 방식)
[/Script/GameplayAbilities.GameplayAbilitiesDeveloperSettings]
+GameplayCueNotifyPaths="/Game/Effects/GameplayCues"

; 레거시 방식 (UE 5.5에서 deprecated 예고)
[/Script/GameplayAbilities.AbilitySystemGlobals]
+GameplayCueNotifyPaths="/Game/Effects/GameplayCues"
```

경로를 지정하지 않으면 `/Game/` 전체를 스캔한다 (대규모 프로젝트에서는 느리다).

### 런타임 경로 추가/제거

```cpp
// UAbilitySystemGlobals를 통해
UAbilitySystemGlobals::Get().AddGameplayCueNotifyPath("/Game/MyPlugin/GameplayCues");
UAbilitySystemGlobals::Get().RemoveGameplayCueNotifyPath("/Game/OldPath");

// UGameplayCueManager를 통해 (RuntimeObjectLibrary 재초기화 포함)
UGameplayCueManager* GCM = UAbilitySystemGlobals::Get().GetGameplayCueManager();
GCM->AddGameplayCueNotifyPath("/Game/NewPath", true);    // true = 즉시 재스캔
GCM->RemoveGameplayCueNotifyPath("/Game/OldPath", true);
```

### Object Library 구조

```
1. RuntimeGameplayCueObjectLibrary
   - "항상 로드되는" 경로에서 초기화
   - 시작 시 스캔/로드
   - 글로벌 GameplayCueSet에 등록

2. EditorGameplayCueObjectLibrary (에디터 전용)
   - "모든 유효한" 경로에서 초기화
   - 에디터 도구용으로만 사용
   - 클래스를 로드하거나 직접 스캔하지 않음
```

---

## 6. 권장 네이밍 패턴

### 태그 구조

```
GameplayCue.<Category>.<Subcategory>.<Detail>

예시:
GameplayCue.Character.Hit.Physical
GameplayCue.Character.Hit.Fire
GameplayCue.Character.Death
GameplayCue.Weapon.Fire.Rifle
GameplayCue.Weapon.Impact.Metal
GameplayCue.Ability.FireBall.Cast
GameplayCue.Ability.FireBall.Explosion
GameplayCue.Status.Burning
GameplayCue.Status.Frozen
GameplayCue.UI.LevelUp
```

### 에셋 네이밍

```
GCN_<TagPath>

예시:
GCN_Character_Hit_Physical     -> GameplayCue.Character.Hit.Physical
GCN_Ability_FireBall_Cast      -> GameplayCue.Ability.FireBall.Cast
GCN_Status_Burning             -> GameplayCue.Status.Burning
```
