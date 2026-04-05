// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "UCNGameplayEffect_Damage.generated.h"

/**
 * 데미지 GameplayEffect — Instant, SetByCaller(CN.Data.Damage) → IncomingDamage
 * ApplyDamageToTarget에서 SetByCallerMagnitude로 데미지 수치를 주입
 */
UCLASS()
class CN_API UCNGameplayEffect_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — Instant + IncomingDamage SetByCaller 모디파이어 설정 */
	UCNGameplayEffect_Damage(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};