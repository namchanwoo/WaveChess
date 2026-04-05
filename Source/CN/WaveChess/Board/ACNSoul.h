// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACNSoul.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * 소울 아이템 — 아레나에 랜덤 스폰, 아군 유닛 오버랩 시 흡수
 * SoulManager가 소유(Owner)하며, 흡수 시 Manager에 알림
 */
UCLASS()
class CN_API ACNSoul : public AActor
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNSoul();

	/*--------------------------------------------
		Public API
	--------------------------------------------*/

	/** 충돌/비주얼 크기 설정 (Manager가 스폰 직후 호출) */
	void InitializeSoul(float InRadius);

private:
	/*--------------------------------------------
		Internal Logic
	--------------------------------------------*/

	/** 유닛 오버랩 감지 — 아군이면 Manager에 흡수 알림 */
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	                          UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                          bool bFromSweep, const FHitResult& SweepResult);

	/*--------------------------------------------
		Components
	--------------------------------------------*/

	/** 충돌 감지 구체 (QueryOnly, Pawn과 Overlap) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> SphereComp;

	/** 비주얼 메시 (임시 구체, BP에서 머티리얼 교체 가능) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> MeshComp;
};