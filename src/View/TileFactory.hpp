//-------------------------------------------------------------
//! @file    TileFactory.hpp
//! @brief   牌の 3D モデルを作る
//!
//! 牌は1つの箱のメッシュで、全ての面を絵柄のアトラス（Assets/Textures/Tiles/TileAtlas.png）から貼る。
//! 表の絵柄だけが違うので、絵柄ごと（34種 + 赤5 の 37）にモデルを1つ作る。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Tile.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <Tsukino/Engine/Asset/AssetHandle.hpp>

#include <array>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    //! 牌の表の明るさの底上げ（TileGlow.png に掛ける。表だけが明るくなり、背は変わらない）
    inline constexpr float kFaceLight = 4.0f;

    class TileFactory {
    public:
        static constexpr int kFaceCount = 37;

        //! モデルを作る（シーンごとに1回）
        void Build(Tsukino::ECS::Scene& scene);

        //! 牌の実体を作る（位置はあとで決める）
        Tsukino::ECS::Entity CreateTile(Tsukino::ECS::Scene& scene, const Tile& tile) const;
        //! リーチ棒の実体を作る
        Tsukino::ECS::Entity CreateRiichiStick(Tsukino::ECS::Scene& scene) const;

    private:
        std::array<Tsukino::Asset::AssetHandle, kFaceCount> m_faces{};
        Tsukino::Asset::AssetHandle                         m_stick{};
    };
}    // namespace Mahjong::View
