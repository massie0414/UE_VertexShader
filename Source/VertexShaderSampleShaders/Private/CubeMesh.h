#pragma once

#include "CoreMinimal.h"
#include "RenderResource.h"
#include "RHIResources.h"

/**
 * 頂点 1 つ分のデータ（CPU 側の並び）。
 * この並びのまま頂点バッファに詰めて GPU に送り、頂点宣言で「どこに何があるか」を教える。
 *
 *   メンバー                  頂点宣言の型    シェーダーの入力
 *   Position (FVector3f)      VET_Float3      ATTRIBUTE0 : float3
 *   Color    (FColor)         VET_Color       ATTRIBUTE1 : float4 (0〜1 に正規化される)
 *   UV       (FVector2f)      VET_Float2      ATTRIBUTE2 : float2
 *   Normal   (FVector3f)      VET_Float3      ATTRIBUTE3 : float3
 */
struct FVertexShaderSampleVertex
{
	FVector3f Position;
	FColor    Color;
	FVector2f UV;
	FVector3f Normal;
};

/**
 * 立方体（一辺 1、中心が原点）の頂点バッファ・インデックスバッファ・頂点宣言。
 * 実際の大きさや向きはモデル行列で決める。
 * 頂点シェーダーで頂点を動かしたときになめらかに見えるよう、各面を格子状に分割している。
 */
class FVertexShaderSampleCubeMesh : public FRenderResource
{
public:
	FBufferRHIRef            VertexBufferRHI;
	FBufferRHIRef            IndexBufferRHI;
	FVertexDeclarationRHIRef VertexDeclarationRHI;

	uint32 NumVertices   = 0;
	uint32 NumPrimitives = 0;   // 三角形の数

	//~ FRenderResource
	virtual void InitRHI(FRHICommandListBase& RHICmdList) override;
	virtual void ReleaseRHI() override;
	virtual FString GetFriendlyName() const override { return TEXT("FVertexShaderSampleCubeMesh"); }
};

/** エンジン起動時に一度だけ作られ、終了時に解放されるグローバルなメッシュ */
extern TGlobalResource<FVertexShaderSampleCubeMesh> GVertexShaderSampleCubeMesh;
