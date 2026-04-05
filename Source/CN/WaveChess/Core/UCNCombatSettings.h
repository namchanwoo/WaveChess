// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UCNCombatSettings.generated.h"

/**
 * Wave Chess 프로젝트 설정 — Project Settings > Game > Wave Chess
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Wave Chess"))
class CN_API UCNCombatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 싱글턴 접근 */
	static const UCNCombatSettings* Get();
};