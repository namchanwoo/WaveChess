# Unit 시스템 기술 문서

**한줄 요약**: 보드 위 유닛(ACNUnit)의 생성, GAS 초기화, 보드 배치/이동/제거, 방향, 사망 처리를 담당하는 Pawn 기반 시스템

**최종 갱신**: 2026-03-28

**관련 GDD**: 5장 (유닛 시스템)

**소스 경로**: `Source/CN/WaveChess/Unit/`

---

## 파일 구성

| 파일 | 역할 |
|------|------|
| `ACNUnit.h/cpp` | 유닛 Pawn 본체 (ASC 소유, 보드 연동, 사망 처리) |
| `UCNUnitDefinition.h/cpp` | 유닛 정의 DataAsset (ID, 이름, AbilitySet, 태그) |
| `UCNUnitAnimInstance.h/cpp` | 유닛 공통 AnimInstance (이동/방향 동기화) |
| `CNUnitTypes.h` | 유닛 관련 열거형 (ECNFacingDir) |

---

## 1. ACNUnit 클래스 상세

### 1.1 상속 구조

```
APawn
  + IAbilitySystemInterface
    = ACNUnit
```

- `APawn` 상속: PlayerController 없이 보드 위 독립 액터로 동작
- `IAbilitySystemInterface` 구현: `GetAbilitySystemComponent()` 오버라이드로 GAS 연동
- `PrimaryActorTick.bCanEverTick = false`: Tick 사용 안 함 (이벤트 기반 설계)

### 1.2 컴포넌트 구성

| 컴포넌트 | 타입 | 역할 |
|----------|------|------|
| `SceneRoot` | `USceneComponent` | 루트 컴포넌트 |
| `SkeletalMeshComp` | `USkeletalMeshComponent` | 유닛 비주얼 (SceneRoot에 부착) |
| `AbilitySystemComp` | `UCNAbilitySystemComponent` | GAS 어빌리티 시스템 (유닛이 직접 소유) |

모든 컴포넌트는 생성자에서 `CreateDefaultSubobject`로 생성된다.

### 1.3 초기화 흐름 (InitializeAbilities)

스폰 후 외부에서 `InitializeAbilities(FactionTag)` 호출. 순서:

1. **중복 호출 방어**: `bAbilitiesInitialized == true`이면 Warning 로그 후 무시
2. **ASC nullptr 검증**: 실패 시 Error 로그 후 리턴
3. **ASC 초기화**: `InitAbilityActorInfo(this, this)` -- Owner와 Avatar 모두 자기 자신
4. **AbilitySet 부여**: `UnitDef->AbilitySet->GiveToAbilitySystem(ASC, GrantedHandles)`
   - AttributeSet 동적 생성
   - 초기화 GE 적용 (스탯 초기값)
   - GA 부여 (스킬/패시브)
   - `GrantedHandles`에 핸들 저장 (추후 해제용)
5. **태그 부여**:
   - `FactionTag` 추가 (TAG_CN_Faction_Ally 또는 TAG_CN_Faction_Enemy)
   - `UnitDef->UnitTags` 추가 (유닛 고유 태그)
6. **Dead 태그 이벤트 구독**: `TAG_CN_State_Dead`의 NewOrRemoved 이벤트에 `OnDeadTagChanged` 바인딩
7. **플래그 설정**: `bAbilitiesInitialized = true`

### 1.4 보드 연동 함수

4개의 보드 연동 함수가 있으며, 각각 용도와 동작이 다르다:

| 함수 | 점유 등록 | 점유 해제 | 위치 갱신 | 방향 설정 | 숨김 처리 | 용도 |
|------|:---------:|:---------:|:---------:|:---------:|:---------:|------|
| `PlaceOnBoard` | O | - | O | O | - | 최초 배치 (스폰 직후) |
| `MoveToCoord` | O (새 셀) | O (이전 셀) | O | - | - | 일반 이동 (GA에서 호출) |
| `RelocateToCoord` | - | - | O | - | - | 스왑용 (점유 상태는 외부에서 관리) |
| `RemoveFromBoard` | - | O | - | - | O | 사망/퇴장 시 보드에서 제거 |

**상세 설명**:

