// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_WaveChessHUD.h"

#include "WaveChess/UI/UCNUW_TurnFlow.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "WaveChess/Wave/ACNPongActor.h"
#include "Components/TextBlock.h"

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_WaveChessHUD::BindToTurnManager(UCNTurnManager* InTurnManager)
{
	if (WBP_TurnFlow)
	{
		WBP_TurnFlow->BindToTurnManager(InTurnManager);
	}
}

void UCNUW_WaveChessHUD::BindToPongActor(ACNPongActor* InPongActor)
{
	CachedPongActor = InPongActor;
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNUW_WaveChessHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (Text_PongSpeed && CachedPongActor)
	{
		const float Speed = CachedPongActor->GetCurrentSpeed();
		Text_PongSpeed->SetText(FText::FromString(FString::Printf(TEXT("Speed: %.0f"), Speed)));
	}
}