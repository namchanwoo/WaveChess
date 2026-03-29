// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Wave/ACNPongActor.h"

#include "WaveChess/Board/ACNBoard.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "Components/StaticMeshComponent.h"
#include "AbilitySystemComponent.h"
#include "WaveChess/Core/CNGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "GLSMacroses.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNPong, Log, All);

ACNPongActor::ACNPongActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	SphereMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SphereMesh"));
	SphereMesh->SetupAttachment(RootComponent);
	SphereMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SphereMesh->SetVisibility(false);

	// 기본 구체 메시 (에디터에서 오버라이드 가능)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(TEXT("/Engine/BasicShapes/Sphere"));
	if (MeshFinder.Succeeded())
	{
		SphereMesh->SetStaticMesh(MeshFinder.Object);
	}
}

/*--------------------------------------------
	Public API
--------------------------------------------*/

void ACNPongActor::StartMoving(ACNBoard* InBoard)
{
	if (!InBoard)
	{
		GLS_LOG(LogCNPong, Error, TEXT("[ACNPongActor] StartMoving 실패 — Board nullptr"));
		return;
	}

	CachedBoard = InBoard;

	// 보드 중앙에 배치
	Position2D = GetBoardCenter();

	// 랜덤 방향 (완전 수평/수직 방지 — 최소 20도 각도)
	float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
	Direction2D = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));

	// 축에 너무 가까운 방향이면 살짝 틀기
	constexpr float MinComponent = 0.2f;
	if (FMath::Abs(Direction2D.X) < MinComponent)
	{
		Direction2D.X = (Direction2D.X >= 0.0f ? MinComponent : -MinComponent);
		Direction2D.Normalize();
	}
	if (FMath::Abs(Direction2D.Y) < MinComponent)
	{
		Direction2D.Y = (Direction2D.Y >= 0.0f ? MinComponent : -MinComponent);
		Direction2D.Normalize();
	}

	// 시각 활성화 (메시/스케일/높이는 BP에서 설정)
	SphereMesh->SetVisibility(true);
	SetActorLocation(Local2DToWorld(Position2D));

	CurrentSpeed = MinSpeed;
	bActive = true;
	SetActorTickEnabled(true);

	GLS_LOG(LogCNPong, Display, TEXT("[ACNPongActor] 이동 시작 — 위치: (%.1f, %.1f), 방향: (%.2f, %.2f), 속도: %.0f~%.0f"),
		Position2D.X, Position2D.Y, Direction2D.X, Direction2D.Y, MinSpeed, MaxSpeed);
}

/*--------------------------------------------
	Tick
--------------------------------------------*/

void ACNPongActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bActive)
	{
		return;
	}

	ProcessMovement(DeltaTime);
	SetActorLocation(Local2DToWorld(Position2D));
}

/*--------------------------------------------
	이동 처리
--------------------------------------------*/

void ACNPongActor::ProcessMovement(float DeltaTime)
{
	// 속도 감소 (최소속도 이하로 안 내려감)
	CurrentSpeed = FMath::Max(CurrentSpeed - SpeedDecayRate * DeltaTime, MinSpeed);

	float RemainingDist = CurrentSpeed * DeltaTime;
	constexpr int32 MaxBounces = 20;
	constexpr float BounceOffset = 0.5f;  // 반사 후 탈출 오프셋 (cm)

	for (int32 Bounce = 0; Bounce < MaxBounces && RemainingDist > KINDA_SMALL_NUMBER; ++Bounce)
	{
		// 1. 벽까지 거리 (제한 없이 실제 거리)
		float TWall = MAX_FLT;
		FVector2D WallNormal;
		const bool bHitWall = RaycastWalls(Position2D, Direction2D, TWall, WallNormal);

		// 2. 유닛까지 거리 (벽 거리 이내)
		float TUnit = TWall;
		FVector2D UnitHitNormal;
		ACNUnit* HitUnit = FindFirstUnitHit(Position2D, Direction2D, TWall, TUnit, UnitHitNormal);

		// 3. 이번 프레임 이동 가능 거리 내에 충돌이 있는지 판정
		const float NearestHit = HitUnit ? TUnit : (bHitWall ? TWall : MAX_FLT);

		if (NearestHit > RemainingDist)
		{
			// 충돌 없음 — 남은 거리만큼 직선 이동 후 종료
			Position2D += Direction2D * RemainingDist;
			RemainingDist = 0.0f;
			break;
		}

		// 4. 충돌 지점까지 이동
		if (HitUnit && TUnit <= TWall)
		{
			// 유닛 히트
			Position2D += Direction2D * TUnit;
			RemainingDist -= TUnit;

			CurrentSpeed = FMath::Min(CurrentSpeed + SpeedBoostPerBounce, MaxSpeed);
			const float UnitDeflection = UnitReflectFactor * GetSpeedDeflectionMultiplier();
			Direction2D = Direction2D - 2.0f * UnitDeflection * FVector2D::DotProduct(Direction2D, UnitHitNormal) * UnitHitNormal;
			Direction2D.Normalize();
			EnforceMinBounceAngle(Direction2D);

			LastHitUnit = HitUnit;

			// 퐁 구체 히트 → 즉시 메커니즘 발동 (GDD_Battle 4.1: 충돌 즉시)
			if (UAbilitySystemComponent* HitASC = HitUnit->GetAbilitySystemComponent())
			{
				FGameplayEventData Payload;
				Payload.EventTag = TAG_CN_Event_WaveHit;
				Payload.Instigator = this;
				Payload.Target = HitUnit;
				HitASC->HandleGameplayEvent(TAG_CN_Event_WaveHit, &Payload);
			}

			// 유닛 셀에서 미세 탈출
			Position2D += Direction2D * BounceOffset;
			RemainingDist = FMath::Max(RemainingDist - BounceOffset, 0.0f);
		}
		else if (bHitWall)
		{
			// 벽 반사
			Position2D += Direction2D * TWall;
			RemainingDist -= TWall;

			CurrentSpeed = FMath::Min(CurrentSpeed + SpeedBoostPerBounce, MaxSpeed);
			const float WallDeflection = WallReflectFactor * GetSpeedDeflectionMultiplier();
			Direction2D = Direction2D - 2.0f * WallDeflection * FVector2D::DotProduct(Direction2D, WallNormal) * WallNormal;
			Direction2D.Normalize();
			EnforceMinBounceAngle(Direction2D);

			LastHitUnit = nullptr;

			// 벽에서 미세 탈출
			Position2D += Direction2D * BounceOffset;
			RemainingDist = FMath::Max(RemainingDist - BounceOffset, 0.0f);
		}
	}
}