- **PlaceOnBoard(Board, Coord, Facing)**: 보드 참조 캐싱 + 좌표/방향 저장 + `Board->SetOccupant` + 월드 위치/회전 설정. 최초 배치 전용.
- **MoveToCoord(NewCoord)**: 유효성 검증 후 이전 좌표 `ClearOccupant` -> 새 좌표 `SetOccupant` -> 위치 갱신. `bool` 반환 (실패 시 false).
- **RelocateToCoord(NewCoord)**: 좌표와 월드 위치만 갱신. 점유 등록/해제 없음. 두 유닛의 위치를 교환하는 스왑 시나리오에서 사용 (점유 상태는 호출자가 별도 관리).
- **RemoveFromBoard()**: `ClearOccupant` 후 `SetActorHiddenInGame(true)` + `SetActorEnableCollision(false)`. 액터 자체는 파괴하지 않음.

### 1.5 방향 시스템

`ECNFacingDir` 열거형을 Yaw 회전값으로 변환하는 `FacingDirToRotation` 내부 함수:

| ECNFacingDir | Yaw (도) | 의미 |
|:------------:|:--------:|------|
| `Up` | 180.0 | 보드 위쪽(적 진영) 바라봄 -- 아군 기본 방향 |
| `Down` | 0.0 | 보드 아래쪽(아군 진영) 바라봄 -- 적군 기본 방향 |
| `Left` | 90.0 | 보드 왼쪽 바라봄 |
| `Right` | -90.0 | 보드 오른쪽 바라봄 |

`SetFacingDir(NewDir)`: `FacingDir` 멤버 갱신 + `SetActorRotation` 호출.

GDD 9장 파동 굴절에서 방향이 핵심 역할을 한다:
- Up/Down 방향 유닛은 가로벽 생성
- Left/Right 방향 유닛은 세로벽 생성

### 1.6 사망 처리

```
HP 0 이하 (GE에 의해)
  -> ASC에 TAG_CN_State_Dead 부여
    -> OnDeadTagChanged 콜백 (NewCount > 0)
      -> OnUnitDeath 델리게이트 Broadcast(this)
        -> 외부 시스템이 수신 (턴 매니저, 승패 판정 등)
```

- `IsDead()`: `AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_State_Dead)` 확인
- `OnUnitDeath`: `FCNOnUnitDeath` 다이나믹 멀티캐스트 델리게이트 (BlueprintAssignable)
- `RemoveFromBoard()`는 별도 호출 필요 (사망 처리 자체에 포함되지 않음)

### 1.7 팩션 쿼리

| 함수 | 확인 태그 | 용도 |
|------|----------|------|
| `IsAlly()` | `TAG_CN_Faction_Ally` | 아군 여부 판별 |
| `IsEnemy()` | `TAG_CN_Faction_Enemy` | 적군 여부 판별 |

ASC가 nullptr이면 false 반환. 태그 기반이므로 런타임 진영 변경도 가능.

### 1.8 이동 상태

- `bIsMoving`: MoveUnit AbilityTask에서 이동 시작/종료 시 `SetIsMoving(true/false)` 호출
- `IsMoving()`: AnimInstance에서 매 프레임 읽어 Idle/Walk 애니메이션 전환에 사용
- 보드 점유 상태와는 무관한 순수 애니메이션 플래그

### 1.9 런타임 상태 요약

| 변수 | 타입 | 설명 |
|------|------|------|
| `GridCoord` | `FCNGridCoord` | 현재 보드 좌표 |
| `FacingDir` | `ECNFacingDir` | 바라보는 방향 (기본값: Up) |
| `CachedBoard` | `ACNBoard*` | 소속 보드 참조 |
| `GrantedHandles` | `FCNAbilitySet_GrantedHandles` | AbilitySet 부여 핸들 (해제용) |
| `bAbilitiesInitialized` | `bool` | GAS 초기화 완료 플래그 |
| `bIsMoving` | `bool` | 이동 중 여부 |

---

## 2. UCNUnitDefinition DataAsset

`UPrimaryDataAsset` 상속. GDD 유닛 테이블의 1행 = 1개 에셋.

### 프로퍼티

| 프로퍼티 | 타입 | 역할 |
|----------|------|------|
| `UnitID` | `FName` | 유닛 고유 식별자 (에셋 매니저 키로 사용) |
| `UnitName` | `FText` | 유닛 표시 이름 (UI용, 지역화 가능) |
| `AbilitySet` | `UCNAbilitySet*` | GAS 묶음 -- AttributeSet + 초기화 GE + GA 포함 |
| `UnitTags` | `FGameplayTagContainer` | 유닛 고유 태그 (진영 태그와 별도) |

### PrimaryAssetId 생성 방식

```cpp
FPrimaryAssetId("CNUnit", UnitID)
```

- AssetType: `"CNUnit"` (고정 문자열)
- AssetName: `UnitID` 프로퍼티 값
- 에셋 매니저에서 `"CNUnit"` 타입으로 검색/로드 가능

