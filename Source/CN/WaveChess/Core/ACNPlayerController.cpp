// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/ACNPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "WaveChess/Core/UCNWaveChessSubsystem.h"
#include "WaveChess/Board/ACNBoard.h"

ACNPlayerController::ACNPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
}

/*--------------------------------------------
	Override Functions
--------------------------------------------*/

void ACNPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IA_Click || !IMC_Click)
	{
		return;
	}

	// Enhanced Input Subsystem에 매핑 컨텍스트 등록
	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		InputSubsystem->AddMappingContext(IMC_Click, 1);
	}

	// Enhanced Input 바인딩
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(IA_Click, ETriggerEvent::Started, this, &ACNPlayerController::OnLeftClickTriggered);
	}
}

void ACNPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
}

void ACNPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateHover();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void ACNPlayerController::OnLeftClickTriggered()
{
	FCNGridCoord Coord;
	if (GetBoardCoordUnderCursor(Coord))
	{
		if (UCNWaveChessSubsystem* Subsystem = GetWaveChessSubsystem())
		{
			Subsystem->OnBoardCellClicked.Broadcast(Coord);
		}
	}
}

void ACNPlayerController::UpdateHover()
{
	FCNGridCoord CurrentCoord;
	const bool bHitBoard = GetBoardCoordUnderCursor(CurrentCoord);

	UCNWaveChessSubsystem* Subsystem = GetWaveChessSubsystem();
	if (!Subsystem)
	{
		return;
	}

	if (bHitBoard)
	{
		if (!bIsHovering || CurrentCoord != LastHoveredCoord)
		{
			// 이전 셀 이탈
			if (bIsHovering)
			{
				Subsystem->OnBoardCellUnhovered.Broadcast(LastHoveredCoord);
			}
			// 새 셀 진입
			Subsystem->OnBoardCellHovered.Broadcast(CurrentCoord);

			LastHoveredCoord = CurrentCoord;
			bIsHovering = true;
		}
	}
	else
	{
		// 보드 밖으로 나감
		if (bIsHovering)
		{
			Subsystem->OnBoardCellUnhovered.Broadcast(LastHoveredCoord);
			LastHoveredCoord = FCNGridCoord(-1, -1);
			bIsHovering = false;
		}
	}
}

bool ACNPlayerController::GetBoardCoordUnderCursor(FCNGridCoord& OutCoord) const
{
	FHitResult HitResult;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, HitResult))
	{
		return false;
	}

	UCNWaveChessSubsystem* Subsystem = GetWaveChessSubsystem();
	if (!Subsystem)
	{
		return false;
	}

	ACNBoard* Board = Subsystem->GetBoard();
	if (!Board)
	{
		return false;
	}

	OutCoord = Board->WorldToGrid(HitResult.ImpactPoint);
	return Board->IsValidCoord(OutCoord);
}

UCNWaveChessSubsystem* ACNPlayerController::GetWaveChessSubsystem() const
{
	UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UCNWaveChessSubsystem>() : nullptr;
}