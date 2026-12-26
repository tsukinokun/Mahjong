//-------------------------------------------------------------
//! @file    Tell.cpp
//! @brief   くせを出すかどうかの実装
//-------------------------------------------------------------
#include "Character/Tell.hpp"

#include "Mahjong/Shanten.hpp"

namespace Mahjong::Character {
    TellKind TellOf(Species species) {
        switch(species) {
            case Species::Cat: return TellKind::EarTwitch;
            case Species::Bear: return TellKind::Freeze;
            case Species::Bird: return TellKind::BodyBounce;
            case Species::Rabbit: return TellKind::EarFold;
            case Species::Penguin: return TellKind::LookAway;
            default: return TellKind::Munch;
        }
    }

    std::string TellNote(Species species) {
        switch(TellOf(species)) {
            case TellKind::EarTwitch: return "耳がぴくぴくしたら、テンパイかも";
            case TellKind::Freeze: return "ぴたっと止まったら、テンパイかも";
            case TellKind::BodyBounce: return "左右にはずんだら、テンパイかも";
            case TellKind::EarFold: return "片耳が折れたら、テンパイかも";
            case TellKind::LookAway: return "目をそらしたら、テンパイかも";
            default: return "口がもぐもぐしたら、テンパイかも";
        }
    }

    bool IsHiddenTenpai(const Round& round, int seat) {
        const auto& player = round.Player(seat);
        return !player.riichi && !WaitingTypes(player.hand.ConcealedCounts(), static_cast<int>(player.hand.melds.size())).empty();
    }

    void TellDice::Reset(std::uint64_t seed, const std::vector<bool>& relaxed) {
        m_random  = Tsukino::Core::Math::Random(seed, 4099);    // 山や CPU とは別の系列
        m_relaxed = relaxed;
    }

    bool TellDice::Roll(int seat, bool hiddenTenpai) {
        const bool  relaxed = seat >= 0 && seat < static_cast<int>(m_relaxed.size()) && m_relaxed[seat];
        const float chance  = !hiddenTenpai ? kTellChanceFalse : relaxed ? kTellChanceRelaxed : kTellChance;
        const bool  hit     = m_random.NextFloat() < chance;
        return hit || m_always;
    }

    bool TellDice::RollAfterDiscard(const Round& round, int seat) { return !round.Player(seat).riichi && Roll(seat, IsHiddenTenpai(round, seat)); }
}    // namespace Mahjong::Character
