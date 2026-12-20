#include "VertexShaderSampleGameMode.h"

#include "VertexShaderCubeActor.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void AVertexShaderSampleGameMode::StartPlay()
{
	Super::StartPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// レベルにすでに置かれていれば、それを使う
	if (TActorIterator<AVertexShaderCubeActor>(World))
	{
		return;
	}

	// プレイヤーの視点から 4m 前に置く
	FVector ViewLocation(0.0, 0.0, 150.0);
	FRotator ViewRotation = FRotator::ZeroRotator;
	if (APlayerController* PlayerController = World->GetFirstPlayerController())
	{
		if (APawn* Pawn = PlayerController->GetPawn())
		{
			Pawn->GetActorEyesViewPoint(ViewLocation, ViewRotation);
		}
	}
	ViewRotation.Pitch = 0.0;
	ViewRotation.Roll  = 0.0;

	const FVector SpawnLocation = ViewLocation + ViewRotation.Vector() * 400.0;
	World->SpawnActor<AVertexShaderCubeActor>(SpawnLocation, FRotator::ZeroRotator);
}
