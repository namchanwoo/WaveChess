// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UCNUW_WaveChessHUD.generated.h"

class UCNUW_CardContainer;

/**
 * Wave Chess 루트 HUD 위젯
 * 모든 게임 서브 위젯의 컨테이너 — ACNHUD에서 생성
 * BP에서 서브 위젯을 배치 후 BindWidget으로 연결
 */
UCLASS(Abstract, Blueprintable)
class CN_API UCNUW_WaveChessHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 카드 컨테이너 접근 (ACNHUD에서 스킬 카드 추가 시 사용) */
	FORCEINLINE UCNUW_CardContainer* GetCardContainer() const { return CardContainer; }

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 하단 카드 컨테이너 (소울 보상 + 초기 보유 카드) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNUW_CardContainer> CardContainer;
};