#include "CubeShaders.h"

// シェーダーの C++ クラスと .usf のエントリポイント（関数名）を結び付ける。
// "/Project/..." はプロジェクト直下の Shaders フォルダを指す仮想パス。
IMPLEMENT_GLOBAL_SHADER(FVertexShaderSampleVS, "/Project/Private/VertexShaderSample.usf", "MainVS", SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FVertexShaderSamplePS, "/Project/Private/VertexShaderSample.usf", "MainPS", SF_Pixel);
