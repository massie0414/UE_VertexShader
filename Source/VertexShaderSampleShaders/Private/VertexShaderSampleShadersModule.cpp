#include "Modules/ModuleManager.h"

// このモジュールには UObject が無いので、標準のモジュール実装で十分。
//
// ・グローバルシェーダーを登録するため、.uproject で LoadingPhase = "PostConfigInit" にしている。
// ・プロジェクト直下の Shaders フォルダは、エンジンが起動時に "/Project" という仮想パスへ
//   自動でマッピングする（Engine/Source/Runtime/Launch/Private/LaunchEngineLoop.cpp）。
//   プラグインにシェーダーを置く場合は、StartupModule() で
//   AddShaderSourceDirectoryMapping(TEXT("/Plugin/XXX"), シェーダーフォルダの実パス) を呼ぶ。
IMPLEMENT_MODULE(FDefaultModuleImpl, VertexShaderSampleShaders);
