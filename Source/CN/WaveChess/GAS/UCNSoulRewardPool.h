// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "UCNSoulRewardPool.generated.h"

/**
 * 소울 보상 풀 데이터 에셋
 * 캐릭터별 보상 테이블 정의 — UCNUnitDefinition에서 참조
 * PickRewards()로 중복 없는 N개 보상을 랜덤 추출
 */
UCLASS(BlueprintType)
class CN_API UCNSoulRewardPool : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** PrimaryAssetType 상수 */
	static const FPrimaryAssetType CNSoulRewardPoolType;

	/** PrimaryAssetId 반환 */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/** 풀에서 중복 없는 N개 보상을 랜덤 추출 (풀 크기보다 많으면 전부 반환) */
	UFUNCTION(BlueprintCallable, Category = "CN|Soul")
	TArray<FCNSoulReward> PickRewards(int32 Count) const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 보상 풀 (디자이너가 에디터에서 편집) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TArray<FCNSoulReward> Rewards;
};