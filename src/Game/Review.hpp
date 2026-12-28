//-------------------------------------------------------------
//! @file    Review.hpp
//! @brief   牌譜のふりかえり（人が選んだ行動を、「そうだん」のおすすめとくらべる）
//!
//! 正解の判定ではなく、対局中の助言（AI::Adviser）と同じ考え方とのくらべっこ。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "AI/Adviser.hpp"
#include "Game/Kifu.hpp"

#include <array>
#include <optional>
#include <vector>

namespace Mahjong::Game {
    enum class Verdict {
        Same,     //!< おすすめと同じ
        Close,    //!< ほぼ同じ（進み方や危なさが、あまり変わらない）
        Waste,    //!< もったいない
    };

    //! 1つの選択をくらべる。くらべられない場面（カンや、選ぶ余地がないとき）なら無し
    struct Judgement {
        Verdict    verdict = Verdict::Same;
        AI::Advice advice;
        int        shanten = -1;    // 選んだ牌を切った後の向聴数（打牌でなければ -1）
        int        left    = 0;     // その有効牌の枚数
        int        danger  = 0;
    };
    std::optional<Judgement> Judge(const Round& round, const Action& chosen);

    struct ReviewEntry {
        int       position = 0;    // その行動の番号（Kifu::actions の位置）
        int       round    = 0;    // 何局目か（0 から）
        Judgement judgement;
    };

    struct Review {
        std::vector<ReviewEntry> entries;
        //! 局ごとの点。[0] が始め、[i] が i 局目の後
        std::vector<std::array<int, kMaxPlayers>> scores;
        std::vector<std::string>                  roundNames;    // "東1局 0本場"

        int Count(Verdict verdict) const;
        //! おすすめと同じか、ほぼ同じだった割合（0〜100。くらべる場面が無ければ 0）
        int MatchRate() const;
        const ReviewEntry* Find(int position) const;
    };
    //! 牌譜を最後まで打ち直して調べる。打ち直せないか、最終の点が合わなければ無し
    std::optional<Review> MakeReview(const Kifu& kifu);
}    // namespace Mahjong::Game
