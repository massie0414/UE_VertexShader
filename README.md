# Vertex Shader Sample（Unreal Engine 5.8 / C++）

自前の **頂点シェーダー** で立方体を描く、Unreal Engine のサンプルプロジェクトです。
マテリアルを使わず、HLSL（`.usf`）で書いた頂点シェーダー/ピクセルシェーダーを C++ から直接呼び出します。

頂点シェーダー（[Shaders/Private/VertexShaderSample.usf](Shaders/Private/VertexShaderSample.usf) の `MainVS`）がやっていること:

1. 頂点バッファから **頂点属性**（位置・頂点色・UV・法線）を受け取る
2. 頂点の位置を動かす（高さに応じて Z 軸まわりに回す「ねじれ」アニメーション）
3. **ローカル空間 → ワールド空間 → クリップ空間** へ座標変換する
4. **頂点色・UV（テクスチャ座標）・法線を後段（ピクセルシェーダー）へ渡す**

ピクセルシェーダー（`MainPS`）は、渡された値（ラスタライザが三角形の内部で補間したもの）を使って色を決めます。
表示モードを切り替えると、頂点シェーダーから届いた値をそのまま色として確認できます。

| 表示モード | 画面に出るもの |
| --- | --- |
| Lit | チェッカー模様（またはテクスチャ）× 頂点色 × 簡単なライティング |
| Vertex Color | 頂点色だけ（位置をそのまま RGB にした「RGB キューブ」） |
| UV (TexCoord0) | U → 赤、V → 緑。各面の左上が黒、右上が赤、左下が緑、右下が黄 |
| World Normal | ワールド空間の法線を `N * 0.5 + 0.5` で色にしたもの |

## 必要なもの

- Unreal Engine 5.8（Epic Games Launcher 版で可）
- Visual Studio 2022 以降（「C++ によるゲーム開発」ワークロード）
- Windows + Direct3D 12（SM6）または Direct3D 11（SM5）

確認環境: UE 5.8.4 / Windows 11 / Direct3D 12（SM6）

## ビルドと起動

C++ プロジェクトなので、最初にモジュールのビルドが必要です。

- **エディタから**: `VertexShaderSample.uproject` をダブルクリックし、モジュールをリビルドするか聞かれたら **はい** を選ぶ
- **コマンドラインから**（プロジェクトのフォルダで実行）:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" VertexShaderSampleEditor Win64 Development "-Project=$PWD\VertexShaderSample.uproject" -WaitMutex
```

コードを編集する場合は、`.uproject` を右クリック →「Generate Visual Studio project files」でソリューションを作れます。

## 動かし方

### Play で見る（いちばん簡単）

エディタで **Play**（Alt+P）を押すと、ゲームモード `AVertexShaderSampleGameMode` が、
レベルにキューブが無ければプレイヤーの 4 m 前に 1 つ置きます。マウスと WASD で視点を動かせます。

エディタを開かずにゲームとして起動することもできます:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\VertexShaderSample.uproject" -game -windowed -ResX=1280 -ResY=720
```

### レベルに置いて見る

1. 「アクタを配置」パネル（Place Actors）で `Vertex Shader Cube` を検索し、ビューポートへドラッグ
2. 詳細パネルの **Vertex Shader Sample** カテゴリで設定を変える

| プロパティ | 内容 |
| --- | --- |
| Cube Size | 一辺の長さ [cm]（既定 100） |
| Spin Speed | 自転の速さ [度/秒]（既定 Yaw 30） |
| Max Twist Degrees | ねじれの最大角度。0 でねじれなし |
| Twist Frequency | ねじれが往復する速さ [回/秒] |
| Texture | 貼るテクスチャ。未設定なら UV からチェッカー模様を作る |
| View Mode | 上の表の表示モード |

- 立方体はメッシュではないので、クリックしても選択できません。立方体の上に出るアイコン、またはアウトライナーから選んでください。
- アニメーションさせるには、ビューポートの **リアルタイム**（Ctrl+R）を有効にしておきます。
- 起動時のレベルはエンジン付属のテンプレート（`Template_Default`）を元にした無題のレベルです。
  置いたキューブを残すには、File メニューの **Save Current Level As...** でプロジェクトの `Content` フォルダに保存します。

