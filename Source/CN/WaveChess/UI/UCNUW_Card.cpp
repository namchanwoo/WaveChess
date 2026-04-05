// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_Card.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void UCNUW_Card::NativeConstruct()
{
	Super::NativeConstruct();

	if (CardButton)
	{
		CardButton->OnClicked.AddDynamic(this, &UCNUW_Card::OnCardButtonClicked);
		CardButton->OnHovered.AddDynamic(this, &UCNUW_Card::OnCardButtonHovered);
		CardButton->OnUnhovered.AddDynamic(this, &UCNUW_Card::OnCardButtonUnhovered);
	}
}

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_Card::InitFromReward(const FCNSoulReward& InReward)
{
	CachedReward = InReward;

	if (Text_Name)
	{
		Text_Name->SetText(InReward.RewardName);
	}

	if (Text_Description)
	{
		Text_Description->SetText(InReward.RewardDescription);
	}

	if (Icon_Card && !InReward.RewardIcon.IsNull())
	{
		UTexture2D* IconTexture = InReward.RewardIcon.LoadSynchronous();
		if (IconTexture)
		{
			Icon_Card->SetBrushFromTexture(IconTexture);
		}
	}
}

/*--------------------------------------------
	Event Handlers
--------------------------------------------*/

void UCNUW_Card::OnCardButtonClicked()
{
	OnCardClicked.Broadcast(this);
}

void UCNUW_Card::OnCardButtonHovered()
{
	BP_OnHoverStateChanged(true);
}

void UCNUW_Card::OnCardButtonUnhovered()
{
	BP_OnHoverStateChanged(false);
}
