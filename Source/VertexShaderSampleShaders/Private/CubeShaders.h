#pragma once

#include "CoreMinimal.h"
#include "DataDrivenShaderPlatformInfo.h"
#include "GlobalShader.h"
#include "ShaderParameterStruct.h"

/**
 * 頂点シェーダー（Shaders/Private/VertexShaderSample.usf の MainVS）。
 * 頂点をクリップ空間へ変換し、頂点色・UV・法線をピクセルシェーダーへ渡す。
 *
 * FGlobalShader = マテリアルに依存しない、エンジン起動時にコンパイルされるシェーダー。
 */
class FVertexShaderSampleVS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FVertexShaderSampleVS);
	SHADER_USE_PARAMETER_STRUCT(FVertexShaderSampleVS, FGlobalShader);

	// .usf のグローバル変数と「名前・型」を一致させる（不一致だと実行時にエラーになる）
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER(FMatrix44f, LocalToWorld)        // ローカル → ワールド（カメラ相対）
		SHADER_PARAMETER(FMatrix44f, WorldToClip)         // ワールド（カメラ相対） → クリップ
		SHADER_PARAMETER(FMatrix44f, NormalLocalToWorld)  // 法線用（LocalToWorld の逆転置）
		SHADER_PARAMETER(float, TwistAngle)               // ねじれ角 [rad]
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		// デスクトップ向け (SM5 以上) でだけコンパイルする
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};

/**
 * ピクセルシェーダー（MainPS）。頂点シェーダーの出力（補間済み）を受け取って色を決める。
 */
class FVertexShaderSamplePS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FVertexShaderSamplePS);
	SHADER_USE_PARAMETER_STRUCT(FVertexShaderSamplePS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_TEXTURE(Texture2D, BaseTexture)
		SHADER_PARAMETER_SAMPLER(SamplerState, BaseTextureSampler)
		SHADER_PARAMETER(uint32, bUseTexture)
		SHADER_PARAMETER(uint32, ViewMode)
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
