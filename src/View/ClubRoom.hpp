//-------------------------------------------------------------
//! @file    ClubRoom.hpp
//! @brief   「もふもふ荘」の部屋（床・壁・卓・棚と、飾った家具）。部屋の画面と対局の両方で使う
//!
//! 家具の8か所は、対局のカメラ（View::Eye）から向かいの子の左右に見える位置にそろえてある。
//-------------------------------------------------------------
#pragma once
#include "Game/Clubhouse.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <hlsl++.h>

#include <array>
#include <string>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    class ClubRoom {
    public:
        //! 部屋を作り、club の飾り付けのとおりに家具を置く
        void Build(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club);
        //! その場所の家具を替える（空なら片づける）。pop ならぽよんと出す
        void Show(Game::Spot spot, const std::string& id, bool pop);
        void Update(float deltaTime);

        //! その場所の印を出す位置（家具の真ん中あたり）
        static hlslpp::float3 MarkPosition(Game::Spot spot);
        //! 記念品の棚の印を出す位置
        static hlslpp::float3 KeepsakeMark();

    private:
        //! 壁紙・床の地の色を変える
        void PaintRoom(Game::Spot spot, const std::string& id);
        //! 壁の真ん中の、役満の記念品の棚
        void BuildKeepsakes(const Game::Clubhouse& club);

        struct Place {
            std::string                       id;
            Tsukino::ECS::Entity              root{entt::null};
            std::vector<Tsukino::ECS::Entity> parts;
            float                             pop = 1.0f;    // 出る動きの進み（1 で終わり）
        };

        Tsukino::ECS::Scene*                m_scene = nullptr;
        std::array<Place, Game::kSpotCount> m_places;
        Tsukino::ECS::Entity                m_wall{entt::null};
        Tsukino::ECS::Entity                m_floor{entt::null};
    };
}    // namespace Mahjong::View
