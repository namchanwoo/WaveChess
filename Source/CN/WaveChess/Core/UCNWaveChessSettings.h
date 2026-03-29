// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UCNWaveChessSettings.generated.h"

class ACNPongActor;

/**
 * Wave Chess 프로젝트 설정 — Project Settings > Game > Wave Chess
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Wave Chess"))
class CN_API UCNWaveChessSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 싱글턴 접근 */
	static const UCNWaveChessSettings* Get();

	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 퐁 구체 블루프린트 클래스 */
	UPROPERTY(EditDefaultsOnly, Config, Category = "Pong", meta = (DisplayName = "Pong Actor Class"))
	TSoftClassPtr<ACNPongActor> PongActorClass;
};