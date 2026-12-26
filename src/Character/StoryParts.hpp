//-------------------------------------------------------------
//! @file    StoryParts.hpp
//! @brief   おはなしの中身を書くための短い形（Story*.cpp だけで使う）
//-------------------------------------------------------------
#pragma once
#include "Character/Story.hpp"

#include <vector>

namespace Mahjong::Character::StoryParts {
    // N = 地の文、S = その子、G = いっしょに出る子
    inline StoryLine N(const char* text) { return {Speaker::Narration, Feeling::Calm, text}; }
    inline StoryLine S(Feeling feeling, const char* text) { return {Speaker::Self, feeling, text}; }
    inline StoryLine G(Feeling feeling, const char* text) { return {Speaker::Guest, feeling, text}; }

    //! はじめの6匹の5・6話目（StorySequels.cpp）
    namespace Sequels {
        std::vector<Episode> Minato();
        std::vector<Episode> Shion();
        std::vector<Episode> Haru();
        std::vector<Episode> Tsumugi();
        std::vector<Episode> Luka();
        std::vector<Episode> Moko();
    }
    //! あとから来た4匹の6話（StoryNewcomers.cpp）
    namespace Newcomers {
        std::vector<Episode> Kohaku();
        std::vector<Episode> Rin();
        std::vector<Episode> Ame();
        std::vector<Episode> Togemaru();
    }
}    // namespace Mahjong::Character::StoryParts
