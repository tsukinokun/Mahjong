//-------------------------------------------------------------
//! @file    Story.hpp
//! @brief   キャラクターごとのおはなし（仲良しレベルが上がると1話ずつひらく）
//!
//! 舞台は町はずれの小さな麻雀クラブ「もふもふ荘」。読む人は、そこに通い始めた新しい仲間。
//! エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include <string>
#include <vector>

namespace Mahjong::Character {
    enum class Speaker { Self, Guest, Narration };
    enum class Feeling { Calm, Thinking, Excited, Happy, Sad, Surprised };

    struct StoryLine {
        Speaker     speaker = Speaker::Self;
        Feeling     feeling = Feeling::Calm;
        std::string text;    // 改行は1つまで、1行は24文字まで
    };

    struct Episode {
        std::string            title;
        std::string            guest;    // いっしょに出る子の id（いなければ空）
        std::vector<StoryLine> lines;
    };

    //! その子のおはなし（1話目から順に6話）
    const std::vector<Episode>& EpisodesOf(const std::string& characterId);
}    // namespace Mahjong::Character
