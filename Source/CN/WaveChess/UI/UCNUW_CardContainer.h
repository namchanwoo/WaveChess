// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WaveChess/GAS/CNSoulRewardTypes.h"
#include "UCNUW_CardContainer.generated.h"

class ACNUnit;
class UCNUW_Card;
class UPanelWidget;

/**
 * 하단 카드 컨테이너 — HUD 하단에 위치
 * 소울 보상 카드 + 초기 보유 카드를 보관, 드래그앤드롭으로 사용
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_CardContainer : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 카드 추가 (보상 선택 후 또는 초기 보유) */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void AddCard(ACNUnit* OwnerUnit, const FCNSoulReward& CardData);

	/** 유닛 사망 시 해당 유닛의 카드 정리 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void RemoveCardsForUnit(ACNUnit* Unit);

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 카드 슬롯 컨테이너 (HorizontalBox — BP에서 배치) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CardSlotContainer;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 카드 위젯 BP 클래스 */
	UPROPERTY(EditDefaultsOnly, Category = "CN|Config")
	TSubclassOf<UCNUW_Card> CardWidgetClass;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 유닛 → 카드 위젯 매핑 (유닛 사망 시 정리용) */
	TMultiMap<TWeakObjectPtr<ACNUnit>, TObjectPtr<UCNUW_Card>> UnitCardMap;
};
