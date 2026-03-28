// Copyright CN Project. All Rights Reserved.

#include "WaveChess/UI/UCNUW_TurnFlow.h"

#include "Components/TextBlock.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "WaveChess/Unit/ACNUnit.h"

/*--------------------------------------------
	Public API
--------------------------------------------*/

void UCNUW_TurnFlow::BindToTurnManager(UCNTurnManager* InTurnManager)
{
	if (CachedTurnManager)
	{
		CachedTurnManager->OnPhaseChanged.RemoveDynamic(this, &UCNUW_TurnFlow::OnPhaseChanged);
		CachedTurnManager->OnInputStepChanged.RemoveDynamic(this, &UCNUW_TurnFlow::OnInputStepChanged);
		CachedTurnManager->OnTurnStarted.RemoveDynamic(this, &UCNUW_TurnFlow::OnTurnStarted);
		CachedTurnManager->OnMatchEnded.RemoveDynamic(this, &UCNUW_TurnFlow::OnMatchEnded);
		CachedTurnManager->OnUnitSelectedForTurn.RemoveDynamic(this, &UCNUW_TurnFlow::OnUnitSelected);
	}

	CachedTurnManager = InTurnManager;

	if (InTurnManager)
	{
		InTurnManager->OnPhaseChanged.AddDynamic(this, &UCNUW_TurnFlow::OnPhaseChanged);
		InTurnManager->OnInputStepChanged.AddDynamic(this, &UCNUW_TurnFlow::OnInputStepChanged);
		InTurnManager->OnTurnStarted.AddDynamic(this, &UCNUW_TurnFlow::OnTurnStarted);
		InTurnManager->OnMatchEnded.AddDynamic(this, &UCNUW_TurnFlow::OnMatchEnded);
		InTurnManager->OnUnitSelectedForTurn.AddDynamic(this, &UCNUW_TurnFlow::OnUnitSelected);
	}

	RefreshAll();
}

/*--------------------------------------------
	UUserWidget Lifecycle
--------------------------------------------*/

void UCNUW_TurnFlow::NativeDestruct()
{
	BindToTurnManager(nullptr);
	Super::NativeDestruct();
}

/*--------------------------------------------
	Delegate Callbacks
--------------------------------------------*/

void UCNUW_TurnFlow::OnPhaseChanged(ECNTurnPhase OldPhase, ECNTurnPhase NewPhase) { RefreshAll(); }
void UCNUW_TurnFlow::OnInputStepChanged(ECNInputStep NewStep) { RefreshAll(); }
void UCNUW_TurnFlow::OnTurnStarted(FGameplayTag Faction, int32 TurnNumber) { RefreshAll(); }
void UCNUW_TurnFlow::OnMatchEnded(ECNMatchResult Result) { RefreshAll(); }

void UCNUW_TurnFlow::OnUnitSelected(ACNUnit* Unit)
{
	if (Txt_SelectedUnit)
	{
		Txt_SelectedUnit->SetText(Unit
			? FText::FromString(FString::Printf(TEXT("Unit: %s"), *Unit->GetName()))
			: FText::GetEmpty());
	}
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void UCNUW_TurnFlow::RefreshAll()
{
	if (!CachedTurnManager)
	{
		if (Txt_TurnInfo) Txt_TurnInfo->SetText(FText::FromString(TEXT("[No TurnManager]")));
		return;
	}

	const FCNTurnState& State = CachedTurnManager->GetTurnState();

	// 매치 미시작
	if (State.CurrentPhase == ECNTurnPhase::None)
	{
		if (Txt_TurnInfo) Txt_TurnInfo->SetText(FText::FromString(TEXT("[Match Not Started]")));
		if (Txt_Phase) Txt_Phase->SetText(FText::GetEmpty());
		if (Txt_InputStep) Txt_InputStep->SetText(FText::GetEmpty());
		if (Txt_SelectedUnit) Txt_SelectedUnit->SetText(FText::GetEmpty());
		return;
	}

	// 매치 종료
	if (State.CurrentPhase == ECNTurnPhase::MatchOver)
	{
		if (Txt_TurnInfo)
		{
			Txt_TurnInfo->SetText(FText::FromString(TEXT("=== MATCH OVER ===")));
			Txt_TurnInfo->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 0.2f)));
		}
		if (Txt_Phase) Txt_Phase->SetText(FText::GetEmpty());
		if (Txt_InputStep) Txt_InputStep->SetText(FText::GetEmpty());
		return;
	}

	// 턴 + 진영
	const bool bIsAlly = CachedTurnManager->IsAllyTurn();
	if (Txt_TurnInfo)
	{
		Txt_TurnInfo->SetText(FText::FromString(FString::Printf(
			TEXT("Turn %d  [ %s ]"), State.TurnNumber, bIsAlly ? TEXT("ALLY") : TEXT("ENEMY"))));
		Txt_TurnInfo->SetColorAndOpacity(FSlateColor(
			bIsAlly ? FLinearColor(0.2f, 0.8f, 1.f) : FLinearColor(1.f, 0.3f, 0.3f)));
	}

	// 페이즈
	if (Txt_Phase)
	{
		switch (State.CurrentPhase)
		{
		case ECNTurnPhase::MovePhase:
			Txt_Phase->SetText(FText::FromString(TEXT("MOVE PHASE")));
			Txt_Phase->SetColorAndOpacity(FSlateColor(FLinearColor(0.3f, 1.f, 0.3f)));
			break;
		case ECNTurnPhase::WavePhase:
			Txt_Phase->SetText(FText::FromString(TEXT("WAVE PHASE")));
			Txt_Phase->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.6f, 0.2f)));
			break;
		default:
			Txt_Phase->SetText(FText::GetEmpty());
			break;
		}
	}

	// 입력 단계
	if (Txt_InputStep)
	{
		FString StepStr;
		FLinearColor StepColor = FLinearColor::White;
		switch (State.CurrentInputStep)
		{
		case ECNInputStep::SelectUnit:
			StepStr = TEXT(">> Select a Unit");
			StepColor = FLinearColor(1.f, 1.f, 0.3f);
			break;
		case ECNInputStep::SelectMoveTarget:
			StepStr = TEXT(">> Select Move Target");
			StepColor = FLinearColor(0.3f, 1.f, 0.3f);
			break;
		case ECNInputStep::SelectFacing:
			StepStr = TEXT(">> Select Facing Direction");
			StepColor = FLinearColor(0.2f, 1.f, 0.6f);
			break;
		case ECNInputStep::WaveAim:
			StepStr = TEXT(">> Aim Wave");
			StepColor = FLinearColor(1.f, 0.6f, 0.2f);
			break;
		case ECNInputStep::None:
			StepStr = TEXT("(processing...)");
			StepColor = FLinearColor(0.5f, 0.5f, 0.5f);
			break;
		}
		Txt_InputStep->SetText(FText::FromString(StepStr));
		Txt_InputStep->SetColorAndOpacity(FSlateColor(StepColor));
	}

	// 선택 유닛
	if (Txt_SelectedUnit)
	{
		Txt_SelectedUnit->SetText(State.SelectedUnit
			? FText::FromString(FString::Printf(TEXT("Unit: %s"), *State.SelectedUnit->GetName()))
			: FText::GetEmpty());
	}
}