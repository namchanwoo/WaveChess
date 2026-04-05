// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "ActiveGameplayEffectHandle.h"
#include "CNSoulRewardTypes.generated.h"

class UGameplayAbility;

/**
 * 소울 보상 데이터 — 카드 UI 표시 + 보상 GA 참조
 * 모든 보상은 GA 하나로 통합 처리 (스킬/버프/힐/월드액션 등)
 * 즉시 보상: GA에 TAG_CN_Event_SoulRewardGranted 트리거 설정 → 자동 실행 → EndAbility
 * 영구 보상: 트리거 없이 ASC에 부여된 상태로 유지
 */
USTRUCT(BlueprintType)
struct FCNSoulReward
{
	GENERATED_BODY()

	/** 카드 표시 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FText RewardName;

	/** 카드 설명 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FText RewardDescription;

	/** 카드 아이콘 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSoftObjectPtr<UTexture2D> RewardIcon;

	/** 보상 GA — 이것 하나로 모든 보상 처리 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<UGameplayAbility> RewardAbility;

	/** 하단 카드 컨테이너에 표시할지 (영구 스킬이면 true, 즉시 효과면 false) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	bool bShowInCardContainer = false;
};

/**
 * 부여된 보상 추적 핸들 — GA 해제 + UI 표시용
 */
USTRUCT(BlueprintType)
struct FCNSoulRewardGrantedHandle
{
	GENERATED_BODY()

	/** 원본 보상 데이터 (UI 표시용) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Config")
	FCNSoulReward RewardData;

	/** 부여된 GA 핸들 (해제용) */
	UPROPERTY()
	FGameplayAbilitySpecHandle AbilityHandle;
};