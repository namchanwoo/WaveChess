// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Unit/ACNUnit.h"

#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "WaveChess/GAS/UCNAbilitySystemComponent.h"
#include "WaveChess/GAS/UCNUnitAttributeSet.h"
#include "WaveChess/GAS/UCNAbilitySet.h"
#include "WaveChess/Unit/UCNUnitDefinition.h"
#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNUnit, Log, All);

ACNUnit::ACNUnit()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SkeletalMeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComp"));
	SkeletalMeshComp->SetupAttachment(RootComponent);

	PongHitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("PongHitBox"));
	PongHitBox->SetupAttachment(RootComponent);
	PongHitBox->SetBoxExtent(FVector(30.0f, 30.0f, 50.0f));
	PongHitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PongHitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	PongHitBox->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);

	AbilitySystemComp = CreateDefaultSubobject<UCNAbilitySystemComponent>(TEXT("AbilitySystemComp"));
}

/*--------------------------------------------
	IAbilitySystemInterface
--------------------------------------------*/

UAbilitySystemComponent* ACNUnit::GetAbilitySystemComponent() const
{
	return AbilitySystemComp;
}

/*--------------------------------------------
	Initialization
--------------------------------------------*/

void ACNUnit::InitializeAbilities(FGameplayTag FactionTag)
{
	if (bAbilitiesInitialized)
	{
		GLS_LOG(LogCNUnit, Warning, TEXT("[%s] InitializeAbilities 중복 호출 — 무시"), *GetName());
		return;
	}

	if (!AbilitySystemComp)
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] ASC nullptr — 초기화 불가"), *GetName());
		return;
	}

	// 1. ASC 초기화
	AbilitySystemComp->InitAbilityActorInfo(this, this);

	// 2. AbilitySet 부여 (AttributeSet 초기화 GE + GA)
	if (UnitDef && UnitDef->AbilitySet)
	{
		UnitDef->AbilitySet->GiveToAbilitySystem(AbilitySystemComp, GrantedHandles);
	}
	else
	{
		GLS_LOG(LogCNUnit, Warning, TEXT("[%s] UnitDef 또는 AbilitySet nullptr — GAS 부여 생략"), *GetName());
	}

	// 3. 진영 + 유닛 고유 태그 부여
	AbilitySystemComp->AddLooseGameplayTag(FactionTag);
	if (UnitDef)
	{
		AbilitySystemComp->AddLooseGameplayTags(UnitDef->UnitTags);
	}

	// 4. Dead 태그 이벤트 구독
	AbilitySystemComp->RegisterGameplayTagEvent(TAG_CN_State_Dead, EGameplayTagEventType::NewOrRemoved)
	                 .AddUObject(this, &ACNUnit::OnDeadTagChanged);

	bAbilitiesInitialized = true;
}

/*--------------------------------------------
	Board Integration
--------------------------------------------*/

void ACNUnit::PlaceOnBoard(ACNBoard* Board, const FCNGridCoord& Coord, ECNFacingDir Facing)
{
	if (!Board)
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] PlaceOnBoard 실패 — Board nullptr"), *GetName());
		return;
	}

	CachedBoard = Board;
	GridCoord = Coord;
	FacingDir = Facing;

	Board->SetOccupant(Coord, this);
	SetActorLocation(Board->GridToWorld(Coord));
	SetActorRotation(FacingDirToRotation(Facing));
}

bool ACNUnit::MoveToCoord(const FCNGridCoord& NewCoord)
{
	if (!CachedBoard)
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] MoveToCoord 실패 — Board nullptr"), *GetName());
		return false;
	}

	if (!CachedBoard->IsValidCoord(NewCoord))
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] MoveToCoord 실패 — 유효하지 않은 좌표 %s"), *GetName(), *NewCoord.ToString());
		return false;
	}

	CachedBoard->ClearOccupant(GridCoord);
	GridCoord = NewCoord;
	CachedBoard->SetOccupant(NewCoord, this);
	SetActorLocation(CachedBoard->GridToWorld(NewCoord));

	return true;
}

void ACNUnit::RemoveFromBoard()
{
	if (CachedBoard)
	{
		CachedBoard->ClearOccupant(GridCoord);
	}

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void ACNUnit::SetFacingDir(ECNFacingDir NewDir)
{
	FacingDir = NewDir;
	SetActorRotation(FacingDirToRotation(NewDir));
}

void ACNUnit::RelocateToCoord(const FCNGridCoord& NewCoord)
{
	if (!CachedBoard)
	{
		GLS_LOG(LogCNUnit, Error, TEXT("[%s] RelocateToCoord 실패 — Board nullptr"), *GetName());
		return;
	}

	GridCoord = NewCoord;
	SetActorLocation(CachedBoard->GridToWorld(NewCoord));
}

void ACNUnit::SetIsMoving(bool bInIsMoving)
{
	bIsMoving = bInIsMoving;
}

/*--------------------------------------------
	Combat Query
--------------------------------------------*/

bool ACNUnit::IsDead() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_State_Dead);
}

bool ACNUnit::IsAlly() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_Faction_Ally);
}

bool ACNUnit::IsEnemy() const
{
	return AbilitySystemComp && AbilitySystemComp->HasMatchingGameplayTag(TAG_CN_Faction_Enemy);
}

const UCNUnitAttributeSet* ACNUnit::GetAttributeSet() const
{
	if (!AbilitySystemComp)
	{
		return nullptr;
	}
	return AbilitySystemComp->GetSet<UCNUnitAttributeSet>();
}

/*--------------------------------------------
	Internal Logic
--------------------------------------------*/

void ACNUnit::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (NewCount > 0)
	{
		GLS_LOG(LogCNUnit, Display, TEXT("[%s] 사망 — OnUnitDeath 브로드캐스트"), *GetName());
		OnUnitDeath.Broadcast(this);
	}
}

FRotator ACNUnit::FacingDirToRotation(ECNFacingDir Dir) const
{
	switch (Dir)
	{
	case ECNFacingDir::Up: return FRotator(0.0f, 180.0f, 0.0f);
	case ECNFacingDir::Down: return FRotator(0.0f, 0.0f, 0.0f);
	case ECNFacingDir::Left: return FRotator(0.0f, 90.0f, 0.0f);
	case ECNFacingDir::Right: return FRotator(0.0f, -90.0f, 0.0f);
	default: return FRotator::ZeroRotator;
	}
}
