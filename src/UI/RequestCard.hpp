//-------------------------------------------------------------
//! @file    RequestCard.hpp
//! @brief   お客さんのお願いの札（顔・ひとこと・すること・お礼）
//-------------------------------------------------------------
#pragma once
#include "Game/Souvenir.hpp"
#include "UI/UiKit.hpp"

namespace Mahjong::UI {
    struct RequestCard {
        Soft                 soft;
        Tsukino::ECS::Entity goal{entt::null};
    };

    //! detailed なら、ひとことも入れた大きな札（414×66）。そうでなければ対局中の小さな札（300×48）
    RequestCard MakeRequestCard(Tsukino::ECS::Scene& scene, const Game::Request& request, const hlslpp::float2& center, bool detailed, int sort);
}    // namespace Mahjong::UI
