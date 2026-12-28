//-------------------------------------------------------------
//! @file    Match.hpp
//! @brief   半荘（東風・半荘）の進行
//!
//! 使い方:
//!   Match match(rules, seed);
//!   while(!match.IsFinished()) {
//!       match.StartNextRound();
//!       Round& round = match.CurrentRound();   // Round の使い方で最後まで進める
//!       match.FinishRound();
//!   }
//!   match.Standings();
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Mahjong {
    struct Standing {
        int    seat   = 0;
        int    rank   = 1;      // 1〜人数
        int    points = 0;      // 最終の持ち点（残った供託はトップへ）
        double score  = 0.0;    // (持ち点 - 返し) / 1000 + ウマ + オカ
    };

    class Match {
    public:
        Match(const RuleConfig& rules, std::uint64_t seed);

        //! 次の局を作って配牌まで進める
        void   StartNextRound();
        Round& CurrentRound() { return *m_round; }
        const Round* CurrentRoundPtr() const { return m_round.get(); }
        //! 今の局の結果を点に反映し、次の局（親・本場）か終局を決める
        void   FinishRound();

        bool IsFinished() const { return m_finished; }
        //! 順位（1位から）。終局後に呼ぶ
        std::vector<Standing> Standings() const;

        const RuleConfig& Rules() const { return m_rules; }
        int  PlayerCount() const { return m_rules.playerCount; }
        int  Score(int seat) const { return m_scores[seat]; }
        int  RoundWind() const { return m_roundWind; }
        int  Dealer() const { return m_dealer; }
        int  RoundNumber() const { return m_dealer + 1; }
        int  Honba() const { return m_honba; }
        int  Deposits() const { return m_deposits; }
        int  RoundsPlayed() const { return m_roundCounter; }
        //! "東1局 0本場" の形
        std::string RoundName() const;

    private:
        //! 終わりの局か（延長に入った後は、どの局でも終わりうる）
        bool CanEndHere() const;

        RuleConfig                   m_rules;
        std::uint64_t                m_seed = 0;
        std::array<int, kMaxPlayers> m_scores{};
        int                          m_roundWind    = 0;
        int                          m_dealer       = 0;
        int                          m_honba        = 0;
        int                          m_deposits     = 0;
        int                          m_roundCounter = 0;
        bool                         m_finished     = false;
        std::unique_ptr<Round>       m_round;
    };
}    // namespace Mahjong