## 仕組み

```
[ゲームスレッド]                                      [レンダースレッド]
AVertexShaderCubeActor::Tick
  モデル行列・ねじれ角・表示モード・テクスチャを計算
  └→ FVertexShaderSampleViewExtension::SetDrawParams_GameThread
         ──── ENQUEUE_RENDER_COMMAND でコピー ────→  描画用の変数を更新

                                                     シーン描画 → ポストプロセスの先頭（被写界深度の前）
                                                       └→ DrawCube_RenderThread（RDG のパス 1 つ）
                                                            頂点バッファ → MainVS → ラスタライズ（補間）→ MainPS
                                                            → シーンカラーへ描画（シーンの深度で前後判定）
```

### 1. 頂点属性: C++ の構造体と HLSL の入力をつなぐ

頂点バッファの中身は C++ の構造体 `FVertexShaderSampleVertex`（[CubeMesh.h](Source/VertexShaderSampleShaders/Private/CubeMesh.h)）で、
**頂点宣言**（`FVertexElement` の並び、[CubeMesh.cpp](Source/VertexShaderSampleShaders/Private/CubeMesh.cpp)）が「どのバイトが何の属性か」を GPU に教えます。
`FVertexElement` の属性番号と、HLSL の `ATTRIBUTEn` の `n` が対応します。

| C++ のメンバー | 頂点宣言の型 | HLSL（`FVertexInput`） |
| --- | --- | --- |
| `FVector3f Position` | `VET_Float3`, 属性 0 | `float3 Position : ATTRIBUTE0` |
| `FColor Color` | `VET_Color`, 属性 1 | `float4 Color : ATTRIBUTE1`（0〜255 が 0.0〜1.0 で届く） |
| `FVector2f UV` | `VET_Float2`, 属性 2 | `float2 UV : ATTRIBUTE2` |
| `FVector3f Normal` | `VET_Float3`, 属性 3 | `float3 Normal : ATTRIBUTE3` |

立方体は 1 面を 16×16 マスに分割しています（頂点 1734 個・三角形 3072 枚）。
頂点シェーダーで頂点を動かすので、頂点が多いほどねじれがなめらかになります。

### 2. 座標変換: ローカル → ワールド → クリップ

```hlsl
const float4 WorldPosition = mul(float4(LocalPosition, 1.0), LocalToWorld); // モデル行列
Output.Position            = mul(WorldPosition, WorldToClip);               // ビュー × 射影
```

- UE の行列は「行ベクトル × 行列」の順（`mul(ベクトル, 行列)`）で掛けます。
- `SV_POSITION` に出したクリップ座標を、GPU が `w` で割って（透視除算）画面上の位置と深度にします。
  UE は Reversed-Z（手前ほど深度値が大きい）なので、深度テストは `CF_DepthNearOrEqual` を使っています。
- UE5 はワールドが広大でも精度が落ちないよう（Large World Coordinates）、GPU には
  「カメラ付近を原点に平行移動したワールド空間（Translated World）」の行列を渡します。
  C++ 側で `LocalToWorld × PreViewTranslation` と `GetTranslatedWorldToClip()` を使って作っています
  （[VertexShaderSampleViewExtension.cpp](Source/VertexShaderSampleShaders/Private/VertexShaderSampleViewExtension.cpp)）。
- 法線は `LocalToWorld` の **逆転置行列** で変換します（拡大縮小が不均一でも面に垂直なままにするため）。

### 3. 後段へ渡す: 頂点シェーダーの出力

```hlsl
struct FVertexOutput
{
    float4 Position    : SV_POSITION; // クリップ座標（必須）
    float4 Color       : COLOR0;      // 頂点色
    float2 UV          : TEXCOORD0;   // テクスチャ座標
    float3 WorldNormal : TEXCOORD1;   // ワールド法線
};
```

`SV_POSITION` 以外は、ラスタライザが三角形の 3 頂点の値を **補間** してピクセルシェーダーに渡します。
頂点ごとの色や UV が面の上でなめらかに変化するのはこのためです（「Vertex Color」「UV」表示で確認できます）。

