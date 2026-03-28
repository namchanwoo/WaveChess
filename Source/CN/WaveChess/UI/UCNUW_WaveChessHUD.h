// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UCNUW_WaveChessHUD.generated.h"

class UCNUW_TurnFlow;
class UCNTurnManager;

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

	/** TurnManager 바인딩 → 서브 위젯에 전파 */
	UFUNCTION(BlueprintCallable, Category = "CN|UI")
	void BindToTurnManager(UCNTurnManager* InTurnManager);

private:
	/*--------------------------------------------
		BindWidget — BP에서 배치
	--------------------------------------------*/

	/** 턴 플로우 서브 위젯 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCNUW_TurnFlow> WBP_TurnFlow;
};