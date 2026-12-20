#include "VertexShaderCubeActor.h"

#include "VertexShaderSampleViewExtension.h"

#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "SceneViewExtension.h"

AVertexShaderCubeActor::AVertexShaderCubeActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	SpriteComponent = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (SpriteComponent)
	{
		SpriteComponent->SetupAttachment(RootComponent);
		SpriteComponent->bIsScreenSizeScaled = true;
	}
#endif
}

void AVertexShaderCubeActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITORONLY_DATA
	if (SpriteComponent)
	{
		// アイコンが立方体に隠れないよう、立方体の上に置く
		SpriteComponent->SetRelativeLocation(FVector(0.0, 0.0, CubeSize));
	}
#endif
}

void AVertexShaderCubeActor::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();

	UWorld* World = GetWorld();
	if (!ViewExtension.IsValid() && World && GEngine && FApp::CanEverRender())
	{
		// シーン描画へのフックを登録する（このアクターがいる World を映すビューでだけ動く）
		ViewExtension = FSceneViewExtensions::NewExtension<FVertexShaderSampleViewExtension>(World);
		SendDrawParams();
	}
}

void AVertexShaderCubeActor::PostUnregisterAllComponents()
{
	// 参照を手放すだけで登録は解除される（エンジンは弱参照で持っている）
	ViewExtension.Reset();

	Super::PostUnregisterAllComponents();
}

void AVertexShaderCubeActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimationTime += DeltaSeconds;
	SendDrawParams();
}

void AVertexShaderCubeActor::SendDrawParams()
{
	if (!ViewExtension.IsValid())
	{
		return;
	}

	FVertexShaderSampleDrawParams Params;

	// モデル行列 = 拡大縮小（一辺 1 → CubeSize）× 自転 × アクターの Transform
	// （UE の行列は「行ベクトル × 行列」なので、左から順に適用される）
	const FRotator Spin = (SpinSpeed * AnimationTime).GetNormalized();
	Params.LocalToWorld =
		FScaleMatrix(FVector(CubeSize)) *
		FRotationMatrix(Spin) *
		GetActorTransform().ToMatrixWithScale();

	// ねじれ角: -MaxTwist〜+MaxTwist を往復させる（頂点をどう動かすかは頂点シェーダー側）
	Params.TwistAngle = static_cast<float>(
		FMath::DegreesToRadians(MaxTwistDegrees) * FMath::Sin(UE_DOUBLE_TWO_PI * TwistFrequency * AnimationTime));

	Params.ViewMode = static_cast<uint32>(ViewMode);
	Params.Texture  = Texture;

	Params.bVisible = !IsHidden();
#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		Params.bVisible = !IsHiddenEd();   // エディタでは「エディタで非表示」に従う
	}
#endif

	ViewExtension->SetDrawParams_GameThread(Params);

	// テクスチャストリーミング対策: メッシュから参照されていないテクスチャは低解像度のミップのままに
	// なることがあるので、全ミップをメモリに置いておくよう要求する
	if (UTexture2D* Texture2D = Cast<UTexture2D>(Texture))
	{
		Texture2D->SetForceMipLevelsToBeResident(1.0f);
	}
}
