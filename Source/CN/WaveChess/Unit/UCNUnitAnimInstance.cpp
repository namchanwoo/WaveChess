// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/UCNUnitAnimInstance.h"

#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/CNUnitTypes.h"

/*--------------------------------------------
	UAnimInstance Lifecycle
--------------------------------------------*/

void UCNUnitAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwnerUnit = Cast<ACNUnit>(TryGetPawnOwner());
}

void UCNUnitAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnerUnit.IsValid())
	{
		OwnerUnit = Cast<ACNUnit>(TryGetPawnOwner());
		if (!OwnerUnit.IsValid())
		{
			return;
		}
	}

	// 유닛의 이동 플래그와 동기화
	bIsMoving = OwnerUnit->IsMoving();

	// 방향 동기화
	FacingDirection = static_cast<int32>(OwnerUnit->GetFacingDir());
}