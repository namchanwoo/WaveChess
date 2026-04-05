// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNHUD.h"

#include "WaveChess/UI/UCNUW_CombatSystemHUD.h"
#include "WaveChess/UI/UCNUW_CardContainer.h"
#include "WaveChess/Core/UCNBattleSubsystem.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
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

	HUDWidget = CreateWidget<UCNUW_CombatSystemHUD>(PC, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport(0);
		HUDWidget->OnCardSelectionComplete.AddDynamic(this, &ACNHUD::OnCardSelectionComplete);
	}
}

/*--------------------------------------------
	Soul Reward Card Selection
--------------------------------------------*/

void ACNHUD::ShowCardSelection(ACNUnit* Unit, const TArray<FCNSoulReward>& Rewards)
{
	if (!HUDWidget)
	{
		UE_LOG(LogCNHUD, Error, TEXT("[ACNHUD] HUDWidget nullptr — 카드 선택 표시 불가"));
		return;
	}

	// CombatSystemHUD 내부 CardSelection을 표시
	HUDWidget->ShowCardSelection(Unit, Rewards);

	// 입력 모드를 UI 전용으로 전환 (슬링샷 입력 완전 차단)
	if (APlayerController* PC = GetOwningPlayerController())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
	}
}

void ACNHUD::OnCardSelectionComplete(ACNUnit* Unit, const FCNSoulReward& SelectedReward)
{
	// CombatSystemHUD 내부 CardSelection 숨김
	if (HUDWidget)
	{
		HUDWidget->HideCardSelection();
	}

	// BattleSubsystem에 보상 적용 + 게임 재개 위임
	if (UCNBattleSubsystem* BattleSub = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		BattleSub->OnRewardSelectionComplete(Unit, SelectedReward);
	}

	// 하단 카드 컨테이너에 추가 (bShowInCardContainer인 보상만)
	if (SelectedReward.bShowInCardContainer && HUDWidget)
	{
		if (UCNUW_CardContainer* Container = HUDWidget->GetCardContainer())
		{
			Container->AddCard(Unit, SelectedReward);
		}
	}

	// 입력 모드 복원 (Game + UI 모두 활성)
	if (APlayerController* PC = GetOwningPlayerController())
	{
		FInputModeGameAndUI GameAndUI;
		GameAndUI.SetHideCursorDuringCapture(false);
		PC->SetInputMode(GameAndUI);
		PC->SetShowMouseCursor(true);
	}
}