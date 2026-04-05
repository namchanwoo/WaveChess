// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "UCNGameplayEffect_ActionGaugeCharge.generated.h"

/**
 * ActionGauge 충전 Periodic GE
 * Infinite + Period 0.05s (20Hz), ActionGauge += Speed * 0.05 per tick
 * OngoingTagRequirements: Dead/ActionReady 시 자동 억제
 */
UCLASS()
class CN_API UCNGameplayEffect_ActionGaugeCharge : public UGameplayEffect
{
	GENERATED_BODY()

public:
	/** 기본 생성자 — Infinite + Periodic + AttributeBased(Speed) 모디파이어 + 태그 요구사항 설정 */
	UCNGameplayEffect_ActionGaugeCharge(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};