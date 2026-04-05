// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Board/ACNSoulManager.h"

#include "Components/BoxComponent.h"
#include "WaveChess/Board/ACNSoul.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Core/UCNBattleSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNSoulManager, Log, All);

/*--------------------------------------------
	Lifecycle
--------------------------------------------*/

ACNSoulManager::ACNSoulManager()
{
	PrimaryActorTick.bCanEverTick = false;

	// 스폰 영역 박스 (콜리전 없음, 에디터 시각화 전용)
	SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnArea"));
	RootComponent = SpawnArea;
	SpawnArea->SetBoxExtent(FVector(500.0f, 500.0f, 10.0f));
	SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SpawnArea->SetHiddenInGame(true);
}

void ACNSoulManager::BeginPlay()
{
	Super::BeginPlay();

	// 매치 시작 시 연속 스폰 시작
	if (UCNBattleSubsystem* BattleSub = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		BattleSub->OnMatchStarted.AddUObject(this, &ACNSoulManager::StartContinuousSpawn);
	}
	else
	{
		UE_LOG(LogCNSoulManager, Error, TEXT("[SoulManager] BattleSubsystem nullptr — OnMatchStarted 구독 실패"));
	}
}

void ACNSoulManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCNBattleSubsystem* BattleSub = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		BattleSub->OnMatchStarted.RemoveAll(this);
	}

	StopContinuousSpawn();

	for (ACNSoul* Soul : ActiveSouls)
	{
		if (IsValid(Soul))
		{
			Soul->Destroy();
		}
	}
	ActiveSouls.Empty();

	Super::EndPlay(EndPlayReason);
}

/*--------------------------------------------
	Public API
--------------------------------------------*/

void ACNSoulManager::OnSoulAbsorbed(ACNSoul* Soul, ACNUnit* AbsorbingUnit)
{
	if (!Soul)
	{
		return;
	}

	ActiveSouls.Remove(Soul);
	Soul->Destroy();

	if (AbsorbingUnit)
	{
		AbsorbingUnit->AddSoulCount(1);
	}
}

void ACNSoulManager::StartContinuousSpawn()
{
	if (!SoulClass)
	{
		UE_LOG(LogCNSoulManager, Error, TEXT("[SoulManager] SoulClass 미설정 — 스폰 불가"));
		return;
	}

	GetWorldTimerManager().SetTimer(
		SpawnTimerHandle, this, &ACNSoulManager::TrySpawnSoul, SpawnInterval, true);
}

void ACNSoulManager::StopContinuousSpawn()
{
	GetWorldTimerManager().ClearTimer(SpawnTimerHandle);
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void ACNSoulManager::TrySpawnSoul()
{
	// 유닛 목록을 루프 전에 한 번만 조회
	TArray<ACNUnit*> CachedUnits;
	if (UCNBattleSubsystem* BattleSub = GetWorld()->GetSubsystem<UCNBattleSubsystem>())
	{
		CachedUnits = BattleSub->GetAllUnits();
	}

	constexpr int32 MaxRetries = 20;
	for (int32 i = 0; i < MaxRetries; ++i)
	{
		const FVector SpawnPos = GetRandomSpawnPosition();

		if (IsPositionTooClose(SpawnPos, CachedUnits))
		{
			continue;
		}

		// 스폰
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ACNSoul* NewSoul = GetWorld()->SpawnActor<ACNSoul>(SoulClass, SpawnParams);
		if (!NewSoul)
		{
			UE_LOG(LogCNSoulManager, Error, TEXT("[SoulManager] SpawnActor 실패"));
			return;
		}

		NewSoul->SetActorLocation(SpawnPos);
		NewSoul->InitializeSoul(SoulRadius);
		ActiveSouls.Add(NewSoul);
		return;
	}
	// MaxRetries 초과 — 영역이 충분히 채워진 상태, 다음 틱에서 재시도
}

FVector ACNSoulManager::GetRandomSpawnPosition() const
{
	const FVector BoxExtent = SpawnArea->GetScaledBoxExtent();
	const FVector BoxCenter = SpawnArea->GetComponentLocation();

	const float RandX = FMath::FRandRange(-BoxExtent.X, BoxExtent.X);
	const float RandY = FMath::FRandRange(-BoxExtent.Y, BoxExtent.Y);

	return FVector(BoxCenter.X + RandX, BoxCenter.Y + RandY, BoxCenter.Z + SpawnHeightOffset);
}

bool ACNSoulManager::IsPositionTooClose(const FVector& Position, const TArray<ACNUnit*>& Units) const
{
	const float MinDistSq = MinSpawnDistance * MinSpawnDistance;

	for (const ACNSoul* Soul : ActiveSouls)
	{
		if (!Soul)
		{
			continue;
		}
		if (FVector::DistSquared2D(Position, Soul->GetActorLocation()) < MinDistSq)
		{
			return true;
		}
	}

	for (ACNUnit* Unit : Units)
	{
		if (!Unit || Unit->IsDead() || Unit->IsSliding())
		{
			continue;
		}
		const float UnitBlockDist = Unit->GetCollisionRadius() + SoulRadius;
		if (FVector::DistSquared2D(Position, Unit->GetActorLocation()) < UnitBlockDist * UnitBlockDist)
		{
			return true;
		}
	}

	return false;
}