// Copyright CN Project. All Rights Reserved.

#include "WaveChess/GAS/UCNSoulRewardPool.h"

#include "Algo/RandomShuffle.h"

const FPrimaryAssetType UCNSoulRewardPool::CNSoulRewardPoolType = TEXT("SoulRewardPool");

FPrimaryAssetId UCNSoulRewardPool::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(CNSoulRewardPoolType, GetFName());
}

TArray<FCNSoulReward> UCNSoulRewardPool::PickRewards(int32 Count) const
{
	if (Rewards.Num() == 0 || Count <= 0)
	{
		return {};
	}

	// 복사 후 셔플
	TArray<FCNSoulReward> Shuffled = Rewards;
	const int32 ResultCount = FMath::Min(Count, Shuffled.Num());

	for (int32 i = Shuffled.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Shuffled.Swap(i, j);
	}

	// 앞에서 Count개 추출
	Shuffled.SetNum(ResultCount);
	return Shuffled;
}