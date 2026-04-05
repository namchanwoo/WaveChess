// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_CombatSystemHUD.h"

#include "WaveChess/UI/UCNUW_CardSelection.h"

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_CombatSystemHUD::ShowCardSelection(ACNUnit* Unit, const TArray<FCNSoulReward>& Rewards)
{
	if (!CardSelection)
	{
		return;
	}

	// CardSelection 선택 완료 → CombatSystemHUD 재브로드캐스트
	CardSelection->OnRewardSelectionComplete.RemoveAll(this);
	CardSelection->OnRewardSelectionComplete.AddDynamic(this, &UCNUW_CombatSystemHUD::OnCardSelected);

	CardSelection->SetVisibility(ESlateVisibility::Visible);
	CardSelection->ShowRewards(Unit, Rewards);
}

void UCNUW_CombatSystemHUD::OnCardSelected(ACNUnit* Unit, const FCNSoulReward& SelectedReward)
{
	OnCardSelectionComplete.Broadcast(Unit, SelectedReward);
}

void UCNUW_CombatSystemHUD::HideCardSelection()
{
	if (CardSelection)
	{
		CardSelection->SetVisibility(ESlateVisibility::Collapsed);
	}
}