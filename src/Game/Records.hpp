//-------------------------------------------------------------
//! @file    Records.hpp
//! @brief   これまでの対局の記録（役の図鑑・通算の成績・受け取った実績）。Saved/Records.ini に保存する
//!
//! 半荘を打ち終えるたびにまとめて足す。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Game/Souvenir.hpp"

#include <array>
#include <set>
#include <string>

namespace Mahjong::Game {
    inline constexpr int kYakuCount = static_cast<int>(Yaku::Count);

    //! 図鑑に書く、その役の作り方（24文字まで）
    const char* YakuHint(Yaku yaku);

    struct Records {
        std::array<int, kYakuCount> yakuWins{};    // 役ごとの和了の回数
        int                matches    = 0;    // 打ち終えた半荘（東風戦も1回）
        std::array<int, 4> ranks{};           // 1位〜4位の回数
        int                topStreak  = 0;    // いま続いている1位の回数
        int                bestStreak = 0;
        int                rounds     = 0;    // 局の数
        int                wins       = 0;
        int                dealIns    = 0;
        int                riichis    = 0;
        int                openWins   = 0;    // 鳴いて和了った回数
        int                tsumoWins  = 0;
        int                manganWins = 0;    // 満貫いじょう
        int                hanemanWins = 0;
        int                baimanWins = 0;
        int                safeMatches = 0;    // 一度も振り込まなかった半荘
        int                requests   = 0;    // かなえたお願い
        int                topPoints  = 0;    // 終わったときの持ち点の最高
        int                bestPoints = 0;    // いちばん高かった和了
        std::string        bestTiles;         // その手牌（MatchTally::Win::tiles の形）
        std::set<std::string> claimed;        // お礼を受け取った実績の id
        std::set<std::string> cleared;        // 達成した挑戦状の id

        //! 打ち終えた半荘を足す
        void Add(const MatchTally& tally, bool requestMet);
        //! 記録を付ける前に和了った役満を、図鑑に載せる
        void Adopt(const std::set<std::string>& keepsakes);
        //! 図鑑にうまった役の数
        int FoundYaku() const;

        double AverageRank() const;    // 打っていなければ 0

        //! 読み込む（無ければ空。読めない行は飛ばす）
        static Records Load(const std::string& path = "Saved/Records.ini");
        //! 保存する（途中で落ちても前の記録が残るよう、別名で書いてから入れ替える）
        bool Save(const std::string& path = "Saved/Records.ini") const;
    };
}    // namespace Mahjong::Game
