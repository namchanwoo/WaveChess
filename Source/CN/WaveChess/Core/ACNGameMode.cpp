// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNGameMode.h"
#include "WaveChess/Core/ACNCameraPawn.h"
#include "WaveChess/Core/ACNPlayerController.h"
#include "WaveChess/Core/ACNHUD.h"

ACNGameMode::ACNGameMode()
{
	DefaultPawnClass = ACNCameraPawn::StaticClass();
	PlayerControllerClass = ACNPlayerController::StaticClass();
	HUDClass = ACNHUD::StaticClass();
}