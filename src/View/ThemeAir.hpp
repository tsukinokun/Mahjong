//-------------------------------------------------------------
//! @file    ThemeAir.hpp
//! @brief   テーマがそろった部屋に起きる小さな変化（花びら・あわ・流れ星など）
//!
//! 部屋の画面だけで使う（対局中は牌に集中できるように出さない）。
//-------------------------------------------------------------
#pragma once
#include "Game/Furniture.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <hlsl++.h>

#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    class ThemeAir {
    public:
        void Initialize(Tsukino::ECS::Scene& scene) { m_scene = &scene; }
        //! テーマを替える（None なら片づける）
        void Show(Game::Theme theme);
        void Update(float deltaTime);

    private:
        struct Piece {
            Tsukino::ECS::Entity entity{entt::null};
            hlslpp::float3       size;
            float                x = 0.0f, z = 0.0f;
            float                life  = 0.0f;    // 0〜1 で一回り
            float                speed = 0.1f;
            float                phase = 0.0f;
        };

        Tsukino::ECS::Scene* m_scene = nullptr;
        Game::Theme          m_theme = Game::Theme::None;
        std::vector<Piece>   m_pieces;
        float                m_time = 0.0f;
    };
}    // namespace Mahjong::View
