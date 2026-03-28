// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "UCNUnitDefinition.generated.h"

class UCNAbilitySet;

/**
 * 유닛 정의 데이터 에셋
 * GDD 유닛 테이블의 1행 = 1 에셋
 * 비주얼(메시)은 ACNUnit BP 서브클래스에서 설정
 */
UCLASS(BlueprintType)
class CN_API UCNUnitDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** PrimaryAssetId 반환 (에셋 매니저 식별용) */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/*--------------------------------------------
		Configuration - Identity
	--------------------------------------------*/

	/** 유닛 고유 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FName UnitID;

	/** 유닛 표시 이름 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FText UnitName;

	/*--------------------------------------------
		Configuration - GAS
	--------------------------------------------*/

	/** GAS 묶음 (스탯 초기화 GE + 스킬/패시브 GA + AttributeSet) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UCNAbilitySet> AbilitySet;

	/*--------------------------------------------
		Configuration - Tags
	--------------------------------------------*/

	/** 유닛 고유 태그 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FGameplayTagContainer UnitTags;
};