#include "CubeMesh.h"

#include "PipelineStateCache.h"
#include "RHIResourceUtils.h"

TGlobalResource<FVertexShaderSampleCubeMesh> GVertexShaderSampleCubeMesh;

namespace VertexShaderSampleCubeMesh
{
	/** 1 面あたりの分割数（16x16 マス） */
	constexpr int32 GridSize = 16;

	struct FFace
	{
		FVector3f Normal;   // 面の外向き法線
		FVector3f Right;    // 面を外から見たときの「右」方向（U が増える向き）
	};

	// UE は左手座標系（X: 前、Y: 右、Z: 上）。側面は Z を上にして外から見たときの右を指定する。
	const FFace Faces[] =
	{
		{ FVector3f( 1.f,  0.f,  0.f), FVector3f( 0.f, -1.f,  0.f) },   // +X 面
		{ FVector3f(-1.f,  0.f,  0.f), FVector3f( 0.f,  1.f,  0.f) },   // -X 面
		{ FVector3f( 0.f,  1.f,  0.f), FVector3f( 1.f,  0.f,  0.f) },   // +Y 面
		{ FVector3f( 0.f, -1.f,  0.f), FVector3f(-1.f,  0.f,  0.f) },   // -Y 面
		{ FVector3f( 0.f,  0.f,  1.f), FVector3f( 0.f,  1.f,  0.f) },   // +Z 面（上）
		{ FVector3f( 0.f,  0.f, -1.f), FVector3f( 0.f, -1.f,  0.f) },   // -Z 面（下）
	};
}

void FVertexShaderSampleCubeMesh::InitRHI(FRHICommandListBase& RHICmdList)
{
	using namespace VertexShaderSampleCubeMesh;

	constexpr int32 VerticesPerSide = GridSize + 1;

	TArray<FVertexShaderSampleVertex> Vertices;
	TArray<uint16> Indices;
	Vertices.Reserve(UE_ARRAY_COUNT(Faces) * VerticesPerSide * VerticesPerSide);
	Indices.Reserve(UE_ARRAY_COUNT(Faces) * GridSize * GridSize * 6);

	for (const FFace& Face : Faces)
	{
		// 外から見たときの「下」方向（V が増える向き。テクスチャは上から下へ V が増える）
		const FVector3f Down = FVector3f::CrossProduct(Face.Normal, Face.Right);
		const uint16 FirstVertex = static_cast<uint16>(Vertices.Num());

		// ---- 頂点: 面を (GridSize+1) x (GridSize+1) の格子点に分ける ----
		for (int32 Y = 0; Y < VerticesPerSide; ++Y)
		{
			for (int32 X = 0; X < VerticesPerSide; ++X)
			{
				const FVector2f UV(static_cast<float>(X) / GridSize, static_cast<float>(Y) / GridSize);

				FVertexShaderSampleVertex& Vertex = Vertices.AddDefaulted_GetRef();
				Vertex.Position = Face.Normal * 0.5f + Face.Right * (UV.X - 0.5f) + Down * (UV.Y - 0.5f);
				Vertex.Normal   = Face.Normal;
				Vertex.UV       = UV;
				// 頂点色: 位置 (-0.5〜+0.5) をそのまま RGB (0〜1) にする（いわゆる RGB キューブ）
				Vertex.Color    = FLinearColor(Vertex.Position.X + 0.5f, Vertex.Position.Y + 0.5f, Vertex.Position.Z + 0.5f).ToFColor(/*bSRGB=*/false);
			}
		}

		// ---- インデックス: 格子の 1 マスを 2 つの三角形にする ----
		// UE では「カメラから見て反時計回り」に並んだ三角形が表面。
		// ラスタライザの CM_CW（時計回りを捨てる）で裏面を描かずに済む。
		for (int32 Y = 0; Y < GridSize; ++Y)
		{
			for (int32 X = 0; X < GridSize; ++X)
			{
				const uint16 TopLeft     = static_cast<uint16>(FirstVertex + Y * VerticesPerSide + X);
				const uint16 TopRight    = static_cast<uint16>(TopLeft + 1);
				const uint16 BottomLeft  = static_cast<uint16>(TopLeft + VerticesPerSide);
				const uint16 BottomRight = static_cast<uint16>(BottomLeft + 1);

				Indices.Append({ TopLeft, BottomLeft, BottomRight });
				Indices.Append({ TopLeft, BottomRight, TopRight });
			}
		}
	}

	NumVertices   = static_cast<uint32>(Vertices.Num());
	NumPrimitives = static_cast<uint32>(Indices.Num() / 3);

	// ---- GPU バッファを作る（初期データ付き。以後書き換えないので Static） ----
	VertexBufferRHI = UE::RHIResourceUtils::CreateVertexBufferFromArray(
		RHICmdList, TEXT("VertexShaderSample.CubeVertexBuffer"), EBufferUsageFlags::Static, MakeConstArrayView(Vertices));

	IndexBufferRHI = UE::RHIResourceUtils::CreateIndexBufferFromArray(
		RHICmdList, TEXT("VertexShaderSample.CubeIndexBuffer"), EBufferUsageFlags::Static, MakeConstArrayView(Indices));

	// ---- 頂点宣言: 頂点バッファのどこに何が入っているかを GPU に教える ----
	// FVertexElement(ストリーム番号, 構造体内のオフセット, 型, 属性番号(=ATTRIBUTEn), 1 頂点のバイト数)
	FVertexDeclarationElementList Elements;
	const uint16 Stride = sizeof(FVertexShaderSampleVertex);
	Elements.Add(FVertexElement(0, STRUCT_OFFSET(FVertexShaderSampleVertex, Position), VET_Float3, 0, Stride));
	Elements.Add(FVertexElement(0, STRUCT_OFFSET(FVertexShaderSampleVertex, Color),    VET_Color,  1, Stride));
	Elements.Add(FVertexElement(0, STRUCT_OFFSET(FVertexShaderSampleVertex, UV),       VET_Float2, 2, Stride));
	Elements.Add(FVertexElement(0, STRUCT_OFFSET(FVertexShaderSampleVertex, Normal),   VET_Float3, 3, Stride));
	VertexDeclarationRHI = PipelineStateCache::GetOrCreateVertexDeclaration(Elements);
}

void FVertexShaderSampleCubeMesh::ReleaseRHI()
{
	VertexBufferRHI.SafeRelease();
	IndexBufferRHI.SafeRelease();
	VertexDeclarationRHI.SafeRelease();
}
