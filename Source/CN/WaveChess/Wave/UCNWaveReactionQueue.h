// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "WaveChess/Wave/CNWaveTypes.h"
#include "UCNWaveReactionQueue.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCNOnQueueProcessingComplete);

/**
 * 파동 시뮬레이션과 GAS를 분리하는 반응 큐
 * 파동 소멸 후 히트 기록을 순서대로 HandleGameplayEvent로 발동
 * AirGAS UAirReactionQueue 패턴 참고
 */
UCLASS(BlueprintType)
class CN_API UCNWaveReactionQueue : public UObject
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 현재 턴 진영 설정 (ProcessQueue 전 호출 필수) */
	UFUNCTION(BlueprintCallable, Category = "CN|Wave")
	void SetCurrentTurnFaction(FGameplayTag InFactionTag);

	/** 히트 엔트리 등록 (파동 시뮬 측에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "CN|Wave")
	void EnqueueHit(const FCNWaveHitEntry& Entry);

	/** 큐를 순차 처리 — HandleGameplayEvent 동기 호출 */
	UFUNCTION(BlueprintCallable, Category = "CN|Wave")
	void ProcessQueue();

	/** 큐 초기화 */
	UFUNCTION(BlueprintCallable, Category = "CN|Wave")
	void ClearQueue();

	/** 큐 내 엔트리 수 */
	UFUNCTION(BlueprintCallable, Category = "CN|Wave")
	int32 GetQueueSize() const;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 사망 유닛 스킵 여부 (GDD 16장: 사망 유닛의 남은 메커니즘 스킵) */
	bool ShouldSkipEntry(const FCNWaveHitEntry& Entry) const;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 히트 엔트리 큐 */
	UPROPERTY()
	TArray<FCNWaveHitEntry> Queue;

	/** 현재 턴 진영 (Ally/Enemy) */
	FGameplayTag CurrentTurnFaction;

public:
	/*--------------------------------------------
		Delegates
	--------------------------------------------*/

	/** 큐 전체 처리 완료 시 */
	UPROPERTY(BlueprintAssignable, Category = "CN|Events")
	FCNOnQueueProcessingComplete OnQueueProcessingComplete;
};