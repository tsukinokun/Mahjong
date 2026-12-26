//-------------------------------------------------------------
//! @file    TileFactory.cpp
//! @brief   牌の 3D モデルの作成
//-------------------------------------------------------------
#include "View/TileFactory.hpp"

#include "View/TableLayout.hpp"

#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Material/MaterialAsset.hpp>
#include <Tsukino/Engine/Asset/Model/ModelAsset.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/GraphicsCommon/Material/MaterialData.hpp>
#include <Tsukino/GraphicsCommon/Mesh/MeshBuilder.hpp>

#include <memory>
#include <string>

using namespace Tsukino::EngineIntegration;
using Tsukino::GraphicsCommon::MaterialData;
using Tsukino::GraphicsCommon::MeshBuilder;

namespace Mahjong::View {
    namespace {
        // アトラスの決まり（Tools/gen_tile_faces.py と揃える）
        constexpr float kAtlasSize = 1024.0f;
        constexpr int   kColumns   = 8;
        constexpr float kCellW     = 128.0f;
        constexpr float kCellH     = 172.0f;
        constexpr int   kBackCell  = 37;
        constexpr int   kSideCell  = 38;
        constexpr float kInset     = 2.0f;    // ミップマップで隣のセルがにじまないよう内側を使う

        struct UvRect {
            float u0, v0, u1, v1;    // v0 が画像の上
        };

        UvRect CellUv(int cell) {
            const float x = static_cast<float>(cell % kColumns) * kCellW;
            const float y = static_cast<float>(cell / kColumns) * kCellH;
            return UvRect{(x + kInset) / kAtlasSize, (y + kInset) / kAtlasSize, (x + kCellW - kInset) / kAtlasSize, (y + kCellH - kInset) / kAtlasSize};
        }

        //! 中心 c、法線 n の面。u は画像の右、v は画像の上の向き（どちらも半分の長さ）。v から u へ回ると n を向く
        void Face(MeshBuilder& b, const hlslpp::float3& c, const hlslpp::float3& n, const hlslpp::float3& u, const hlslpp::float3& v, const UvRect& uv) {
            const hlslpp::float3 normal = hlslpp::normalize(n);
            const auto           i0     = b.AddVertex(c - u - v, normal, hlslpp::float2(uv.u0, uv.v1));
            const auto           i1     = b.AddVertex(c - u + v, normal, hlslpp::float2(uv.u0, uv.v0));
            const auto           i2     = b.AddVertex(c + u + v, normal, hlslpp::float2(uv.u1, uv.v0));
            const auto           i3     = b.AddVertex(c + u - v, normal, hlslpp::float2(uv.u1, uv.v1));
            b.AddTriangle(i0, i1, i2);
            b.AddTriangle(i0, i2, i3);
        }

        //! 牌の箱。表（+y）が絵柄、裏（-y）が背、側面は上が地の色で下が背の色
        Tsukino::GraphicsCommon::MeshData BuildTileMesh(int faceCell) {
            const float    hx = Dim::TileWidth * 0.5f, hy = Dim::TileThickness * 0.5f, hz = Dim::TileHeight * 0.5f;
            const hlslpp::float3 X(hx, 0, 0), Y(0, hy, 0), Z(0, 0, hz);
            const UvRect   side = CellUv(kSideCell);
            MeshBuilder    b;
            Face(b, Y, Y, X, Z, CellUv(faceCell));
            Face(b, -Y, -Y, -X, Z, CellUv(kBackCell));
            Face(b, X, X, Z, Y, side);
            Face(b, -X, -X, -Z, Y, side);
            Face(b, Z, Z, -X, Y, side);
            Face(b, -Z, -Z, X, Y, side);
            return b.Build();
        }

        //! CreateModelAsset は albedoMap しか読まないので、光らせる絵はできたマテリアルに直接つける
        void SetGlowMap(Tsukino::ECS::Scene& scene, Tsukino::Asset::AssetHandle modelHandle) {
            auto&      assets = *GetEngineContext(scene).assetManager;
            const auto model  = std::dynamic_pointer_cast<Tsukino::Asset::ModelAsset>(assets.Get(modelHandle));
            const auto glow   = LoadAsset(scene, "Assets/Textures/Tiles/TileGlow.png");
            for(const auto& handle : model->materialHandles) {
                std::dynamic_pointer_cast<Tsukino::Asset::MaterialAsset>(assets.Get(handle))->emissiveHandle = glow;
            }
        }
    }    // namespace

    void TileFactory::Build(Tsukino::ECS::Scene& scene) {
        MaterialData material;
        material.albedoMap = "Assets/Textures/Tiles/TileAtlas.png";
        material.emissive  = hlslpp::float3(kFaceLight, kFaceLight, kFaceLight);
        material.roughness = 0.35f;
        material.specular  = 0.6f;
        for(int cell = 0; cell < kFaceCount; ++cell) {
            material.name = "Tile" + std::to_string(cell);
            m_faces[cell] = CreateModelAsset(scene, "Mahjong/Tile" + std::to_string(cell), BuildTileMesh(cell), material);
            SetGlowMap(scene, m_faces[cell]);
        }

        MeshBuilder stick;
        stick.AddBox(hlslpp::float3(0, 0, 0), hlslpp::float3(0.09f, 0.005f, 0.008f));
        MaterialData stickMaterial;
        stickMaterial.name      = "RiichiStick";
        stickMaterial.baseColor = hlslpp::float4(0.95f, 0.95f, 0.92f, 1.0f);
        stickMaterial.roughness = 0.4f;
        m_stick                 = CreateModelAsset(scene, "Mahjong/RiichiStick", stick.Build(), stickMaterial);
    }

    Tsukino::ECS::Entity TileFactory::CreateTile(Tsukino::ECS::Scene& scene, const Tile& tile) const {
        const int cell = tile.red ? 34 + static_cast<int>(SuitOf(tile.type)) : tile.type;
        return CreateModel(scene, m_faces[cell], hlslpp::float3(0, -1, 0));
    }

    Tsukino::ECS::Entity TileFactory::CreateRiichiStick(Tsukino::ECS::Scene& scene) const {
        return CreateModel(scene, m_stick, hlslpp::float3(0, -1, 0));
    }
}    // namespace Mahjong::View
