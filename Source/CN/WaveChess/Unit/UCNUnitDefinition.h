// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "UCNUnitDefinition.generated.h"

class UCNAbilitySet;
class UCNSoulRewardPool;

/**
 * 유닛 물리 속성 구조체
 * 유닛별 질량, 마찰, 반발, 발사 파워를 정의
 * 캡슐 크기는 BP에서 시각적으로 설정
 */
USTRUCT(BlueprintType)
struct FCNUnitPhysicsConfig
{
	GENERATED_BODY()

	/**
	 * 무게 (kg) — 부딪혔을 때 얼마나 버티는지
	 * 1 = 깃털 (부딪히면 크게 날아감), 10 = 보통, 50+ = 바위 (거의 안 밀림) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "0.1"))
	float Mass = 10.0f;

	/**
	 * 빙판 미끄러움 — 발사 후 얼마나 빨리 멈추는지
	 * 0.5 = 매우 미끄러움 (오래 멀리 감), 2 = 보통, 5 = 뻑뻑함 (금방 멈춤) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float LinearDamping = 2.0f;

	/**
	 * 튕김 정도 — 벽이나 유닛에 부딪혔을 때 얼마나 튕기는지
	 * 0 = 찰흙 (안 튕김), 0.5 = 반쯤 튕김, 1.0 = 고무공 (완벽하게 튕김) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Restitution = 0.8f;

	/**
	 * 표면 끈적임 — 다른 물체와 닿았을 때 속도가 줄어드는 정도
	 * 0 = 매끈 (스치면서 지나감), 0.5 = 끈적 (닿으면 확 느려짐), 1.0 = 접착 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Friction = 0.1f;

	/**
	 * 최대 이동 거리 (cm) — 최대 드래그 시 유닛이 날아갈 수 있는 최대 거리
	 * 500 = 짧은 사거리 (근접형), 1000 = 보통, 2000+ = 장거리 돌진형 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "100.0"))
	float MaxTravelDistance = 1000.0f;

	/**
	 * 정지 판정 속도 (cm/s) — 이 속도 이하면 멈춘 것으로 판정
	 * 10 = 빨리 멈춤 판정 (가벼운 유닛), 30 = 보통, 50+ = 느리게 밀고 감 (무거운 유닛) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "1.0"))
	float StopSpeedThreshold = 30.0f;

	/**
	 * 충돌 쿨다운 (초) — 같은 대상과 재충돌을 무시하는 시간
	 * 0.05 = 빠른 연타 허용, 0.1 = 보통, 0.3 = 느린 연타 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Physics", meta = (ClampMin = "0.01"))
	float CollisionCooldownTime = 0.1f;
};

/**
 * 유닛 정의 데이터 에셋
 * GDD 유닛 테이블의 1행 = 1 에셋
 * 비주얼(메시/캡슐 크기)은 ACNUnit BP 서브클래스에서 설정
 */
UCLASS(BlueprintType)
class CN_API UCNUnitDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** PrimaryAssetType 상수 (에셋 매니저 식별용) */
	static const FPrimaryAssetType CNUnitAssetType;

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

	/** 소울 보상 풀 (10개 수집 시 3장 카드 제시) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	TObjectPtr<UCNSoulRewardPool> SoulRewardPool;

	/*--------------------------------------------
		Configuration - Tags
	--------------------------------------------*/

	/** 유닛 고유 태그 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FGameplayTagContainer UnitTags;

	/*--------------------------------------------
		Configuration - Physics
	--------------------------------------------*/

	/** 유닛 물리 속성 (질량, 마찰, 반발, 파워) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config")
	FCNUnitPhysicsConfig PhysicsConfig;
};