/*--------------------------------------------
	벽 교차 (LineTrace — PongTrace 채널)
--------------------------------------------*/

bool ACNPongActor::RaycastWalls(FVector2D Origin, FVector2D Dir, float& OutT, FVector2D& OutNormal) const
{
	if (!CachedBoard || !GetWorld())
	{
		return false;
	}

	const FTransform& BoardTM = CachedBoard->GetActorTransform();

	// 보드 로컬 2D → 월드 3D
	const FVector WorldOrigin = BoardTM.TransformPosition(FVector(Origin.X, Origin.Y, 0.0f));
	const FVector WorldDir3D = BoardTM.TransformVector(FVector(Dir.X, Dir.Y, 0.0f));
	const float DirWorldScale = WorldDir3D.Size();

	if (DirWorldScale < KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const FVector WorldDirNorm = WorldDir3D / DirWorldScale;

	// PongTrace 채널로 LineTrace (벽만 Block 설정)
	constexpr float TraceMaxDist = 50000.0f;
	const FVector TraceEnd = WorldOrigin + WorldDirNorm * TraceMaxDist;

	FHitResult Hit;
	FCollisionQueryParams Params(TEXT("PongWallTrace"), true);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(CachedBoard);

	// 보드 위 유닛 무시 — 벽만 감지 (유닛은 FindFirstUnitHit에서 별도 처리)
	const FCNBoardConfig& WallConfig = CachedBoard->GetBoardConfig();
	for (int32 R = 0; R < WallConfig.NumRows; ++R)
	{
		for (int32 C = 0; C < WallConfig.NumCols; ++C)
		{
			if (AActor* Occupant = CachedBoard->GetOccupant(FCNGridCoord(R, C)))
			{
				Params.AddIgnoredActor(Occupant);
			}
		}
	}

	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, WorldOrigin, TraceEnd, ECC_GameTraceChannel1, Params);

#if !UE_BUILD_SHIPPING
	DrawDebugLine(GetWorld(), WorldOrigin, bHit ? Hit.ImpactPoint : TraceEnd,
		bHit ? FColor::Green : FColor::Red, false, 0.0f, 0, 1.0f);
#endif

	if (!bHit)
	{
		return false;
	}

	// 월드 히트 거리 → 보드 로컬 거리 (스케일 보정)
	OutT = Hit.Distance / DirWorldScale;

	// 월드 법선 → 보드 로컬 2D 법선
	const FVector LocalNormal3D = BoardTM.InverseTransformVectorNoScale(Hit.ImpactNormal);
	OutNormal = FVector2D(LocalNormal3D.X, LocalNormal3D.Y).GetSafeNormal();

	return true;
}

/*--------------------------------------------
	유닛 교차 (ActorLineTrace — 유닛 메시 콜리전 기반)
--------------------------------------------*/

