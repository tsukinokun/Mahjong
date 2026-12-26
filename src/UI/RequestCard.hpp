//-------------------------------------------------------------
//! @file    RequestCard.hpp
//! @brief   お客さんのお願いの札（顔・ひとこと・すること・お礼）
//-------------------------------------------------------------
#pragma once
#include "Game/Challenge.hpp"
#include "Game/Souvenir.hpp"
#include "UI/UiKit.hpp"

namespace Mahjong::UI {
    struct RequestCard {
        Soft                 soft;
        Tsukino::ECS::Entity goal{entt::null};
    };

    //! detailed なら、ひとことも入れた大きな札（414×66）。そうでなければ対局中の小さな札（300×48）
    RequestCard MakeRequestCard(Tsukino::ECS::Scene& scene, const Game::Request& request, const hlslpp::float2& center, bool detailed, int sort);
    //! 対局中の、挑戦状の札（出した子の顔・勝つ条件と進み具合）。400×48
    RequestCard MakeChallengeCard(Tsukino::ECS::Scene& scene, const Game::Challenge& challenge, const hlslpp::float2& center, int sort);
    //! その札の文字。数える条件なら、いまの数も付ける
    std::string ChallengeProgress(const Game::Challenge& challenge, const Game::MatchTally& tally);
}    // namespace Mahjong::UI
