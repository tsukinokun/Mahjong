//-------------------------------------------------------------
//! @file    Callout.hpp
//! @brief   席の前に出る掛け声（ポン・チー・カン・リーチ・ロン・ツモ）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Action.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <hlsl++.h>

#include <array>
#include <string>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::UI {
    class Callout {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount);
        //! seat の前に text を弾むように出し、少しして消す
        void Show(int seat, const std::string& text, const hlslpp::float4& color);

    private:
        Tsukino::ECS::Scene*                         m_scene = nullptr;
        std::array<Tsukino::ECS::Entity, kMaxPlayers> m_texts{};
    };
}    // namespace Mahjong::UI
