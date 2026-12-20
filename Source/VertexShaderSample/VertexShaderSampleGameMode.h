#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VertexShaderSampleGameMode.generated.h"

/**
 * サンプル用のゲームモード。
 * Play したときレベルに AVertexShaderCubeActor が無ければ、プレイヤーの前に 1 つ置く。
 * （Config/DefaultEngine.ini の GlobalDefaultGameMode で指定している）
 */
UCLASS()
class AVertexShaderSampleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;
};
