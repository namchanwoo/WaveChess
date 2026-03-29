// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/UCNWaveChessSubsystem.h"

#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "WaveChess/Turn/UCNTurnManager.h"
#include "WaveChess/Wave/ACNPongActor.h"
#include "WaveChess/Core/UCNWaveChessSettings.h"
#include "WaveChess/Core/ACNHUD.h"
#include "WaveChess/UI/UCNUW_WaveChessHUD.h"
#include "GameFramework/PlayerController.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNWaveChess, Log, All);

/*--------------------------------------------
	Lifecycle
--------------------------------------------*/

void UCNWaveChessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// TurnManager 생성 + 초기화
	TurnManager = NewObject<UCNTurnManager>(this);
	TurnManager->Initialize(this);

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Initialize 완료 — TurnManager 생성"));
}

void UCNWaveChessSubsystem::Deinitialize()
{
	TurnManager = nullptr;

	Super::Deinitialize();
}

/*--------------------------------------------
	Board
--------------------------------------------*/

void UCNWaveChessSubsystem::SetBoard(ACNBoard* Board)
{
	CachedBoard = Board;

	// 보드 설정 시 퐁 액터 스폰 (Settings에서 BP 클래스 참조)
	if (Board && !PongActor)
	{
		UWorld* World = GetWorld();
		if (!World)
		{
			return;
		}

		const UCNWaveChessSettings* Settings = UCNWaveChessSettings::Get();
		TSubclassOf<ACNPongActor> PongClass = nullptr;

		if (Settings && !Settings->PongActorClass.IsNull())
		{
			PongClass = Settings->PongActorClass.LoadSynchronous();
		}

		// Settings에 클래스 미설정 시 C++ 기본 클래스로 폴백
		if (!PongClass)
		{
			PongClass = ACNPongActor::StaticClass();
			GLS_LOG(LogCNWaveChess, Warning, TEXT("[UCNWaveChessSubsystem] PongActorClass 미설정 — 기본 ACNPongActor 사용"));
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PongActor = World->SpawnActor<ACNPongActor>(PongClass, SpawnParams);
	}

	// HUD 바인딩 (위젯이 이미 생성된 경우)
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ACNHUD* HUD = Cast<ACNHUD>(PC->GetHUD()))
		{
			if (UCNUW_WaveChessHUD* HUDWidget = HUD->GetHUDWidget())
			{
				HUDWidget->BindToTurnManager(TurnManager);
				HUDWidget->BindToPongActor(PongActor);
			}
		}
	}
}

ACNBoard* UCNWaveChessSubsystem::GetBoard() const
{
	return CachedBoard;
}

/*--------------------------------------------
	Owned Systems
--------------------------------------------*/

UCNTurnManager* UCNWaveChessSubsystem::GetTurnManager() const
{
	return TurnManager;
}

ACNPongActor* UCNWaveChessSubsystem::GetPongActor() const
{
	return PongActor;
}

/*--------------------------------------------
	Unit Management
--------------------------------------------*/

ACNUnit* UCNWaveChessSubsystem::SpawnUnit(TSubclassOf<ACNUnit> UnitClass, const FCNGridCoord& Coord, FGameplayTag FactionTag)
{
	if (!UnitClass)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — UnitClass nullptr"));
		return nullptr;
	}

	if (!CachedBoard)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — Board 미설정, SetBoard() 먼저 호출 필요"));
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — World nullptr"));
		return nullptr;
	}

	// 스폰
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACNUnit* NewUnit = World->SpawnActor<ACNUnit>(UnitClass, SpawnParams);
	if (!NewUnit)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnActor 실패 — %s"), *UnitClass->GetName());
		return nullptr;
	}

	// 방향 자동 결정: Ally→Up, Enemy→Down
	const ECNFacingDir Facing = FactionTag.MatchesTagExact(TAG_CN_Faction_Ally) ? ECNFacingDir::Up : ECNFacingDir::Down;

	// 보드 배치
	NewUnit->PlaceOnBoard(CachedBoard, Coord, Facing);

	// GAS 초기화
	NewUnit->InitializeAbilities(FactionTag);
	
	// 목록 등록
	ActiveUnits.Add(NewUnit);

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] 유닛 스폰 — %s, 좌표 %s, 진영 %s"), *NewUnit->GetName(), *Coord.ToString(), *FactionTag.ToString());

	return NewUnit;
}

TArray<ACNUnit*> UCNWaveChessSubsystem::GetUnitsByFaction(FGameplayTag FactionTag) const
{
	TArray<ACNUnit*> Result;
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (!Unit || Unit->IsDead())
		{
			continue;
		}

		if (FactionTag.MatchesTagExact(TAG_CN_Faction_Ally) && Unit->IsAlly())
		{
			Result.Add(Unit);
		}
		else if (FactionTag.MatchesTagExact(TAG_CN_Faction_Enemy) && Unit->IsEnemy())
		{
			Result.Add(Unit);
		}
	}
	return Result;
}

const TArray<ACNUnit*>& UCNWaveChessSubsystem::GetAllUnits() const
{
	CachedRawUnits.Reset();
	CachedRawUnits.Reserve(ActiveUnits.Num());
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (Unit)
		{
			CachedRawUnits.Add(Unit);
		}
	}
	return CachedRawUnits;
}

void UCNWaveChessSubsystem::RemoveDeadUnits()
{
	for (int32 i = ActiveUnits.Num() - 1; i >= 0; --i)
	{
		ACNUnit* Unit = ActiveUnits[i];
		if (Unit && Unit->IsDead())
		{
			GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Dead 유닛 제거 — %s"), *Unit->GetName());
			Unit->RemoveFromBoard();
			ActiveUnits.RemoveAt(i);
		}
	}
}

int32 UCNWaveChessSubsystem::GetActiveUnitCount() const
{
	int32 Count = 0;
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (Unit && !Unit->IsDead())
		{
			++Count;
		}
	}
	return Count;
}
