// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_WaveChessHUD.h"

#include "WaveChess/UI/UCNUW_TurnFlow.h"
#include "WaveChess/Turn/UCNTurnManager.h"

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