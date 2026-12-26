//-------------------------------------------------------------
//! @file    TellTests.cpp
//! @brief   くせ（読みのヒント）のテスト
//-------------------------------------------------------------
#include "AI/CpuPlayer.hpp"
#include "Character/Tell.hpp"
#include "Mahjong/Match.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <set>
#include <string>

using namespace Mahjong;
using namespace Mahjong::Character;

namespace {
    double Rate(bool relaxed, bool tenpai) {
        TellDice dice;
        dice.Reset(12, {false, relaxed});
        int hits = 0;
        for(int i = 0; i < 20000; ++i) {
            hits += dice.Roll(1, tenpai) ? 1 : 0;
        }
        return hits / 20000.0;
    }

    struct Played {
        std::string record;             // 全部の打牌と和了
        int         tenpaiWins = 0;     // リーチせずに和了した回数
        int         missed     = 0;     // そのうち、直前の打牌でテンパイと見ていなかった回数
        int         tells      = 0;
    };

    //! 1局ずつ数局打つ。withTells なら打牌のたびにくせを決める
    Played Play(bool withTells) {
        Match                      match(RuleConfig{}, 321);
        std::vector<AI::CpuPlayer> cpus;
        const auto                 profiles = AI::DefaultProfiles();
        for(int seat = 0; seat < 4; ++seat) {
            cpus.emplace_back(profiles[seat], 40 + seat);
        }
        TellDice dice;
        dice.Reset(321, {true, false, true, false});
        Played played;
        for(int i = 0; i < 6 && !match.IsFinished(); ++i) {
            match.StartNextRound();
            Round&              round = match.CurrentRound();
            std::array<bool, 4> tenpai{};
            while(true) {
                for(const Event& e : round.TakeEvents()) {
                    if(e.type == EventType::Discard) {
                        played.record += std::to_string(e.seat) + ":" + std::to_string(e.tile.type) + " ";
                        if(withTells) {
                            tenpai[e.seat] = IsHiddenTenpai(round, e.seat);
                            played.tells += dice.RollAfterDiscard(round, e.seat) ? 1 : 0;
                        }
                    }
                }
                if(round.IsFinished()) {
                    break;
                }
                for(int seat : round.PendingSeats()) {
                    const auto legal = round.LegalActions(seat);
                    if(!legal.empty()) {
                        round.Submit(cpus[seat].Decide(round, seat, legal));
                    }
                    if(round.IsFinished()) {
                        break;
                    }
                }
            }
            for(const WinRecord& w : round.Result().wins) {
                played.record += "win" + std::to_string(w.seat) + "=" + std::to_string(w.received) + " ";
                if(!round.Player(w.seat).riichi) {
                    ++played.tenpaiWins;
                    played.missed += tenpai[w.seat] ? 0 : 1;
                }
            }
            match.FinishRound();
        }
        return played;
    }
}    // namespace

TEST(Tell_ChancesAreAsPlanned) {
    CHECK(std::abs(Rate(false, true) - 0.50) < 0.02);
    CHECK(std::abs(Rate(true, true) - 0.80) < 0.02);
    CHECK(std::abs(Rate(false, false) - 0.05) < 0.01);
    CHECK(std::abs(Rate(true, false) - 0.05) < 0.01);    // 好きな家具があっても、うそのくせは増えない
}

TEST(Tell_EachCharacterHasOwn) {
    std::set<TellKind>    kinds;
    std::set<std::string> notes;
    for(const CharacterInfo& info : AllCharacters()) {
        kinds.insert(TellOf(info.species));
        notes.insert(TellNote(info.species));
    }
    CHECK(kinds.size() == AllCharacters().size());
    CHECK(notes.size() == AllCharacters().size());
}

TEST(Tell_NeverChangesTheGame) {
    const Played with    = Play(true);
    const Played without = Play(false);
    CHECK(with.record == without.record);    // くせの有無で、牌も CPU の手も変わらない
    CHECK(with.tells > 0);
    CHECK(with.missed == 0);    // 和了した子は、その前の打牌でテンパイと見ていた
    CHECK(without.record.size() > 100);
}
