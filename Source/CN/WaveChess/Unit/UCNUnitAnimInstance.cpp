// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/UCNUnitAnimInstance.h"

#include "WaveChess/Unit/ACNUnit.h"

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

	// 슬라이딩 상태 동기화
	bIsSliding = OwnerUnit->IsSliding();
}