// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "UCNWaveChessSubsystem.generated.h"

class ACNUnit;
class ACNBoard;
class UCNTurnManager;
class UCNWaveReactionQueue;
class UGameplayEffect;

/** 보드 셀 입력 브로드캐스트 (PlayerController → AbilityTask/TurnManager) */
DECLARE_MULTICAST_DELEGATE_OneParam(FCNBoardCellBroadcast, const FCNGridCoord&);

/**
 * Wave Chess 전투 규칙의 통합 API
 * 유닛 스폰/추적/쿼리, TurnManager/WaveReactionQueue 소유, 보드 입력 중계
 */
UCLASS()
class CN_API UCNWaveChessSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UWorldSubsystem Interface
	/** TurnManager, WaveReactionQueue 생성 + 초기화 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UWorldSubsystem Interface

	/*--------------------------------------------
		Public API - Board
	--------------------------------------------*/

	/** 현재 보드 설정 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	void SetBoard(ACNBoard* Board);

	/** 현재 보드 조회 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	ACNBoard* GetBoard() const;

	/*--------------------------------------------
		Public API - Owned Systems
	--------------------------------------------*/

	/** 턴 매니저 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	UCNTurnManager* GetTurnManager() const;

	/** 파동 반응 큐 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	UCNWaveReactionQueue* GetWaveReactionQueue() const;

	/*--------------------------------------------
		Public API - Board Input Broadcast
	--------------------------------------------*/

	/** 보드 셀 클릭 브로드캐스트 (PlayerController가 호출, AbilityTask/TurnManager가 수신) */
	FCNBoardCellBroadcast OnBoardCellClicked;

	/** 보드 셀 호버 진입 브로드캐스트 */
	FCNBoardCellBroadcast OnBoardCellHovered;

	/** 보드 셀 호버 이탈 브로드캐스트 */
	FCNBoardCellBroadcast OnBoardCellUnhovered;

	/*--------------------------------------------
		Public API - Unit Management
	--------------------------------------------*/

	/**
	 * 유닛 스폰 + 보드 배치 + GAS 초기화
	 * FacingDir은 FactionTag에 따라 자동 결정 (Ally→Up, Enemy→Down)
	 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	ACNUnit* SpawnUnit(TSubclassOf<ACNUnit> UnitClass, const FCNGridCoord& Coord, FGameplayTag FactionTag);

	/** 진영별 유닛 조회 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	TArray<ACNUnit*> GetUnitsByFaction(FGameplayTag FactionTag) const;

	/** 전체 활성 유닛 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	const TArray<ACNUnit*>& GetAllUnits() const;

	/** Dead 태그 유닛 일괄 보드 제거 + 목록에서 삭제 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	void RemoveDeadUnits();

	/** 활성 유닛 수 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	int32 GetActiveUnitCount() const;

	/*--------------------------------------------
		Public API - GE References
	--------------------------------------------*/

	/** 데미지 GE 클래스 (에디터/BP에서 GE_Damage 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> DamageGEClass;

	/** 힐 GE 클래스 (에디터/BP에서 GE_Heal 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> HealGEClass;

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 현재 보드 */
	UPROPERTY()
	TObjectPtr<ACNBoard> CachedBoard;

	/** 턴 매니저 (소유) */
	UPROPERTY()
	TObjectPtr<UCNTurnManager> TurnManager;

	/** 파동 반응 큐 (소유) */
	UPROPERTY()
	TObjectPtr<UCNWaveReactionQueue> WaveReactionQueue;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 활성 유닛 목록 */
	UPROPERTY()
	TArray<TObjectPtr<ACNUnit>> ActiveUnits;

	/** GetAllUnits 반환용 캐시 (TObjectPtr → raw ptr 변환) */
	mutable TArray<ACNUnit*> CachedRawUnits;
};
