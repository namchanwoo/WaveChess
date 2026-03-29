// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACNPongActor.generated.h"

class ACNBoard;
class ACNUnit;

/**
 * 퐁 스타일 구체 — 게임 시작 시 보드 중앙에 스폰
 * 실시간으로 벽/유닛 메시 콜리전 기반 반사하며 일정 속도로 영구 이동
 */
UCLASS()
class CN_API ACNPongActor : public AActor
{
	GENERATED_BODY()

public:
	ACNPongActor();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	virtual void Tick(float DeltaTime) override;

	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 이동 시작 — 보드 중앙에서 랜덤 방향으로 발사 */
	void StartMoving(ACNBoard* InBoard);

	/** 이동 중 여부 */
	FORCEINLINE bool IsActive() const { return bActive; }

	/** 현재 속도 반환 */
	FORCEINLINE float GetCurrentSpeed() const { return CurrentSpeed; }

private:
	/*--------------------------------------------
		Internal Logic - 이동
	--------------------------------------------*/

	/** 한 프레임의 이동 처리 (다중 반사 대응) */
	void ProcessMovement(float DeltaTime);

	/** LineTrace 벽 교차 (PongTrace 채널, 가장 가까운 히트 반환) */
	bool RaycastWalls(FVector2D Origin, FVector2D Dir, float& OutT, FVector2D& OutNormal) const;

	/** LineTrace 유닛 교차 (유닛 메시 콜리전 기반, 가장 가까운 히트 반환) */
	ACNUnit* FindFirstUnitHit(FVector2D Origin, FVector2D Dir, float MaxT, float& OutT, FVector2D& OutNormal) const;

	/** 반사 후 축 정렬 방지 — 최소 각도 강제 */
	void EnforceMinBounceAngle(FVector2D& Dir) const;

	/** 현재 속도 기반 굴절 배율 (MinSpeed=1.0, MaxSpeed=MaxSpeedDeflectionFactor) */
	float GetSpeedDeflectionMultiplier() const;

	/*--------------------------------------------
		Internal Logic - 좌표 변환
	--------------------------------------------*/

	/** 보드 로컬 2D → 월드 3D */
	FVector Local2DToWorld(FVector2D LocalPos) const;

	/** 보드 중앙 로컬 2D 좌표 */
	FVector2D GetBoardCenter() const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 구체 메시 (BP에서 메시/스케일/높이 설정) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> SphereMesh;

	/** 최소 속도 (cm/s, 이 이하로 감소하지 않음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Speed", meta = (ClampMin = "10.0"))
	float MinSpeed = 150.0f;

	/** 최대 속도 (cm/s) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Speed", meta = (ClampMin = "10.0"))
	float MaxSpeed = 500.0f;

	/** 반사 시 속도 증가량 (cm/s, 벽+유닛 모두) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Speed", meta = (ClampMin = "0.0"))
	float SpeedBoostPerBounce = 30.0f;

	/** 이동 중 속도 감소율 (cm/s²) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Speed", meta = (ClampMin = "0.0"))
	float SpeedDecayRate = 20.0f;

	/** 벽 반사 강도 (1.0 = 정반사, >1.0 = 더 쎄게, <1.0 = 약하게) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Deflection", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float WallReflectFactor = 1.0f;

	/** 유닛 반사 강도 (1.0 = 정반사, >1.0 = 더 쎄게, <1.0 = 약하게) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Deflection", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float UnitReflectFactor = 1.0f;

	/** 최대 속도 시 굴절 배율 (최소속도=1.0배, 최대속도=이 값, 벽+유닛 모두) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Deflection", meta = (ClampMin = "1.0", ClampMax = "3.0"))
	float MaxSpeedDeflectionFactor = 1.5f;

	/** 반사 후 최소 방향 성분 (축 정렬 왕복 방지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CN|Config|Deflection", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float MinBounceComponent = 0.2f;

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 소속 보드 */
	UPROPERTY()
	TObjectPtr<ACNBoard> CachedBoard;

	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 활성 상태 (이동 중) */
	bool bActive = false;

	/** 현재 속도 (런타임) */
	float CurrentSpeed = 0.0f;

	/** 현재 위치 (보드 로컬 2D) */
	FVector2D Position2D;

	/** 이동 방향 (정규화) */
	FVector2D Direction2D;

	/** 마지막 히트 유닛 (동일 유닛 재히트 방지) */
	TWeakObjectPtr<ACNUnit> LastHitUnit;
};