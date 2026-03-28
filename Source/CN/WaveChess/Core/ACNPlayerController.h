// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WaveChess/Board/CNBoardTypes.h"
#include "ACNPlayerController.generated.h"

class UCNWaveChessSubsystem;
class ACNBoard;
class UInputAction;
class UInputMappingContext;
/**
 * Wave Chess 전용 PlayerController
 * 마우스 입력을 보드 좌표로 변환하여 Subsystem에 브로드캐스트하는 얇은 입력 포워더
 * 게임 로직은 TurnManager/GA에서 처리
 */
UCLASS()
class CN_API ACNPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNPlayerController();

	/*--------------------------------------------
		Override Functions
	--------------------------------------------*/

	//~ Begin APlayerController Interface
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	//~ End APlayerController Interface

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 마우스 왼쪽 클릭 → 보드 좌표 브로드캐스트 */
	void OnLeftClickTriggered();

	/** 매 틱 호버 갱신 → 브로드캐스트 */
	void UpdateHover();

	/** 마우스 커서 아래 보드 좌표 계산 (레이트레이스) */
	bool GetBoardCoordUnderCursor(FCNGridCoord& OutCoord) const;

	/** Subsystem 캐시 반환 */
	UCNWaveChessSubsystem* GetWaveChessSubsystem() const;

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/
 
	/** 클릭 입력 액션 (에디터에서 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Input")
	TObjectPtr<UInputAction> IA_Click;

	/** 클릭 입력 매핑 컨텍스트 (에디터에서 할당) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CN|Input")
	TObjectPtr<UInputMappingContext> IMC_Click;

private:
	/*--------------------------------------------
		Runtime State
	--------------------------------------------*/

	/** 마지막 호버 좌표 (변경 감지용) */
	FCNGridCoord LastHoveredCoord = FCNGridCoord(-1, -1);

	/** 현재 유효한 호버 상태인지 */
	bool bIsHovering = false;
};