### 4. シェーダーパラメータ: C++ と HLSL で名前を合わせる

[CubeShaders.h](Source/VertexShaderSampleShaders/Private/CubeShaders.h) の `BEGIN_SHADER_PARAMETER_STRUCT` に並べた名前・型が、
`.usf` のグローバル変数（`LocalToWorld`, `WorldToClip`, `TwistAngle` など）と対応します。
[CubeShaders.cpp](Source/VertexShaderSampleShaders/Private/CubeShaders.cpp) の `IMPLEMENT_GLOBAL_SHADER` で `.usf` ファイルとエントリーポイント（`MainVS` / `MainPS`）を結び付けます。

### 5. どこで描いているか

`FSceneViewExtension`（[VertexShaderSampleViewExtension.h](Source/VertexShaderSampleShaders/Public/VertexShaderSampleViewExtension.h)）で
ポストプロセスの先頭（`EPostProcessingPass::BeforeDOF`）に割り込み、トーンマッピング前の HDR シーンカラーへ描いています。
シーンの深度バッファを使って深度テストと深度書き込みをするので、床などのシーンのメッシュとも正しく前後関係が付きます。
裏面は `CM_CW`（カメラから見て時計回りの三角形を捨てる）で描きません。

### 6. モジュールを 2 つに分けている理由

| モジュール | 読み込み | 中身 |
| --- | --- | --- |
| `VertexShaderSampleShaders` | `PostConfigInit` | シェーダー、頂点バッファ、描画処理（UObject なし） |
| `VertexShaderSample` | `Default` | アクター、ゲームモード |

グローバルシェーダーはエンジンがシェーダーをコンパイルする前に登録されている必要があるので、
シェーダーを持つモジュールは `PostConfigInit` で読み込みます（遅いと起動時に *"Shader type was loaded too late"* で止まります）。
また、プロジェクト直下の `Shaders` フォルダはエンジンが仮想パス `/Project` に自動でマッピングするので、
`.usf` は `/Project/Private/VertexShaderSample.usf` として参照できます。

## ファイル構成

```
VertexShaderSample.uproject
Config/
  DefaultEngine.ini         起動レベル・ゲームモード・DirectX 12 の設定
  DefaultGame.ini
Shaders/Private/
  VertexShaderSample.usf    頂点シェーダー MainVS / ピクセルシェーダー MainPS
Source/
  VertexShaderSampleShaders/   描画モジュール（PostConfigInit）
    Private/CubeMesh.*         頂点構造体・頂点バッファ・インデックスバッファ・頂点宣言
    Private/CubeShaders.*      シェーダークラスとパラメータ（C++ 側）
    Public/VertexShaderSampleViewExtension.h
    Private/VertexShaderSampleViewExtension.cpp   描画パス（行列の計算・パイプラインステート・描画コール）
  VertexShaderSample/          ゲームモジュール
    VertexShaderCubeActor.*        レベルに置くアクター（パラメータ計算）
    VertexShaderSampleGameMode.*   Play 時にキューブを置くゲームモード
```

## 試してみると面白い改造

- `MainVS` のねじれを、`sin(Position.x * 周波数 + 時間)` で頂点を揺らす「波」に変えてみる
- 頂点構造体に属性を足す（例: 2 つ目の UV）→ 頂点宣言に `FVertexElement` を追加 → HLSL に `ATTRIBUTE4` を追加
- `Max Twist Degrees` を大きくして、法線を回すだけの近似ではライティングがずれていく様子を見る

## 注意点・制限

- 学習用に、マテリアル・メッシュコンポーネント・頂点ファクトリを通さず直接描いています。
  そのため影を落とさない、シーンのライトや Lumen の影響を受けない、反射に映らない、クリックで選択できない、などの制限があります。
  実際のゲームでは、マテリアルの World Position Offset や頂点ファクトリを使うのが一般的です。
- 描画はポストプロセスの先頭なので、色はトーンマッピングやブルームの影響を受けます。
  また速度（モーションベクター）を書いていないため、TSR/TAA で速く動かすと少し残像が出ることがあります。
- SM5 以上（デスクトップ）向けです。モバイル（ES3.1）では描画しません。