ACNUnit* ACNPongActor::FindFirstUnitHit(FVector2D Origin, FVector2D Dir, float MaxT, float& OutT, FVector2D& OutNormal) const
{
	if (!CachedBoard || !GetWorld())
	{
		return nullptr;
	}

	const FCNBoardConfig& Config = CachedBoard->GetBoardConfig();
	const FTransform& BoardTM = CachedBoard->GetActorTransform();

	// 보드 로컬 2D → 월드 3D
	const FVector WorldOrigin = BoardTM.TransformPosition(FVector(Origin.X, Origin.Y, 0.0f));
	const FVector WorldDir3D = BoardTM.TransformVector(FVector(Dir.X, Dir.Y, 0.0f));
	const float DirWorldScale = WorldDir3D.Size();

	if (DirWorldScale < KINDA_SMALL_NUMBER)
	{
		return nullptr;
	}

	const FVector WorldDirNorm = WorldDir3D / DirWorldScale;

	ACNUnit* BestUnit = nullptr;
	float BestWorldDist = MaxT * DirWorldScale;
	FVector BestWorldNormal = FVector::ZeroVector;

	FCollisionQueryParams Params(TEXT("PongUnitTrace"), false);
	Params.AddIgnoredActor(this);

	// 점유된 셀의 유닛에 대해 개별 ActorLineTrace
	for (int32 Row = 0; Row < Config.NumRows; ++Row)
	{
		for (int32 Col = 0; Col < Config.NumCols; ++Col)
		{
			const FCNGridCoord Coord(Row, Col);
			AActor* Occupant = CachedBoard->GetOccupant(Coord);
			if (!Occupant)
			{
				continue;
			}

			ACNUnit* Unit = Cast<ACNUnit>(Occupant);
			if (!Unit || Unit->IsDead())
			{
				continue;
			}

			if (Unit == LastHitUnit.Get())
			{
				continue;
			}

			const FVector TraceEnd = WorldOrigin + WorldDirNorm * BestWorldDist;
			FHitResult Hit;
			if (Unit->ActorLineTraceSingle(Hit, WorldOrigin, TraceEnd, ECC_GameTraceChannel1, Params))
			{
				if (Hit.Distance > KINDA_SMALL_NUMBER && Hit.Distance < BestWorldDist)
				{
					BestWorldDist = Hit.Distance;
					BestUnit = Unit;
					BestWorldNormal = Hit.ImpactNormal;
				}
			}
		}
	}

	if (BestUnit)
	{
		OutT = BestWorldDist / DirWorldScale;

		// 월드 법선 → 보드 로컬 2D 법선
		const FVector LocalNormal3D = BoardTM.InverseTransformVectorNoScale(BestWorldNormal);
		OutNormal = FVector2D(LocalNormal3D.X, LocalNormal3D.Y).GetSafeNormal();
	}
	return BestUnit;
}

/*--------------------------------------------
	속도 기반 굴절 배율
--------------------------------------------*/

float ACNPongActor::GetSpeedDeflectionMultiplier() const
{
	if (MaxSpeed <= MinSpeed)
	{
		return 1.0f;
	}
	const float SpeedRatio = FMath::Clamp((CurrentSpeed - MinSpeed) / (MaxSpeed - MinSpeed), 0.0f, 1.0f);
	return FMath::Lerp(1.0f, MaxSpeedDeflectionFactor, SpeedRatio);
}

/*--------------------------------------------
	반사 각도 보정
--------------------------------------------*/

void ACNPongActor::EnforceMinBounceAngle(FVector2D& Dir) const
{
	if (MinBounceComponent <= 0.0f)
	{
		return;
	}

	if (FMath::Abs(Dir.X) < MinBounceComponent)
	{
		Dir.X = (Dir.X >= 0.0f ? MinBounceComponent : -MinBounceComponent);
	}
	if (FMath::Abs(Dir.Y) < MinBounceComponent)
	{
		Dir.Y = (Dir.Y >= 0.0f ? MinBounceComponent : -MinBounceComponent);
	}
	Dir.Normalize();
}

/*--------------------------------------------
	좌표 변환
--------------------------------------------*/

FVector ACNPongActor::Local2DToWorld(FVector2D LocalPos) const
{
	if (!CachedBoard)
	{
		return FVector(LocalPos.X, LocalPos.Y, 0.0f);
	}

	// Z=0 (보드 표면). SphereMesh의 Relative Location Z로 시각적 높이 조절 (BP에서 설정)
	const FVector LocalPos3D(LocalPos.X, LocalPos.Y, 0.0f);
	return CachedBoard->GetActorTransform().TransformPosition(LocalPos3D);
}

FVector2D ACNPongActor::GetBoardCenter() const
{
	if (!CachedBoard)
	{
		return FVector2D::ZeroVector;
	}

	const FVector2D Extent = CachedBoard->GetBoardConfig().GetBoardExtent();
	return Extent * 0.5f;
}