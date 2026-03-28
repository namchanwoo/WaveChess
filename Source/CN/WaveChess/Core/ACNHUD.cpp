// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNHUD.h"

#include "WaveChess/UI/UCNUW_WaveChessHUD.h"
#include "WaveChess/Core/UCNWaveChessSubsystem.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNHUD, Log, All);

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void ACNHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!HUDWidgetClass)
	{
		GLS_LOG(LogCNHUD, Warning, TEXT("[ACNHUD] HUDWidgetClass 미설정 — 위젯 생성 생략"));
		return;
	}

	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	HUDWidget = CreateWidget<UCNUW_WaveChessHUD>(PC, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport(0);

		if (UWorld* World = GetWorld())
		{
			if (UCNWaveChessSubsystem* Subsystem = World->GetSubsystem<UCNWaveChessSubsystem>())
			{
				HUDWidget->BindToTurnManager(Subsystem->GetTurnManager());
			}
		}
	}
}