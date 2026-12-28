//-------------------------------------------------------------
//! @file    Dialogue.hpp
//! @brief   対局の出来事から、誰が・いつ・何を話すかを決める（表示はしない）
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/Math/Random.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Mahjong::Character {
    struct Speech {
        int         seat  = -1;
        std::string text;
        float       delay = 0.0f;    // 出来事から話し始めるまでの秒数
    };

    class Dialogue {
    public:
        //! cast は席の順。humanSeat（人の席。-1 なら無し）の子は、ひとりごとを言わない
        void SetCast(const std::vector<CharacterInfo>& cast, int humanSeat, std::uint64_t seed);

        std::vector<Speech> OnRoundStart(const Match& match);
        std::vector<Speech> OnEvent(const Event& e, const Round& round);

        //! 局の結果に添える、和了した人のひとこと（流局なら空）
        std::string WinnerQuote(const Round& round, int index = 0);
        //! 最終順位に添える、トップの人のひとこと
        std::string ChampionQuote(const Match& match);

    private:
        bool        CanSpeak(int seat) const { return seat >= 0 && seat < static_cast<int>(m_cast.size()); }
        bool        Chance(float probability) { return m_random.NextFloat() < probability; }
        //! 同じ場面で同じセリフを続けない
        std::string Pick(int seat, Cue cue);
        //! 条件に合う席からひとり選ぶ（いなければ -1）
        int         PickSeat(int except);

        std::vector<CharacterInfo>          m_cast;
        std::map<std::pair<int, Cue>, int>  m_last;    // 直前に使ったセリフの番号
        Tsukino::Core::Math::Random         m_random;
        int                                 m_humanSeat  = -1;
        int                                 m_quiet      = 0;    // ひとりごとを言わない打牌の残り
    };
}    // namespace Mahjong::Character
