//-------------------------------------------------------------
//! @file    Quiz.hpp
//! @brief   「なに切る？」の問題を作る
//!
//! CPU どうしの局を画面なしで進め、いちばんよい牌がはっきり決まる手だけを問題にする。
//! 有効牌は、手牌とドラ表示牌だけを見て数える（問題に出ていない捨て牌は使わない）。種が同じなら、同じ問題になる。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Tile.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace Mahjong::Game {
    inline constexpr int kQuizCount = 10;    // 1組の問題の数
    inline constexpr int kQuizBest  = 10;    // 1問の点（満点）
    inline constexpr int kQuizClose = 5;     // 手は遠くならないが、いちばんではない

    struct QuizOption {
        TileType              type    = 0;
        int                   shanten = 0;    // 切った後の向聴数
        int                   left    = 0;    // 進む牌の枚数（向聴数がいちばん小さい牌だけ数える）
        std::vector<TileType> types;          // その種類
    };

    struct QuizQuestion {
        std::vector<Tile>       hand;             // 14枚。最後がツモった牌
        Tile                    indicator;        // ドラ表示牌
        int                     seatWind = 0;     // 0 = 東 … 3 = 北（東1局）
        int                     turn     = 1;     // 何巡目
        std::vector<QuizOption> options;          // 切る牌の種類ごと。[0] が正解

        const QuizOption& Best() const { return options.front(); }
        const QuizOption* Find(TileType type) const;
        int               Points(TileType chosen) const;
    };

    //! 14枚の手から切る牌を全部くらべ、よい順に並べる
    std::vector<QuizOption>   CompareCuts(const std::vector<Tile>& hand, const Tile& indicator);
    //! 次の問題を1つ作る。cursor は種の中の位置（始めは 0。呼ぶたびに進む）。見つからなければ無し
    std::optional<QuizQuestion> NextQuestion(std::uint64_t seed, int& cursor);
    //! 1組をまとめて作る（NextQuestion を続けて呼んだのと同じ）
    std::vector<QuizQuestion> MakeQuiz(std::uint64_t seed, int count = kQuizCount);
}    // namespace Mahjong::Game
