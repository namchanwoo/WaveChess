// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/UCNWaveChessSubsystem.h"

#include "AbilitySystemComponent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/CNUnitTypes.h"
#include "WaveChess/Core/CNGameplayTags.h"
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
	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Initialize 완료"));
}

void UCNWaveChessSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

/*--------------------------------------------
	Match Flow
--------------------------------------------*/

void UCNWaveChessSubsystem::StartMatch()
{
	if (PongActor)
	{
		PongActor->StartMoving();
	}

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] StartMatch — 퐁 이동 개시"));
}

/*--------------------------------------------
	Pong
--------------------------------------------*/

void UCNWaveChessSubsystem::SpawnPongActor()
{
	if (PongActor)
	{
		return;
	}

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

	if (!PongClass)
	{
		PongClass = ACNPongActor::StaticClass();
		GLS_LOG(LogCNWaveChess, Warning, TEXT("[UCNWaveChessSubsystem] PongActorClass 미설정 — 기본 ACNPongActor 사용"));
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PongActor = World->SpawnActor<ACNPongActor>(PongClass, SpawnParams);
}

ACNPongActor* UCNWaveChessSubsystem::GetPongActor() const
{
	return PongActor;
}

/*--------------------------------------------
	Unit Click (ATB)
--------------------------------------------*/

void UCNWaveChessSubsystem::HandleUnitClickForATB(ACNUnit* ClickedUnit)
{
	if (!ClickedUnit || !ClickedUnit->IsAlly())
	{
		return;
	}

	UAbilitySystemComponent* ASC = ClickedUnit->GetAbilitySystemComponent();
	if (!ASC || !ASC->HasMatchingGameplayTag(TAG_CN_State_ActionReady))
	{
		return;
	}

	if (ClickedUnit->IsDead() || ClickedUnit->IsSliding())
	{
		return;
	}

	FGameplayEventData Payload;
	Payload.EventTag = TAG_CN_Event_MoveAction;
	Payload.Instigator = ClickedUnit;
	Payload.Target = ClickedUnit;
	ASC->HandleGameplayEvent(TAG_CN_Event_MoveAction, &Payload);
}

/*--------------------------------------------
	Unit Management
--------------------------------------------*/

ACNUnit* UCNWaveChessSubsystem::SpawnUnit(TSubclassOf<ACNUnit> UnitClass, FVector WorldPosition, FGameplayTag FactionTag)
{
	if (!UnitClass)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — UnitClass nullptr"));
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnUnit 실패 — World nullptr"));
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACNUnit* NewUnit = World->SpawnActor<ACNUnit>(UnitClass, SpawnParams);
	if (!NewUnit)
	{
		GLS_LOG(LogCNWaveChess, Error, TEXT("[UCNWaveChessSubsystem] SpawnActor 실패 — %s"), *UnitClass->GetName());
		return nullptr;
	}

	// 월드 위치에 배치
	NewUnit->PlaceAtPosition(WorldPosition);

	// GAS 초기화
	NewUnit->InitializeAbilities(FactionTag);

	// 목록 등록
	ActiveUnits.Add(NewUnit);

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] 유닛 스폰 — %s, 위치 %s, 진영 %s"),
		*NewUnit->GetName(), *WorldPosition.ToString(), *FactionTag.ToString());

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
			Unit->RemoveFromArena();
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