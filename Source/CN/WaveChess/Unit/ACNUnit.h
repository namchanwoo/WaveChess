// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/GAS/UCNAbilitySet.h"
#include "ACNUnit.generated.h"

class UBoxComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UCNAbilitySystemComponent;
class UCNUnitAttributeSet;
class UCNUnitDefinition;
class ACNBoard;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNOnUnitDeath, ACNUnit*, DeadUnit);

/**
 * 보드 위 단일 유닛 Pawn
 * ASC를 직접 소유하고, GameplayTag로 진영(Ally/Enemy) 구분
 */
UCLASS(BlueprintType, Blueprintable)
class CN_API ACNUnit : public APawn, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNUnit();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin IAbilitySystemInterface
	/** ASC 반환 */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~ End IAbilitySystemInterface
	/*--------------------------------------------
		Public API - Initialization
	--------------------------------------------*/

	/**
	 * GAS 초기화 — 스폰 후 외부에서 호출
	 * AbilitySet 부여(AttributeSet+GE+GA), 태그 설정, Dead 이벤트 구독
	 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void InitializeAbilities(FGameplayTag FactionTag);

	/*--------------------------------------------
		Public API - Board Integration
	--------------------------------------------*/

	/** 보드 위에 배치 (점유 등록 + 월드 위치 + 방향 설정) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void PlaceOnBoard(ACNBoard* Board, const FCNGridCoord& Coord, ECNFacingDir Facing);

	/** 다른 좌표로 이동 (이전 셀 해제 → 새 셀 점유 → 위치 갱신) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool MoveToCoord(const FCNGridCoord& NewCoord);

	/** 보드에서 제거 (점유 해제 + 숨김) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void RemoveFromBoard();

	/** 방향 변경 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void SetFacingDir(ECNFacingDir NewDir);

	/** 보드 점유 변경 없이 좌표+위치만 갱신 (스왑용) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void RelocateToCoord(const FCNGridCoord& NewCoord);

	/*--------------------------------------------
		Public API - Combat Query
	--------------------------------------------*/

	/** 사망 여부 (Dead 태그 확인) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsDead() const;

	/** 아군 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsAlly() const;

	/** 적군 여부 */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	bool IsEnemy() const;

	/*--------------------------------------------
		Public API - Getter
	--------------------------------------------*/

	/** 현재 보드 좌표 */
	FORCEINLINE const FCNGridCoord& GetGridCoord() const { return GridCoord; }

	/** 바라보는 방향 */
	FORCEINLINE ECNFacingDir GetFacingDir() const { return FacingDir; }

	/** 이동 중 여부 */
	FORCEINLINE bool IsMoving() const { return bIsMoving; }

	/** 이동 상태 설정 (MoveUnit AbilityTask에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	void SetIsMoving(bool bInIsMoving);

	/** 소속 보드 */
	FORCEINLINE ACNBoard* GetBoard() const { return CachedBoard; }

	/** 유닛 정의 에셋 */
	FORCEINLINE const UCNUnitDefinition* GetUnitDefinition() const { return UnitDef; }

	/** AttributeSet 접근 (AbilitySet에서 동적 생성, ASC에서 조회) */
	UFUNCTION(BlueprintCallable, Category = "CN|Unit")
	const UCNUnitAttributeSet* GetAttributeSet() const;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 사망 처리 — Dead 태그 감지 시 호출 */
	void OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	/** FacingDir → 액터 Yaw 회전 계산 */
	FRotator FacingDirToRotation(ECNFacingDir Dir) const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 유닛 정의 에셋 (BP에서 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UCNUnitDefinition> UnitDef;

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 루트 씬 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 스켈레탈 메시 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComp;

	/** 퐁 구체 충돌 영역 (PongTrace Block) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> PongHitBox;

	/** 어빌리티 시스템 컴포넌트 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	TObjectPtr<UCNAbilitySystemComponent> AbilitySystemComp;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 현재 보드 좌표 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	FCNGridCoord GridCoord;

	/** 바라보는 방향 */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	ECNFacingDir FacingDir = ECNFacingDir::Up;

	/** 소속 보드 참조 */
	UPROPERTY()
	TObjectPtr<ACNBoard> CachedBoard;

	/** AbilitySet 부여 핸들 (해제용) */
	FCNAbilitySet_GrantedHandles GrantedHandles;

	/** GAS 초기화 완료 여부 */
	bool bAbilitiesInitialized = false;

	/** 이동 중 여부 (MoveUnit AbilityTask에서 제어) */
	UPROPERTY(VisibleAnywhere, Category = "CN|Debug")
	bool bIsMoving = false;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 유닛 사망 시 브로드캐스트 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnUnitDeath OnUnitDeath;
};
