// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_CardSelection.h"

#include "Components/PanelWidget.h"
#include "WaveChess/UI/UCNUW_Card.h"
#include "WaveChess/Unit/ACNUnit.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNCardSelection, Log, All);

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_CardSelection::ShowRewards(ACNUnit* InUnit, const TArray<FCNSoulReward>& Rewards)
{
	if (!InUnit || !CardWidgetClass || !CardContainer)
	{
		UE_LOG(LogCNCardSelection, Error, TEXT("[CardSelection] ShowRewards 실패 — Unit/CardWidgetClass/CardContainer nullptr"));
		return;
	}

	TargetUnit = InUnit;

	// 기존 카드 정리
	for (UCNUW_Card* Card : CardWidgets)
	{
		if (Card)
		{
			Card->RemoveFromParent();
		}
	}
	CardWidgets.Empty();

	// 카드 생성
	for (const FCNSoulReward& Reward : Rewards)
	{
		UCNUW_Card* NewCard = CreateWidget<UCNUW_Card>(GetOwningPlayer(), CardWidgetClass);
		if (!NewCard)
		{
			continue;
		}

		NewCard->InitFromReward(Reward);
		NewCard->OnCardClicked.AddDynamic(this, &UCNUW_CardSelection::OnCardSelected);
		CardContainer->AddChild(NewCard);
		CardWidgets.Add(NewCard);
	}
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNUW_CardSelection::NativeDestruct()
{
	for (UCNUW_Card* Card : CardWidgets)
	{
		if (Card)
		{
			Card->OnCardClicked.RemoveAll(this);
		}
	}
	CardWidgets.Empty();

	Super::NativeDestruct();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNUW_CardSelection::OnCardSelected(UCNUW_Card* SelectedCard)
{
	if (!SelectedCard || !TargetUnit.IsValid())
	{
		UE_LOG(LogCNCardSelection, Warning, TEXT("[CardSelection] OnCardSelected — Card 또는 TargetUnit 무효"));
		return;
	}

	const FCNSoulReward& SelectedReward = SelectedCard->GetRewardData();
	OnRewardSelectionComplete.Broadcast(TargetUnit.Get(), SelectedReward);
}
