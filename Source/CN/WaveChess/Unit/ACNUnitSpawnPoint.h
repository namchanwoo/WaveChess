// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "ACNUnitSpawnPoint.generated.h"

class ACNUnit;

/**
 * 유닛 스폰 위치 마커 (임시 배치 시스템)
 * 레벨에 배치 → StartMatch() 시 해당 위치에 유닛 자동 스폰
 * 추후 배치 시스템으로 교체 예정
 */
UCLASS(Blueprintable)
class CN_API ACNUnitSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNUnitSpawnPoint();

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin AActor Interface
	virtual void BeginPlay() override;
	//~ End AActor Interface

public:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 스폰할 유닛 클래스 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Spawn")
	TSubclassOf<ACNUnit> UnitClass;

	/** 진영 (CN.Faction 하위만 선택 가능) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Spawn", meta = (Categories = "CN.Faction"))
	FGameplayTag FactionTag;

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** OnMatchStarted 수신 → 유닛 스폰 */
	void OnMatchStarted();
};