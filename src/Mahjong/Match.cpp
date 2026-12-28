//-------------------------------------------------------------
//! @file    Match.cpp
//! @brief   半荘の進行の実装
//-------------------------------------------------------------
#include "Mahjong/Match.hpp"

#include <algorithm>
#include <numeric>

namespace Mahjong {
    namespace {
        //! 局ごとの山の種。半荘の種と局の通し番号だけで決まる
        std::uint64_t MixSeed(std::uint64_t seed, int counter) {
            std::uint64_t z = seed + 0x9E3779B97F4A7C15ull * static_cast<std::uint64_t>(counter + 1);
            z               = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z               = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
    }    // namespace

    Match::Match(const RuleConfig& rules, std::uint64_t seed)
        : m_rules(rules)
        , m_seed(seed) {
        for(int seat = 0; seat < rules.playerCount; ++seat) {
            m_scores[seat] = rules.startingPoints + rules.startingBonus[seat];
        }
    }

    std::string Match::RoundName() const {
        static constexpr const char* kWinds[]   = {"東", "南", "西", "北"};
        static constexpr const char* kNumbers[] = {"1", "2", "3", "4"};
        return std::string(kWinds[m_roundWind % 4]) + kNumbers[m_dealer] + "局 " + std::to_string(m_honba) + "本場";
    }

    void Match::StartNextRound() {
        RoundSetup setup;
        setup.roundWind   = m_roundWind;
        setup.roundNumber = m_dealer + 1;
        setup.dealer      = m_dealer;
        setup.honba       = m_honba;
        setup.deposits    = m_deposits;
        setup.scores      = m_scores;
        setup.seed        = MixSeed(m_seed, m_roundCounter);
        // 割れ目の席は、局の種だけで決まる（実際のサイコロの代わり）
        setup.wareme      = m_rules.wareme ? static_cast<int>(MixSeed(setup.seed, 7) % static_cast<std::uint64_t>(PlayerCount())) : -1;
        m_round           = std::make_unique<Round>(m_rules, setup);
        m_round->Start();
        ++m_roundCounter;
    }

    bool Match::CanEndHere() const {
        return m_roundWind >= m_rules.roundWindCount || (m_roundWind == m_rules.roundWindCount - 1 && m_dealer == PlayerCount() - 1);
    }

    void Match::FinishRound() {
        const RoundResult& result = m_round->Result();
        const int          n      = PlayerCount();
        for(int seat = 0; seat < n; ++seat) {
            m_scores[seat] += result.deltas[seat];
        }
        m_deposits = result.depositsLeft;

        if(m_rules.bustEnds && std::any_of(m_scores.begin(), m_scores.begin() + n, [](int s) { return s < 0; })) {
            m_finished = true;
            return;
        }

        const bool drawn = result.kind == RoundEndKind::ExhaustiveDraw || result.kind == RoundEndKind::AbortiveDraw;
        if(m_rules.singleRound && result.kind != RoundEndKind::AbortiveDraw) {
            m_finished = true;
            return;
        }
        if(CanEndHere()) {
            // 延長ありなら、返しの点に届いた人がいるときだけ終わる
            const auto reached = [&](int score) { return !m_rules.extraWind || score >= m_rules.returnPoints; };
            if(!result.dealerContinues && std::any_of(m_scores.begin(), m_scores.begin() + n, reached)) {
                m_finished = true;
                return;
            }
            // オーラスの親が和了・聴牌でトップならやめる（アガリやめ・テンパイやめ）
            const int dealerScore = m_scores[m_dealer];
            bool      isTop       = reached(dealerScore);
            for(int seat = 0; seat < n; ++seat) {
                if(seat != m_dealer && m_scores[seat] >= dealerScore) {
                    isTop = false;
                }
            }
            if(result.dealerContinues && isTop && result.kind != RoundEndKind::AbortiveDraw) {
                m_finished = true;
                return;
            }
        }

        if(result.dealerContinues) {
            ++m_honba;
            return;
        }
        m_honba = drawn ? m_honba + 1 : 0;
        ++m_dealer;
        if(m_dealer >= n) {
            m_dealer = 0;
            ++m_roundWind;
            if(m_roundWind >= m_rules.roundWindCount + (m_rules.extraWind ? 1 : 0)) {
                m_finished = true;
            }
        }
    }

    std::vector<Standing> Match::Standings() const {
        const int        n = PlayerCount();
        std::vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        // 同点は起家に近い方が上
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return m_scores[a] > m_scores[b]; });

        std::vector<Standing> standings;
        const double          oka = static_cast<double>(m_rules.returnPoints - m_rules.startingPoints) * n / 1000.0;
        for(int rank = 0; rank < n; ++rank) {
            Standing s;
            s.seat   = order[rank];
            s.rank   = rank + 1;
            s.points = m_scores[s.seat] + (rank == 0 ? m_deposits * m_rules.riichiDeposit : 0);
            s.score  = static_cast<double>(s.points - m_rules.returnPoints) / 1000.0 + m_rules.uma[rank] + (rank == 0 ? oka : 0.0);
            standings.push_back(s);
        }
        return standings;
    }
}    // namespace Mahjong
