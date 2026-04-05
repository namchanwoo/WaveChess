// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "UCNBattleSubsystem.generated.h"

class ACNUnit;
class UGameplayEffect;
struct FCNSoulReward;

/** 매치 시작 시 브로드캐스트 */
DECLARE_MULTICAST_DELEGATE(FCNOnMatchStarted);

/**
 * Wave Chess 전투 규칙의 통합 API
 * 유닛 스폰/추적/쿼리, 유닛 클릭 → 슬링샷 트리거
 */
UCLASS()
class CN_API UCNBattleSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UWorldSubsystem Interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UWorldSubsystem Interface

	/*--------------------------------------------
		Public API - Match Flow
	--------------------------------------------*/

	/** 매치 시작 — OnMatchStarted 브로드캐스트 */
	UFUNCTION(BlueprintCallable, Category = "CN|Battle")
	void StartMatch();

	/** 매치 시작 델리게이트 (SpawnPoint 등이 구독) */
	FCNOnMatchStarted OnMatchStarted;

	/*--------------------------------------------
		Public API - Unit Management
	--------------------------------------------*/

	/** 유닛 스폰 + 월드 위치 배치 + GAS 초기화 + 목록 등록 */
	UFUNCTION(BlueprintCallable, Category = "CN|Battle")
	ACNUnit* SpawnUnit(TSubclassOf<ACNUnit> UnitClass, FVector WorldPosition, FGameplayTag FactionTag);

	/** 진영별 유닛 조회 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	TArray<ACNUnit*> GetUnitsByFaction(FGameplayTag FactionTag) const;

	/** 전체 활성 유닛 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	TArray<ACNUnit*> GetAllUnits() const;

	/** 활성 유닛 수 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	int32 GetActiveUnitCount() const;

	/*--------------------------------------------
		Public API - Soul Reward
	--------------------------------------------*/

	/** 보상 선택 완료 — 보상 적용 + 게임 재개 (ACNHUD에서 호출) */
	void OnRewardSelectionComplete(ACNUnit* Unit, const FCNSoulReward& SelectedReward);

	/** 보상 선택 진행 중 여부 */
	FORCEINLINE bool IsRewardSelectionActive() const { return bIsRewardSelectionActive; }

	/*--------------------------------------------
		Public API - GE References
	--------------------------------------------*/

	/** 데미지 GE 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> DamageGEClass;

	/** 힐 GE 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayEffect> HealGEClass;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 유닛 사망 델리게이트 수신 — ActiveUnits 제거 + RemoveFromArena + Destroy */
	UFUNCTION()
	void OnUnitDied(ACNUnit* DeadUnit);

	/** 소울 보상 준비 수신 — 3장 카드 추출 + 일시정지 + HUD에 전달 */
	UFUNCTION()
	void OnSoulRewardReady(ACNUnit* Unit);

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 활성 유닛 목록 */
	UPROPERTY()
	TArray<TObjectPtr<ACNUnit>> ActiveUnits;

	/** 보상 선택 진행 중 여부 */
	bool bIsRewardSelectionActive = false;
};