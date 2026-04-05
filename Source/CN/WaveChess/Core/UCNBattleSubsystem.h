// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "UCNWaveChessSubsystem.generated.h"

class ACNUnit;
class ACNPongActor;
class UGameplayEffect;

/**
 * Wave Chess 전투 규칙의 통합 API (v3.0)
 * 유닛 스폰/추적/쿼리, 퐁 구체 소유, 유닛 클릭 → 슬링샷 트리거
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
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End UWorldSubsystem Interface

	/*--------------------------------------------
		Public API - Match Flow
	--------------------------------------------*/

	/** 매치 시작 — 퐁 구체 이동 개시 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	void StartMatch();

	/*--------------------------------------------
		Public API - Pong
	--------------------------------------------*/

	/** 퐁 구체 액터 스폰 (매치 시작 전 호출) */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	void SpawnPongActor();

	/** 퐁 구체 액터 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	ACNPongActor* GetPongActor() const;

	/*--------------------------------------------
		Public API - Unit Click (ATB)
	--------------------------------------------*/

	/** 유닛 클릭 → ActionReady 확인 → 슬링샷 GA 트리거 */
	void HandleUnitClickForATB(ACNUnit* ClickedUnit);

	/*--------------------------------------------
		Public API - Unit Management
	--------------------------------------------*/

	/** 유닛 스폰 + 월드 위치 배치 + GAS 초기화 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	ACNUnit* SpawnUnit(TSubclassOf<ACNUnit> UnitClass, FVector WorldPosition, FGameplayTag FactionTag);

	/** 진영별 유닛 조회 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	TArray<ACNUnit*> GetUnitsByFaction(FGameplayTag FactionTag) const;

	/** 전체 활성 유닛 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	const TArray<ACNUnit*>& GetAllUnits() const;

	/** Dead 태그 유닛 일괄 제거 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	void RemoveDeadUnits();

	/** 활성 유닛 수 */
	UFUNCTION(BlueprintCallable, Category = "CN|WaveChess")
	int32 GetActiveUnitCount() const;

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
		Cached References
	--------------------------------------------*/

	/** 퐁 구체 액터 */
	UPROPERTY()
	TObjectPtr<ACNPongActor> PongActor;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 활성 유닛 목록 */
	UPROPERTY()
	TArray<TObjectPtr<ACNUnit>> ActiveUnits;

	/** GetAllUnits 반환용 캐시 */
	mutable TArray<ACNUnit*> CachedRawUnits;
};