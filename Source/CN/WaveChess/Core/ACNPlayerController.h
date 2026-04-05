// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ACNPlayerController.generated.h"

class UCNBattleSubsystem;
class ACNUnit;
class UInputAction;
class UInputMappingContext;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;

/** 슬링샷 상태 머신 */
UENUM(BlueprintType)
enum class ECNSlingshotState : uint8
{
	Idle    UMETA(DisplayName = "Idle"),
	Aiming  UMETA(DisplayName = "Aiming"),
};

/**
 * Wave Chess 전용 PlayerController (v3.0)
 * 슬링샷 드래그 입력 (좌클릭 Started→Triggered→Completed) + 궤적 미리보기
 * 게임 로직은 ACNUnit::LaunchSlingshot에 위임
 */
UCLASS()
class CN_API ACNPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNPlayerController();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin APlayerController Interface
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	//~ End APlayerController Interface

private:
	/*--------------------------------------------
		Internal Logic - Slingshot Input
	--------------------------------------------*/

	/** 좌클릭 Started — 유닛 히트 테스트 → Aiming 진입 */
	void OnSlingshotStarted();

	/** 좌클릭 Completed — 방향/파워 계산 → 발사 */
	void OnSlingshotReleased();

	/** 우클릭 — Aiming 취소 */
	void OnSlingshotCanceled();

	/** Aiming 상태 초기화 → Idle */
	void ResetSlingshotState();

	/*--------------------------------------------
		Internal Logic - Projection
	--------------------------------------------*/

	/** 마우스 스크린 좌표 → XY 평면 월드 좌표 변환 (Z = TargetZ) */
	bool ProjectMouseToXYPlane(FVector& OutWorldPos, float TargetZ = 0.0f) const;

	/*--------------------------------------------
		Internal Logic - Trajectory Preview
	--------------------------------------------*/

	/** 슬링샷 궤적 미리보기 업데이트 (Aiming 중 매 프레임) */
	void UpdateTrajectoryPreview(const FVector& MouseWorldPos);

	/** 궤적 미리보기 제거 */
	void ClearTrajectoryPreview();

	/*--------------------------------------------
		Internal Logic - Slingshot Visual
	--------------------------------------------*/

	/** MPC 파라미터 업데이트 (PowerAlpha, IsAiming) */
	void UpdateSlingshotMPC(float PowerAlpha, bool bIsAiming);

	/** 드래그 거리 → [0,1] 파워 비율 변환 */
	float CalculatePowerAlpha(float DragDistance) const;

protected:
	/*--------------------------------------------
		Configuration - Input
	--------------------------------------------*/

	/** 슬링샷 드래그 입력 액션 (좌클릭) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> IA_SlingshotDrag;

	/** 슬링샷 취소 입력 액션 (우클릭) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> IA_SlingshotCancel;

	/** 입력 매핑 컨텍스트 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Input")
	TObjectPtr<UInputMappingContext> IMC_Slingshot;

	/*--------------------------------------------
		Configuration - Slingshot
	--------------------------------------------*/

	/** 최소 드래그 거리 (이하면 발사 취소, cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Slingshot", meta = (ClampMin = "1.0"))
	float MinDragDistance = 100.0f;

	/** 최대 드래그 거리 (이상이면 클램프, cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Slingshot", meta = (ClampMin = "100.0"))
	float MaxDragDistance = 500.0f;

	/*--------------------------------------------
		Configuration - Trajectory Preview
	--------------------------------------------*/

	/** 궤적 미리보기 최대 바운스 횟수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Trajectory", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MaxPreviewBounces = 3;

	/** 궤적 미리보기 색상 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Trajectory")
	FColor TrajectoryColor = FColor(255, 200, 50, 255);

	/** 궤적 미리보기 두께 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|Trajectory", meta = (ClampMin = "0.5"))
	float TrajectoryThickness = 3.0f;

	/*--------------------------------------------
		Configuration - Slingshot Visual
	--------------------------------------------*/

	/** 슬링샷 머티리얼 파라미터 컬렉션 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Config|SlingshotVisual")
	TObjectPtr<UMaterialParameterCollection> MPC_Slingshot;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 현재 슬링샷 상태 */
	ECNSlingshotState SlingshotState = ECNSlingshotState::Idle;

	/** 에이밍 중인 유닛 */
	UPROPERTY()
	TObjectPtr<ACNUnit> SelectedUnit;

	/** 드래그 시작 월드 위치 (유닛 위치) */
	FVector DragStartWorldPos = FVector::ZeroVector;

	/** MPC 인스턴스 캐시 */
	UPROPERTY()
	TObjectPtr<UMaterialParameterCollectionInstance> CachedMPCInst;
};