// Copyright CN Project. All Rights Reserved.

#include "WaveChess/Board/ACNSoul.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "WaveChess/Unit/ACNUnit.h"
#include "WaveChess/Board/ACNSoulManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCNSoul, Log, All);

ACNSoul::ACNSoul()
{
	PrimaryActorTick.bCanEverTick = false;

	// 충돌 감지 구체 (QueryOnly, Pawn과 Overlap)
	// 반지름은 InitializeSoul()에서 Manager가 설정
	SphereComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	RootComponent = SphereComp;
	SphereComp->InitSphereRadius(1.0f);
	SphereComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComp->SetCollisionObjectType(ECC_WorldDynamic);
	SphereComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 임시 비주얼 메시 (구체, 스케일은 InitializeSoul에서 설정)
	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(SphereComp);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComp->SetRelativeScale3D(FVector(0.01f));
	MeshComp->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		MeshComp->SetStaticMesh(SphereMesh.Object);
	}

	SphereComp->OnComponentBeginOverlap.AddDynamic(this, &ACNSoul::OnSphereBeginOverlap);
}

void ACNSoul::InitializeSoul(float InRadius)
{
	SphereComp->SetSphereRadius(InRadius);

	// 엔진 Sphere 메시 기본 직경 = 100cm
	const float MeshScale = (InRadius * 2.0f) / 100.0f;
	MeshComp->SetRelativeScale3D(FVector(MeshScale));
}

void ACNSoul::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                    bool bFromSweep, const FHitResult& SweepResult)
{
	ACNUnit* Unit = Cast<ACNUnit>(OtherActor);
	if (!Unit || !Unit->IsAlly())
	{
		return;
	}

	ACNSoulManager* Manager = Cast<ACNSoulManager>(GetOwner());
	if (!Manager)
	{
		UE_LOG(LogCNSoul, Error, TEXT("[%s] Owner가 SoulManager가 아님 — 흡수 처리 불가"), *GetName());
		return;
	}

	Manager->OnSoulAbsorbed(this, Unit);
}