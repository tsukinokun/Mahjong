//-------------------------------------------------------------
//! @file    Dialogue.cpp
//! @brief   話す人とセリフの選び方
//-------------------------------------------------------------
#include "Character/Dialogue.hpp"

namespace Mahjong::Character {
    namespace {
        constexpr float kAfterCallout  = 1.10f;    // 掛け声（ポン・リーチ）が消えてから話す
        constexpr float kMutterChance  = 0.12f;
        constexpr int   kMutterSpacing = 10;       // ひとりごとの間に空ける打牌の数
    }    // namespace

    void Dialogue::SetCast(const std::vector<CharacterInfo>& cast, int humanSeat, std::uint64_t seed) {
        m_cast       = cast;
        m_humanSeat  = humanSeat;
        m_random     = Tsukino::Core::Math::Random(seed, 77);
        m_last.clear();
        m_quiet = kMutterSpacing;
    }

    std::string Dialogue::Pick(int seat, Cue cue) {
        const auto found = m_cast[seat].lines.find(cue);
        if(found == m_cast[seat].lines.end() || found->second.empty()) {
            return {};
        }
        const auto& lines = found->second;
        const int   count = static_cast<int>(lines.size());
        const auto  key   = std::make_pair(seat, cue);
        const auto  last  = m_last.find(key);
        int         index = 0;
        if(last == m_last.end() || count == 1) {
            index = static_cast<int>(m_random.NextIndex(static_cast<std::uint32_t>(count)));
        } else {
            index = (last->second + 1 + static_cast<int>(m_random.NextIndex(static_cast<std::uint32_t>(count - 1)))) % count;
        }
        m_last[key] = index;
        return lines[index];
    }

    int Dialogue::PickSeat(int except) {
        std::vector<int> seats;
        for(int seat = 0; seat < static_cast<int>(m_cast.size()); ++seat) {
            if(seat != except && CanSpeak(seat)) {
                seats.push_back(seat);
            }
        }
        return seats.empty() ? -1 : seats[m_random.NextIndex(static_cast<std::uint32_t>(seats.size()))];
    }

    std::vector<Speech> Dialogue::OnRoundStart(const Match& match) {
        const bool last = match.RoundWind() == match.Rules().roundWindCount - 1 && match.RoundNumber() == match.PlayerCount() && match.Honba() == 0;
        const bool first = match.RoundWind() == 0 && match.RoundNumber() == 1 && match.Honba() == 0;
        const int  seat  = first || last ? PickSeat(-1) : -1;
        if(seat < 0) {
            return {};
        }
        return {{seat, Pick(seat, first ? Cue::MatchStart : Cue::LastRound), 0.4f}};
    }

    std::vector<Speech> Dialogue::OnEvent(const Event& e, const Round& round) {
        std::vector<Speech> out;
        auto say = [&](int seat, Cue cue, float delay) {
            if(CanSpeak(seat)) {
                out.push_back({seat, Pick(seat, cue), delay});
                m_quiet = kMutterSpacing;
            }
        };
        switch(e.type) {
            case EventType::Discard:
                if(e.riichi) {
                    say(e.seat, Cue::Riichi, kAfterCallout);
                    if(Chance(0.7f)) {
                        // 本人と声が重ならないよう、少し後に返す
                        say(PickSeat(e.seat), Cue::RivalRiichi, CanSpeak(e.seat) ? kAfterCallout + 1.3f : kAfterCallout);
                    }
                } else if(m_quiet > 0) {
                    --m_quiet;
                } else if(e.seat != m_humanSeat && Chance(kMutterChance)) {
                    say(e.seat, Cue::Mutter, 0.2f);
                }
                break;
            case EventType::Call:
                if(Chance(0.6f)) {
                    say(e.seat, Cue::Call, kAfterCallout);
                }
                break;
            case EventType::Win:
                // 和了した人のひとことは結果画面に出す（WinnerQuote）
                if(e.fromSeat >= 0) {
                    say(e.fromSeat, Cue::DealtIn, 0.35f);
                } else {
                    say(PickSeat(e.seat), Cue::RivalTsumo, 0.35f);
                }
                break;
            case EventType::ExhaustiveDraw:
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    say(seat, round.Result().tenpai[seat] ? Cue::DrawTenpai : Cue::DrawNoten, 0.2f + 0.25f * static_cast<float>(seat));
                }
                break;
            default: break;
        }
        return out;
    }

    std::string Dialogue::WinnerQuote(const Round& round, int index) {
        const RoundResult& r = round.Result();
        if(index >= static_cast<int>(r.wins.size()) || !CanSpeak(r.wins[static_cast<std::size_t>(index)].seat)) {
            return {};
        }
        const WinRecord& w = r.wins[static_cast<std::size_t>(index)];
        return Pick(w.seat, w.result.limit == LimitKind::None ? Cue::Win : Cue::BigWin);
    }

    std::string Dialogue::ChampionQuote(const Match& match) {
        const auto standings = match.Standings();
        if(standings.empty() || !CanSpeak(standings.front().seat)) {
            return {};
        }
        return Pick(standings.front().seat, Cue::MatchWin);
    }
}    // namespace Mahjong::Character
