// Copyright CN Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACNArena.generated.h"

class UStaticMeshComponent;

/**
 * 보드 환경 -- 벽(4면) + 바닥
 * 벽: PongTrace 채널 Block (퐁 구체 반사용)
 * 에디터에서 각 면의 메시를 자유롭게 설정
 */
UCLASS()
class CN_API ACNArena : public AActor
{
	GENERATED_BODY()

public:
	/** 기본 생성자 */
	ACNArena();

protected:
	/*--------------------------------------------
		Configuration
	--------------------------------------------*/

	/** 상단 벽 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> WallTop;

	/** 하단 벽 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> WallBottom;

	/** 좌측 벽 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> WallLeft;

	/** 우측 벽 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> WallRight;

	/** 바닥 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CN|Visual")
	TObjectPtr<UStaticMeshComponent> Floor;
};