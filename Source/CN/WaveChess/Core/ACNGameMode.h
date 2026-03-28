// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ACNGameMode.generated.h"

/**
 * Wave Chess 기본 GameMode
 * DefaultPawnClass를 ACNCameraPawn으로 설정
 */
UCLASS()
class CN_API ACNGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** 기본 생성자 - DefaultPawnClass 설정 */
	ACNGameMode();
};