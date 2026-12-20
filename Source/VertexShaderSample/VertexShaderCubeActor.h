#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VertexShaderCubeActor.generated.h"

class FVertexShaderSampleViewExtension;
class UBillboardComponent;
class UTexture;

/** ピクセルシェーダーでの表示モード。頂点シェーダーから渡された各属性を目で確認できる。 */
UENUM(BlueprintType)
enum class EVertexShaderSampleViewMode : uint8
{
	Lit         UMETA(DisplayName = "Lit (Texture x Vertex Color x Light)"),
	VertexColor UMETA(DisplayName = "Vertex Color"),
	TexCoord    UMETA(DisplayName = "UV (TexCoord0)"),
	WorldNormal UMETA(DisplayName = "World Normal"),
};

/**
 * 自前の頂点シェーダー/ピクセルシェーダーで描く立方体を、レベルに置くためのアクター。
 * エディタのビューポートでもゲーム中でも描画される。
 *
 * このアクターはゲームスレッドで「モデル行列」などを計算して描画側へ渡すだけで、
 * 実際の描画は FVertexShaderSampleViewExtension（VertexShaderSampleShaders モジュール）が行う。
 */
UCLASS()
class AVertexShaderCubeActor : public AActor
{
	GENERATED_BODY()

public:
	AVertexShaderCubeActor();

	/** 立方体の一辺の長さ [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample", meta = (ClampMin = "1.0", UIMin = "10.0", UIMax = "1000.0"))
	float CubeSize = 100.0f;

	/** 自転の速さ [度/秒]。モデル行列に回転を加えるだけで、アクターの Transform は変えない。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample")
	FRotator SpinSpeed = FRotator(0.0f, 30.0f, 0.0f);

	/** ねじれの最大角度 [度]。頂点シェーダーで頂点を動かす量（0 でねじれなし）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample", meta = (UIMin = "0.0", UIMax = "180.0"))
	float MaxTwistDegrees = 45.0f;

	/** ねじれが往復する速さ [回/秒] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample", meta = (ClampMin = "0.0", UIMax = "2.0"))
	float TwistFrequency = 0.25f;

	/** 貼り付けるテクスチャ。未設定ならピクセルシェーダーで UV からチェッカー模様を作る。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample")
	TObjectPtr<UTexture> Texture;

	/** 表示モード（頂点色・UV・法線が正しく渡っているかを確認できる） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vertex Shader Sample")
	EVertexShaderSampleViewMode ViewMode = EVertexShaderSampleViewMode::Lit;

	//~ AActor
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostRegisterAllComponents() override;
	virtual void PostUnregisterAllComponents() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }   // エディタのビューポートでも動かす

private:
	/** 現在の状態から描画パラメータを作って、描画側へ送る */
	void SendDrawParams();

	/** シーン描画へのフック。保持している間だけ立方体が描かれる。 */
	TSharedPtr<FVertexShaderSampleViewExtension, ESPMode::ThreadSafe> ViewExtension;

	/** アニメーション用の経過時間 [秒] */
	double AnimationTime = 0.0;

#if WITH_EDITORONLY_DATA
	/** エディタで選択するためのアイコン（立方体はメッシュではないのでクリックで選べない） */
	UPROPERTY()
	TObjectPtr<UBillboardComponent> SpriteComponent;
#endif
};
