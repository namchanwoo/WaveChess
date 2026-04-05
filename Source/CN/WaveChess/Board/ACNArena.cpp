// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Board/ACNArena.h"

#include "Components/StaticMeshComponent.h"

ACNArena::ACNArena()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	// 벽 생성
	auto CreateWall = [&](const TCHAR* Name) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Wall = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Wall->SetupAttachment(RootComponent);
		Wall->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		return Wall;
	};

	WallTop = CreateWall(TEXT("WallTop"));
	WallBottom = CreateWall(TEXT("WallBottom"));
	WallLeft = CreateWall(TEXT("WallLeft"));
	WallRight = CreateWall(TEXT("WallRight"));

	// 바닥 — 콜리전 없음 (비주얼 전용)
	Floor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));
	Floor->SetupAttachment(RootComponent);
	Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}