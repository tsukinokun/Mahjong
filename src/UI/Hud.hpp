//-------------------------------------------------------------
//! @file    Hud.hpp
//! @brief   対局中の表示（局・供託・残り枚数・ドラ表示・各席の点数）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <array>
#include <string>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::UI {
    class Hud {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount);
        void SetNames(const std::vector<std::string>& names) { m_names = names; }
        //! activeSeat = 今動いている席（-1 なら無し）
        void Refresh(const Match& match, const Round& round, int activeSeat);

    private:
        struct SeatLabel {
            Tsukino::ECS::Entity panel{entt::null};
            Tsukino::ECS::Entity text{entt::null};
        };

        Tsukino::ECS::Scene*                 m_scene = nullptr;
        Tsukino::ECS::Entity                 m_roundText{entt::null};
        Tsukino::ECS::Entity                 m_doraText{entt::null};
        std::array<SeatLabel, kMaxPlayers>   m_seats;
        std::vector<std::string>             m_names;
        int                                  m_playerCount = 4;
    };
}    // namespace Mahjong::UI
