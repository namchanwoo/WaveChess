// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Core/UCNBattleSubsystem.h"

#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Unit/UCNUnitDefinition.h"
#include "WaveChess/GAS/UCNSoulRewardPool.h"
#include "WaveChess/Core/ACNHUD.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNWaveChess, Log, All);

/*--------------------------------------------
	Lifecycle
--------------------------------------------*/

void UCNBattleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNWaveChessSubsystem] Initialize 완료"));
}

void UCNBattleSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

/*--------------------------------------------
	Match Flow
--------------------------------------------*/

void UCNBattleSubsystem::StartMatch()
{
	// 1. 유닛 스폰 (SpawnPoint들이 구독 → 자체 스폰 → RegisterUnit)
	OnMatchStarted.Broadcast();

	GLS_LOG(LogCNWaveChess, Display, TEXT("[UCNBattleSubsystem] StartMatch — 유닛 %d개 등록"),
		ActiveUnits.Num());
}

void UCNBattleSubsystem::OnUnitDied(ACNUnit* DeadUnit)
{
	if (!DeadUnit)
	{
		return;
	}

	GLS_LOG(LogCNWaveChess, Log, TEXT("[UCNBattleSubsystem] 유닛 사망 처리 — %s"), *DeadUnit->GetName());

	ActiveUnits.Remove(DeadUnit);
	DeadUnit->RemoveFromArena();
	DeadUnit->Destroy();
}

/*--------------------------------------------
	Unit Management
--------------------------------------------*/

ACNUnit* UCNBattleSubsystem::SpawnUnit(TSubclassOf<ACNUnit> UnitClass, FVector WorldPosition, FGameplayTag FactionTag)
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

	// 목록 등록 + 델리게이트 구독
	ActiveUnits.Add(NewUnit);
	NewUnit->OnUnitDeath.AddDynamic(this, &UCNBattleSubsystem::OnUnitDied);
	NewUnit->OnSoulRewardReady.AddDynamic(this, &UCNBattleSubsystem::OnSoulRewardReady);

	GLS_LOG(LogCNWaveChess, Log, TEXT("[UCNBattleSubsystem] 유닛 스폰 — %s, 위치 %s, 진영 %s"),
		*NewUnit->GetName(), *WorldPosition.ToString(), *FactionTag.ToString());

	return NewUnit;
}

TArray<ACNUnit*> UCNBattleSubsystem::GetUnitsByFaction(FGameplayTag FactionTag) const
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

TArray<ACNUnit*> UCNBattleSubsystem::GetAllUnits() const
{
	TArray<ACNUnit*> Result;
	Result.Reserve(ActiveUnits.Num());
	for (const TObjectPtr<ACNUnit>& Unit : ActiveUnits)
	{
		if (Unit)
		{
			Result.Add(Unit);
		}
	}
	return Result;
}

int32 UCNBattleSubsystem::GetActiveUnitCount() const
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

/*--------------------------------------------
	Soul Reward
--------------------------------------------*/

void UCNBattleSubsystem::OnSoulRewardReady(ACNUnit* Unit)
{
	if (!Unit || bIsRewardSelectionActive)
	{
		return;
	}

	// 보상 풀에서 3장 추출
	const UCNUnitDefinition* UnitDef = Unit->GetUnitDefinition();
	if (!UnitDef || !UnitDef->SoulRewardPool)
	{
		UE_LOG(LogCNWaveChess, Warning, TEXT("[BattleSubsystem] SoulRewardPool 미설정 — %s"), *Unit->GetName());
		return;
	}

	TArray<FCNSoulReward> Rewards = UnitDef->SoulRewardPool->PickRewards(3);
	if (Rewards.Num() == 0)
	{
		UE_LOG(LogCNWaveChess, Warning, TEXT("[BattleSubsystem] 보상 풀 비어있음 — %s"), *Unit->GetName());
		return;
	}

	bIsRewardSelectionActive = true;

	// 게임 일시정지
	UGameplayStatics::SetGamePaused(GetWorld(), true);

	// HUD에 카드 선택 UI 표시
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (ACNHUD* HUD = PC ? PC->GetHUD<ACNHUD>() : nullptr)
	{
		HUD->ShowCardSelection(Unit, Rewards);
	}
	else
	{
		UE_LOG(LogCNWaveChess, Error, TEXT("[BattleSubsystem] ACNHUD nullptr — 카드 선택 UI 표시 실패"));
		UGameplayStatics::SetGamePaused(GetWorld(), false);
		bIsRewardSelectionActive = false;
	}
}

void UCNBattleSubsystem::OnRewardSelectionComplete(ACNUnit* Unit, const FCNSoulReward& SelectedReward)
{
	// 보상 적용
	if (Unit)
	{
		Unit->ApplySoulReward(SelectedReward);
	}

	// 게임 재개
	bIsRewardSelectionActive = false;
	UGameplayStatics::SetGamePaused(GetWorld(), false);
}
