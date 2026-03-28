// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "UCNUnitAnimInstance.generated.h"

class ACNUnit;

/**
 * Wave Chess 유닛 공통 AnimInstance
 * 유닛의 bIsMoving 플래그를 읽어 AnimBP에서 Idle/Walk 상태 전환에 사용
 */
UCLASS()
class CN_API UCNUnitAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin UAnimInstance Interface
	/** 초기화 — 소유 유닛 캐시 */
	virtual void NativeInitializeAnimation() override;

	/** 매 프레임 갱신 — 유닛 상태 동기화 */
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	//~ End UAnimInstance Interface

	/*--------------------------------------------
		Animation Properties — AnimBP에서 읽기
	--------------------------------------------*/

	/** 현재 이동 중 여부 (유닛의 bIsMoving과 동기화) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Animation")
	bool bIsMoving = false;

	/** 바라보는 방향 (0=Up, 1=Down, 2=Left, 3=Right) */
	UPROPERTY(BlueprintReadOnly, Category = "CN|Animation")
	int32 FacingDirection = 0;

private:
	/*--------------------------------------------
		Cached References
	--------------------------------------------*/

	/** 소유 유닛 */
	UPROPERTY()
	TWeakObjectPtr<ACNUnit> OwnerUnit;
};