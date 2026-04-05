// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_CardContainer.h"

#include "Components/PanelWidget.h"
#include "WaveChess/UI/UCNUW_Card.h"
#include "WaveChess/Unit/ACNUnit.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNCardContainer, Log, All);

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_CardContainer::AddCard(ACNUnit* OwnerUnit, const FCNSoulReward& CardData)
{
	if (!CardWidgetClass || !CardSlotContainer)
	{
		UE_LOG(LogCNCardContainer, Error, TEXT("[CardContainer] AddCard 실패 — CardWidgetClass 또는 CardSlotContainer nullptr"));
		return;
	}

	UCNUW_Card* NewCard = CreateWidget<UCNUW_Card>(GetOwningPlayer(), CardWidgetClass);
	if (!NewCard)
	{
		return;
	}

	NewCard->InitFromReward(CardData);
	CardSlotContainer->AddChild(NewCard);

	if (OwnerUnit)
	{
		UnitCardMap.Add(OwnerUnit, NewCard);
	}
}

void UCNUW_CardContainer::RemoveCardsForUnit(ACNUnit* Unit)
{
	if (!Unit)
	{
		return;
	}

	TArray<TObjectPtr<UCNUW_Card>> CardsToRemove;
	UnitCardMap.MultiFind(Unit, CardsToRemove);

	for (UCNUW_Card* Card : CardsToRemove)
	{
		if (Card)
		{
			Card->RemoveFromParent();
		}
	}

	UnitCardMap.Remove(Unit);
}
