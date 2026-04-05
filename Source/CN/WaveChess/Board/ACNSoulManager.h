// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACNSoulManager.generated.h"

class UBoxComponent;
class ACNSoul;
class ACNUnit;

/**
 * 소울 스폰 매니저 — 레벨에 배치
 * BoxComponent 영역 내 랜덤 스폰, 최소 거리 체크로 완전 겹침만 방지
 * OnMatchStarted 구독 → 타이머 기반 점진적 스폰
 */
UCLASS()
class CN_API ACNSoulManager : public AActor
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNSoulManager();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin AActor Interface
	/** OnMatchStarted 구독 */
	virtual void BeginPlay() override;

	/** 타이머 해제 + 활성 소울 정리 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~ End AActor Interface

	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 소울 흡수 처리 — ACNSoul의 오버랩 콜백에서 호출 */
	void OnSoulAbsorbed(ACNSoul* Soul, ACNUnit* AbsorbingUnit);

	/** 연속 스폰 시작 */
	UFUNCTION(BlueprintCallable, Category = "CN|Soul")
	void StartContinuousSpawn();

	/** 연속 스폰 중지 */
	UFUNCTION(BlueprintCallable, Category = "CN|Soul")
	void StopContinuousSpawn();

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 소울 1개 스폰 시도 (랜덤 위치 + 최소 거리 체크) */
	void TrySpawnSoul();

	/** BoxComponent 영역 내 랜덤 위치 생성 */
	FVector GetRandomSpawnPosition() const;

	/** 해당 위치가 기존 소울/정지 유닛과 너무 가까운지 확인 */
	bool IsPositionTooClose(const FVector& Position, const TArray<ACNUnit*>& Units) const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 소울 충돌/비주얼 반지름 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "5.0"))
	float SoulRadius = 25.0f;

	/** 소울 간 최소 거리 (cm) — 이보다 가까우면 스폰 안 함 (0 = 완전 겹침만 방지) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "0.0"))
	float MinSpawnDistance = 10.0f;

	/** 스폰 주기 (초) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Config", meta = (ClampMin = "0.1"))
	float SpawnInterval = 1.0f;

	/** 소울 스폰 Z 오프셋 (바닥 위 높이, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Config")
	float SpawnHeightOffset = 30.0f;

	/** 소울 액터 클래스 (BP 확장 가능) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CN|Config")
	TSubclassOf<ACNSoul> SoulClass;

private:
	/*--------------------------------------------
		Components
	--------------------------------------------*/

	/** 스폰 영역 (에디터에서 바닥 크기에 맞게 조절) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> SpawnArea;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 활성 소울 목록 */
	UPROPERTY()
	TArray<TObjectPtr<ACNSoul>> ActiveSouls;

	/** 연속 스폰 타이머 */
	FTimerHandle SpawnTimerHandle;
};