### 설계 포인트

- 비주얼(메시)은 이 DataAsset에 포함하지 않음 -- ACNUnit BP 서브클래스의 SkeletalMeshComp에서 설정
- 스탯 초기값은 AbilitySet 내 초기화 GE에서 설정 (DataAsset에 직접 수치 없음)

---

## 3. UCNUnitAnimInstance

`UAnimInstance` 상속. 유닛의 상태를 AnimBP에서 읽을 수 있도록 동기화.

### 동기화 프로퍼티

| 프로퍼티 | 타입 | AnimBP 용도 |
|----------|------|------------|
| `bIsMoving` | `bool` | Idle <-> Walk 상태 전환 |
| `FacingDirection` | `int32` | 방향별 애니메이션 분기 (0=Up, 1=Down, 2=Left, 3=Right) |

### NativeUpdateAnimation 로직

매 프레임 실행:

1. `OwnerUnit` 유효성 확인 (WeakObjectPtr)
2. 무효한 경우 `TryGetPawnOwner()`로 재취득 시도
3. 유효하면 동기화:
   - `bIsMoving = OwnerUnit->IsMoving()`
   - `FacingDirection = static_cast<int32>(OwnerUnit->GetFacingDir())`

### NativeInitializeAnimation

- `TryGetPawnOwner()`로 소유 Pawn을 `ACNUnit*`으로 캐싱

---

## 4. CNUnitTypes.h -- ECNFacingDir

```cpp
UENUM(BlueprintType)
enum class ECNFacingDir : uint8
{
    Up,     // 상 -> 가로벽 생성 (파동 굴절)
    Down,   // 하 -> 가로벽 생성
    Left,   // 좌 -> 세로벽 생성
    Right,  // 우 -> 세로벽 생성
};
```

| 값 | 정수값 | 파동 굴절 시 생성되는 벽 | 기본 사용 진영 |
|:--:|:------:|:----------------------:|:-------------:|
| Up | 0 | 가로벽 | 아군 |
| Down | 1 | 가로벽 | 적군 |
| Left | 2 | 세로벽 | - |
| Right | 3 | 세로벽 | - |

---

## 5. GDD 5장과의 매핑

| GDD 항목 | 구현 상태 | 구현 위치 |
|----------|:---------:|----------|
| **5.1 유닛 구성** (아군 6 + 적군 6) | 구조 완료, 구체적 유닛 미설계 | `UCNWaveChessSubsystem`에서 스폰 관리 |
| **5.2 유닛 스탯** (ATK, DEF, HP) | 완료 | `UCNUnitAttributeSet` (별도 파일) + 초기화 GE |
| **5.3 바라보는 방향** (4방향) | 완료 | `ECNFacingDir` + `ACNUnit::FacingDirToRotation` |
| **5.4 유닛 메커니즘** (스킬/패시브) | 구조 완료 | `UCNAbilitySet`의 GA로 부여, 구체적 GA 미구현 |
| **5.5 메커니즘 트리거** | 구조 완료 | GAS 이벤트 태그 (WaveHit, MoveComplete, KillEnemy) |
| **5.6 유닛 사망** (HP 0 -> 보드 제거) | 완료 | Dead 태그 -> OnDeadTagChanged -> OnUnitDeath 델리게이트 |

---

## 6. 블루프린트에서 설정해야 할 항목

ACNUnit BP 서브클래스 생성 시 다음을 설정해야 한다:

| 항목 | 위치 | 설명 |
|------|------|------|
| `UnitDef` | ACNUnit > CN\|Config | UCNUnitDefinition DataAsset 할당 |
| `SkeletalMesh` | SkeletalMeshComp > Mesh | 유닛 외형 메시 할당 |
| `AnimClass` | SkeletalMeshComp > Animation | UCNUnitAnimInstance 기반 AnimBP 할당 |
| `AbilitySet` | UCNUnitDefinition > CN\|Config | GA/GE/AttributeSet 묶음 할당 |
| `UnitID` | UCNUnitDefinition > CN\|Config | 고유 식별자 설정 (PrimaryAssetId에 사용) |
| `UnitName` | UCNUnitDefinition > CN\|Config | UI 표시 이름 |
| `UnitTags` | UCNUnitDefinition > CN\|Config | 유닛 고유 태그 (진영 태그는 런타임 부여) |

**주의**: 진영 태그(Faction)는 BP에서 설정하지 않음. `InitializeAbilities(FactionTag)` 호출 시 파라미터로 전달된다.
